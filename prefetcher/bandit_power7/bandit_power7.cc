#include "bandit_power7.h"

#include "cache.h"

#include <vector>
#include <iostream>

#define CPU (intern_->cpu)
#define CPU_CYCLE(cpu) (champsim::get_cpu_cycles(cpu))
#define CPU_INSTR(cpu) (champsim::get_cpu_instrs(cpu))

static std::vector<uint64_t> d_ucb_copycat_policy;

static std::vector<bool> tokens;

static void advance_token(size_t cpu) {
    assert(tokens[cpu] == true);

    tokens[cpu] = false;
    for(size_t i = 0; i < NUM_CPUS; i++) {
        size_t new_idx = (cpu + 1 + i) % NUM_CPUS;
        if(tokens[new_idx] == false) {
            tokens[new_idx] = true;
            break;
        }
    }
}

#define EXPLORE()                       \
    {                                   \
        stats.mode.explore++;           \
    }

#define NO_EXPLORE()                    \
    {                                   \
        stats.mode.exploit++;           \
    }

std::string bandit_power7::get_config_string(Config cfg)
{
    switch (cfg)
    {
    case Config::Default:
        return "Default";
    case Config::Off:
        return "Off";
    case Config::Next_Line:
        return "Shallowest_most";
    case Config::Shallowest:
        return "Shallowest";
    case Config::S_Shallowest:
        return "S_Shallowest";
    case Config::Shallow:
        return "Shallow";
    case Config::S_Shallow:
        return "S_Shallow";
    case Config::N_Deeper:
        return "N_Deeper";
    case Config::S_Medium:
        return "S_Medium";
    case Config::Deep:
        return "Deep";
    case Config::S_Deep:
        return "S_Deep";
    case Config::Deeper:
        return "Deeper";
    case Config::S_Deeper:
        return "S_Deeper";
    case Config::Deepest:
        return "Deepest";
    case Config::S_Deepest:
        return "S_Deepest";
    case Config::Deepest_most:
        return "Deepest_most";
    case Config::S_Deepest_most:
        return "S_Deepest_most";
    default:
        return "UNK";
    }
}

std::string bandit_power7::get_mode_string(Mode md)
{
    switch (md)
    {
    case Mode::Explore:
        return "Explore";
    case Mode::Exploit:
        return "Exploit";
    default:
        return "UNK";
    }
}

uint32_t bandit_power7::get_streamer_degree(Config cfg)
{
    switch (cfg)
    {
    case Config::Default:
        return champsim::def::power7_default_streamer_degree;
    case Config::Off:
        return 0;
    case Config::Next_Line:
        return 0;
    case Config::Shallowest:
    case Config::S_Shallowest:
        return 2;
    case Config::Shallow:
    case Config::S_Shallow:
        return 3;
    case Config::S_Medium:
        return 4;
    case Config::Deep:
    case Config::S_Deep:
        return 5;
    case Config::Deeper:
    case Config::N_Deeper:
    case Config::S_Deeper:
        return 6;
    case Config::Deepest:
    case Config::S_Deepest:
        return 7;
    case Config::Deepest_most:
    case Config::S_Deepest_most:
        return 15;
    default:
        return champsim::def::power7_default_streamer_degree;
    }
}

uint32_t bandit_power7::get_stride_degree(Config cfg)
{
    switch (cfg)
    {
    case Config::Default:
    case Config::Off:
    case Config::Next_Line:
    case Config::Shallowest:
    case Config::Shallow:
    case Config::Deep:
    case Config::N_Deeper:
    case Config::Deeper:
    case Config::Deepest:
        return 0;
    case Config::S_Shallowest:
    case Config::S_Shallow:
        return 2;
    case Config::S_Medium:
    case Config::S_Deep:
        return 4;
    case Config::S_Deeper:
    case Config::S_Deepest:
        return 8;
    case Config::S_Deepest_most:
        return 15;
    default:
        return 0;
    }
}

// Hardcoded for now: just the number of prefetcher components turned on/off by the various policies
uint32_t bandit_power7::get_demand(Config cfg)
{
    switch (cfg)
    {
    case Config::Default:
        return 1;
    case Config::Off:
        return 0;
    case Config::Next_Line:
        return 1;
    case Config::Shallowest:
        return 1;
    case Config::S_Shallowest:
        return 2;
    case Config::S_Medium:
        return 2;
    case Config::Deeper:
        return 1;
    case Config::S_Deeper:
        return 2;
    case Config::N_Deeper:
        return 2;
    case Config::Deepest_most:
        return 1;
    case Config::S_Deepest_most:
        return 2;

    case Config::Shallow:
    case Config::S_Shallow:
    case Config::Deep:
    case Config::S_Deep:
    case Config::Deepest:
    case Config::S_Deepest:
    default:
        return 0;
    }
}

void bandit_power7::prefetcher_initialize() 
{
    if(champsim::def::bandit_variant == "bandit") {
        std::cout << "Using 'D_UCB' bandit_power7" << std::endl;
        variant = D_UCB;
    } else if(champsim::def::bandit_variant == "marden") {
        std::cout << "Using 'Marden' bandit_power7" << std::endl;
        variant = Marden;
    } else {
        assert(false && "!ERROR! Unknown bandit variant!");
    }

    // Initialize structures used for global communication
    d_ucb_copycat_policy.resize(NUM_CPUS);

    tokens.resize(NUM_CPUS);
    for(size_t i = 0; i < champsim::def::d_ucb_limit_explorers; i++) {
        tokens[i] = true;
    }

    // Select allowable configs
    if (champsim::def::use_all_configs)
    {
        active_num_configs = Config::NumConfigs;
    }
    else
    {
        active_num_configs = NUM_PRUNED_CONFIGS;
    }

    // Initialize the D_UCB algorithm
    //random_rr_arm = active_num_configs;
    random_rr_arm = 0;
    gamma = champsim::def::d_ucb_gamma;
    access_counter = 0;
    cycle_stamp = 0;
    ret_inst_stamp = 0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++)
    {
        reward_vec.push_back(0.0);
        num_d_sel_vec.push_back(0.0);
    }
    for (size_t i = 0; i < NUM_CPUS; i++)
    {
        core_cycle_counts.push_back(0);
        core_insts_retired.push_back(0);
    }

    d_time_steps = 0.0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++)
    {
        if (cfg_it == (uint64_t)config)
        {
            num_d_sel_vec[cfg_it] = 1.0 + gamma * num_d_sel_vec[cfg_it];
        }
        else
        {
            num_d_sel_vec[cfg_it] = gamma * num_d_sel_vec[cfg_it];
        }
        d_time_steps += num_d_sel_vec[cfg_it];
    }
    time_steps++;

    /* create component prefetchers */
    streamer = new Streamer(intern_);
    assert(streamer);
    stride_pref = new ip_stride(intern_);
    assert(stride_pref);
}

uint32_t bandit_power7::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                uint32_t metadata_in) 
{
    stats.called++;

    if(variant == D_UCB) {
        update_prefetcher_d_ucb();
    } else if(variant == Marden) {
        update_prefetcher_marden();
    } else {
        assert(false && "!ERROR! Unknown bandit variant!");
    }

    /* invoke each individual prefetcher */
    // At this point they already have the correct parameters.
    streamer->prefetcher_cache_operate(addr, ip, cache_hit, useful_prefetch, type, metadata_in);

    if(stride_pref->PREFETCH_DEGREE > 0) {
        stride_pref->prefetcher_cache_operate(addr, ip, cache_hit, useful_prefetch, type, metadata_in);
    }

    if ((config == Config::Next_Line) || (config == Config::N_Deeper))
    {
        // Always fetching next line in this config.
        invoke_prefetcher_next_line(addr);
    }

    return 0;
}

void bandit_power7::update_prefetcher_exp3()
{
    // TODO
}

/**
 * A scheme based on Marden et al. (https://ieeexplore.ieee.org/stamp/stamp.jsp?tp=&arnumber=6426834)
 * 
 * Here, we ignore the 'c' term, since for large enough
 * n, e**c becomes negligible.
 */
void bandit_power7::update_prefetcher_marden()
{
    access_counter++;

    uint64_t cpu_cycle = CPU_CYCLE(CPU);
    uint64_t ret_insts = CPU_INSTR(CPU);

    // We're operating independently

    if (access_counter == champsim::def::power7_explore_epoch)
    {
        stale_cycle_stamp = cpu_cycle;
        stale_ret_inst_stamp = ret_insts;
    }

    if (access_counter >= champsim::def::power7_explore_epoch)
    {
        if (cpu_cycle - stale_cycle_stamp >= champsim::def::update_latency)
        {
            cpu_cycle = stale_cycle_stamp;
            ret_insts = stale_ret_inst_stamp;
        }
        else
        {
            stats.config.histogram[config][mode]++;
            return;
        }
        
        double running_IPC = (double)(ret_insts - ret_inst_stamp) / (double)(cpu_cycle - cycle_stamp);

        Config old_config = config;

        // Decay the observed max/min so that they respond to changes in the program
        double new_reward_range = (marden_max_reward - marden_min_reward) * champsim::def::marden_decay; // Actually decays a little faster than expected
        double new_marden_max_reward = new_reward_range + marden_min_reward;
        double new_marden_min_reward = marden_max_reward - new_reward_range;

        marden_min_reward = new_marden_min_reward;
        marden_max_reward = new_marden_max_reward;

        // Update the min/max observed IPC based on what we just saw
        if(running_IPC > marden_max_reward || marden_max_reward == 0) {
            marden_max_reward = running_IPC;
        }

        if(running_IPC < marden_min_reward || marden_min_reward == 0) {
            marden_min_reward = running_IPC;
        }

        // Normalize the IPC according to the maximum/minimum observed IPC
        // Include extra term to keep from dividing by zero
        double normalized_reward = (running_IPC - marden_min_reward) / (marden_max_reward - marden_min_reward + 0.01);

        // Determine whether we are content or not
        marden_content = ((double)rand() / (double)RAND_MAX) < std::pow(champsim::def::marden_epsilon, 1 - normalized_reward);

        if(marden_content) {
            // We are content, so the config stays the same
            config = config;
        } else {
            // We are not content, so we will pick a new policy
            // at random.
            double dec = 1.0 / (double)active_num_configs;
            
            config = (Config)0;
            for(double v = (double)rand() / (double)RAND_MAX; v > dec; v -= dec)
            {
                config = (Config)(config + 1);
            }
        }

        // Set the degrees of our prefetchers
        streamer->set_pref_degree(get_streamer_degree(config));
        stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

        if (old_config != config)
        {
            EXPLORE();
        }
        else
        {
            NO_EXPLORE();
        }

        access_counter = 0;
        cycle_stamp = cpu_cycle;
        ret_inst_stamp = ret_insts;

        vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(cpu_cycle, (uint16_t)config));
        rewards_over_time.push_back(reward_vec);
    }

    stats.config.histogram[config][mode]++;
}

void bandit_power7::update_prefetcher_d_ucb()
{
    access_counter++;

    uint64_t cpu_cycle = CPU_CYCLE(CPU);
    uint64_t ret_insts = CPU_INSTR(CPU);

    bool is_copycat = champsim::def::d_ucb_use_copycat && (CPU >= champsim::def::d_ucb_copycat_masters);

    if (is_copycat)
    {
        Config old_config = config;

        // We're operating as a copycat
        config = (Config)d_ucb_copycat_policy[CPU % champsim::def::d_ucb_copycat_masters];

        if(config != old_config || vec_cfg_stats.size() == 0) { // Just to keep this from spamming the logs.
            vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(cpu_cycle, (uint16_t)config));
        }
    }
    else
    {
        // We're operating independently

        if (access_counter == champsim::def::power7_explore_epoch)
        {
            stale_cycle_stamp = cpu_cycle;
            stale_ret_inst_stamp = ret_insts;

            if (champsim::def::d_ucb_use_global_reward)
            {
                cycle_counts.clear();
                retired_counts.clear();

                for(size_t i = 0; i < NUM_CPUS; i++)
                {
                    cycle_counts.push_back(CPU_CYCLE(i));
                    retired_counts.push_back(CPU_INSTR(i));
                }
            }
        }

        if (access_counter >= champsim::def::power7_explore_epoch)
        {

            if (cpu_cycle - stale_cycle_stamp >= champsim::def::update_latency)
            {
                cpu_cycle = stale_cycle_stamp;
                ret_insts = stale_ret_inst_stamp;
            }
            else
            {
                stats.config.histogram[config][mode]++;
                return;
            }

            if(this->has_token) { // If we were holding the token last time, advance it.
                has_token = false;
                advance_token(CPU);
            } else if(tokens[CPU]) { // If we have the token now, mark our tracker
                has_token = true;
            }

            // Change policy.
            double running_IPC;
            if (champsim::def::d_ucb_use_global_reward)
            {
                running_IPC = 0;
                for (size_t i = 0; i < NUM_CPUS; i++)
                {
                    running_IPC += (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]);
                }
                running_IPC /= (double)NUM_CPUS;
            }
            else
            {
                running_IPC = (double)(ret_insts - ret_inst_stamp) / (double)(cpu_cycle - cycle_stamp);
            }
            double avg_IPC = reward_vec[(uint64_t)config];
            double d_selections = num_d_sel_vec[(uint64_t)config];
            // selections is updated in get_winner_config according to Nm(t) = 1 + g * Nm(t-1).
            // thus, selections - 1 is the g * Nm(t-1) value. Thus this is the equation for updating the reward.
            reward_vec[(uint64_t)config] = (avg_IPC * (d_selections - 1) + (running_IPC / IPC_norm)) / d_selections;
            Config old_config = config;

            if ((time_steps == (uint16_t)active_num_configs) && (champsim::def::normalize_reward_rr == 1))
            {

                // Traverse rew vector to find average
                double total_rew_rr = 0.0;
                for (auto it = reward_vec.begin(); it != reward_vec.end(); it++)
                {
                    total_rew_rr += *it;
                }

                // Set IPC_norm to average
                IPC_norm = total_rew_rr / ((uint16_t)active_num_configs);

                // Normalize existing vector values with average
                for (auto it = reward_vec.begin(); it != reward_vec.end(); it++)
                {
                    *it = *it / IPC_norm;
                }
            }

            bool initial_exploration = (random_rr_arm != (uint32_t) active_num_configs);
            config = get_winner_config();

            if (old_config != config)
            {
                
                if (champsim::def::d_ucb_limit_explorers && // Must be limiting explorers
                    !initial_exploration &&                 // Must not be in the initial round-robin phase
                    !tokens[CPU])                   // Must not possess an exploration token
                {
                    // Cannot exceed the allowable limit for our explorers
                    config = old_config;

                    NO_EXPLORE();
                }
                else
                {
                    EXPLORE();
                }
            }
            else
            {
                // Since we don't plan on exploring, we can advance the token early.
                if(tokens[CPU]) {
                    this->has_token = false;
                    advance_token(CPU);
                }

                NO_EXPLORE();
            }

            if (champsim::def::d_ucb_use_copycat)
            { // If other cores are copying from us, make sure to provide an update to them.
                d_ucb_copycat_policy[CPU] = (uint64_t)config;
            }

            access_counter = 0;
            cycle_stamp = cpu_cycle;
            ret_inst_stamp = ret_insts;

            if (champsim::def::d_ucb_use_global_reward)
            {
                core_cycle_counts = cycle_counts;
                core_insts_retired = retired_counts;
            }

            vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(cpu_cycle, (uint16_t)config));
            rewards_over_time.push_back(reward_vec);
        }
    }

    // Set the degrees of our prefetchers
    streamer->set_pref_degree(get_streamer_degree(config));
    stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

    stats.config.histogram[config][mode]++;
}

bandit_power7::Config bandit_power7::get_winner_config()
{
    // If we're enforcing a single arm choice, then choose that.
    if (champsim::def::force_arm != -1) {
        return (Config)champsim::def::force_arm;
    }

    // Inserting random round robin probability.
    if (random_rr_arm == (uint32_t)active_num_configs)
    {
        double coin = (double)rand() / (double)RAND_MAX;
        if (coin < champsim::def::random_rr_prob)
        {
            random_rr_arm = 0;
        }
    }

    double max_util = -0.0001;
    double curr_policy_util = -0.0001;
    Config best_cfg = (Config)0;

    if (random_rr_arm == (uint32_t)active_num_configs)
    {
        if (champsim::def::d_ucb_limit_resources)
        {
            // Compute the utilities of all of the actions
            double utils[Config::NumConfigs];
            for (uint32_t index = 0; index < (uint32_t)active_num_configs; ++index)
            {
                double times_tried = (num_d_sel_vec[index] > 0.00001) ? num_d_sel_vec[index] : 0.00001;
                utils[index] = reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(std::log(d_time_steps) / times_tried);
            }

            // Sort the configs by their expected performance.
            // Using an inefficient sort here because this list shouldn't be too long (hopefully)
            uint32_t sorted_indices[Config::NumConfigs];
            for (uint32_t index = 0; index < (uint32_t)active_num_configs; ++index)
            {
                uint32_t sorted_position = 0;
                for (uint32_t other = 0; other < (uint32_t)active_num_configs; ++index)
                {
                    if (other == index)
                        continue;

                    if (utils[other] > utils[index] || ((utils[other] == utils[index]) && (other < index)))
                    {
                        sorted_position++;
                    }
                }

                sorted_indices[sorted_position] = index;
            }

            // Prune the configs based on the resource consumption: if a more-demanding policy is predicted to provide
            // less utility than a less-demanding policy, then we don't want to consider it at all.
            uint32_t feasible_configs[Config::NumConfigs];
            uint32_t num_feasible_configs = 0;
            for (uint32_t i = 0; i < (uint32_t)active_num_configs; ++i)
            {
                if (i == 0 || get_demand((Config)feasible_configs[num_feasible_configs - 1]) > get_demand((Config)sorted_indices[i - 1]))
                {
                    feasible_configs[num_feasible_configs] = sorted_indices[i];
                    num_feasible_configs++;
                }
            }

            // Determine the proper action to take, based on the expected marginal utility and the average marginal
            // utility of the system.
            // TODO: need to account for demand level and the rate of accesses coming from the current program.
            Config chosen_config = Config::Off;
            for (uint32_t i = 0; i < num_feasible_configs - 1; ++i)
            {
                double scaled_consumption = (1 + get_demand((Config)feasible_configs[i])) * (((double)access_counter) / (double)(CPU_CYCLE(CPU) - cycle_stamp));
                double marginal_benefit = utils[feasible_configs[i]] - utils[feasible_configs[i + 1]];

                // TODO: check if this consumption would push us over the system limit,
                //       and if it would, check whether the marginal benefit that we would
                //       see from this is worth pursuing anyways.
                (void)(scaled_consumption);
                (void)(marginal_benefit);
            }
            // TODO
            (void)chosen_config;
        }
        else
        {
            for (uint32_t index = 0; index < (uint32_t)active_num_configs; ++index)
            {
                double times_tried = (num_d_sel_vec[index] > 0.00001) ? num_d_sel_vec[index] : 0.00001;
                double cur_util = reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(std::log(d_time_steps) / times_tried);

                if (index == config)
                {
                    curr_policy_util = cur_util;
                }

                if (cur_util > max_util)
                {
                    max_util = cur_util;
                    best_cfg = (Config)index;
                }
            }

            assert(max_util > 0 && curr_policy_util > 0);

            if (champsim::def::d_ucb_hysteresis > (max_util - curr_policy_util) / curr_policy_util)
            {
                // The possible improvement from changing policy is less than
                // our hysteresis setting, so we'll stick with the same policy.
                best_cfg = config;
            }
        }
    }
    else
    {
        best_cfg = (Config)random_rr_arm;
        random_rr_arm++;
    }
    // Timestep update is done here.
    d_time_steps = 0.0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++)
    {
        if (cfg_it == (uint64_t)best_cfg)
        {
            num_d_sel_vec[cfg_it] = 1.0 + gamma * num_d_sel_vec[cfg_it];
        }
        else
        {
            num_d_sel_vec[cfg_it] = gamma * num_d_sel_vec[cfg_it];
        }
        d_time_steps += num_d_sel_vec[cfg_it];
    }
    time_steps++;
    return best_cfg;
}

void bandit_power7::invoke_prefetcher_next_line(champsim::address address)
{
    stats.pred.total++;
    champsim::block_number pf_addr{address};
    prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t bandit_power7::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in) 
{
    return CPU;
}

void bandit_power7::prefetcher_cycle_operate() 
{
    stride_pref->prefetcher_cycle_operate();
    streamer->prefetcher_cycle_operate();
}

void bandit_power7::print_config()
{
    std::cout << "power7 config:" << std::endl
              << "champsim::def::power7_default_streamer_degree " << champsim::def::power7_default_streamer_degree << std::endl
              << "champsim::def::bandit_variant " << champsim::def::bandit_variant << std::endl
              << "champsim::def::d_ucb_gamma " << champsim::def::d_ucb_gamma << std::endl
              << "champsim::def::power7_explore_epoch " << champsim::def::power7_explore_epoch << std::endl
              << "champsim::def::update_latency " << champsim::def::update_latency << std::endl
              << "champsim::def::random_rr_prob " << champsim::def::random_rr_prob << std::endl
              << "champsim::def::exploration_bonus " << champsim::def::exploration_bonus << std::endl
              << "champsim::def::use_all_configs " << champsim::def::use_all_configs << std::endl
              << "champsim::def::force_arm " << champsim::def::force_arm << std::endl
              << "champsim::def::normalize_reward_rr " << champsim::def::normalize_reward_rr << std::endl
              << "champsim::def::d_ucb_limit_explorers " << champsim::def::d_ucb_limit_explorers << std::endl
              << "champsim::def::d_ucb_use_copycat " << champsim::def::d_ucb_use_copycat << std::endl
              << "champsim::def::d_ucb_copycat_masters " << champsim::def::d_ucb_copycat_masters << std::endl
              << "champsim::def::d_ucb_use_global_reward " << champsim::def::d_ucb_use_global_reward << std::endl
              << "champsim::def::d_ucb_hysteresis " << champsim::def::d_ucb_hysteresis << std::endl
              << std::endl;
}

void bandit_power7::prefetcher_final_stats() 
{
    print_config();

    std::cout << "power7.called " << stats.called << std::endl
         << "power7.mode.explore " << stats.mode.explore << std::endl
         << "power7.mode.exploit " << stats.mode.exploit << std::endl
         << "power7.mode.explore_to_exploit " << stats.mode.explore_to_exploit << std::endl
         << "power7.mode.exploit_to_explore " << stats.mode.exploit_to_explore << std::endl
         << std::endl;

    for (uint32_t cfg = 0; cfg < (uint32_t)active_num_configs; ++cfg)
    {
        for (uint32_t md = (uint32_t)Mode::Explore; md < (uint32_t)Mode::NumModes; ++md)
        {
            std::cout << "power7.config." << get_config_string((Config)cfg) << "." << get_mode_string((Mode)md) << " " << stats.config.histogram[cfg][md] << std::endl;
        }
    }
    std::cout << std::endl;

    std::cout << "power7.pred.total " << stats.pred.total << std::endl
         << "power7.pred.streamer " << stats.pred.streamer << std::endl
         << "power7.pred.stride " << stats.pred.stride << std::endl
         << std::endl;

    bool is_copycat = champsim::def::d_ucb_use_copycat && CPU >= champsim::def::d_ucb_copycat_masters;

    std::cout << std::endl;
    std::cout << "Vector of configurations in time:" << std::endl;
    for (uint64_t i = 0; i < vec_cfg_stats.size(); i++)
    {
        std::cout << vec_cfg_stats[i].first << "," << vec_cfg_stats[i].second;

        if(!is_copycat) { // Copycats don't log rewards
            std::cout << "; [ ";
            for(uint64_t j = 0; j < active_num_configs; j++) {
                std::cout << j << ":" << rewards_over_time[i][j] << " ";
            }
            std::cout << "]";
        }

        std::cout << std::endl;
    }

    streamer->prefetcher_final_stats();
    stride_pref->prefetcher_final_stats();
}
