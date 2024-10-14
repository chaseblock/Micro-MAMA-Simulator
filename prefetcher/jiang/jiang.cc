#include "jiang.h"

#include "cache.h"

#include <vector>
#include <iostream>

#define CPU (intern_->cpu)
#define CPU_CYCLE(cpu) (champsim::get_cpu_cycles(cpu))
#define CPU_INSTR(cpu) (champsim::get_cpu_instrs(cpu))

#define EXPLORE()                       \
    {                                   \
        stats.mode.explore++;           \
    }

#define NO_EXPLORE()                    \
    {                                   \
        stats.mode.exploit++;           \
    }

std::string jiang::get_config_string(Config cfg)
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

std::string jiang::get_mode_string(Mode md)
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

uint32_t jiang::get_streamer_degree(Config cfg)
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

uint32_t jiang::get_stride_degree(Config cfg)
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

void jiang::prefetcher_initialize() 
{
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

uint32_t jiang::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                uint32_t metadata_in) 
{
    stats.called++;

    update_prefetcher();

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

void jiang::update_prefetcher()
{
    access_counter++;

    uint64_t cpu_cycle = CPU_CYCLE(CPU);
    uint64_t ret_insts = CPU_INSTR(CPU);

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
        current_policy_cum_perf += running_IPC;
        current_policy_perf_count += 1;

        double avg_IPC = reward_vec[(uint64_t)config];
        double d_selections = num_d_sel_vec[(uint64_t)config];
        // selections is updated in get_winner_config according to Nm(t) = 1 + g * Nm(t-1).
        // thus, selections - 1 is the g * Nm(t-1) value. Thus this is the equation for updating the reward.
        reward_vec[(uint64_t)config] = (avg_IPC * (d_selections - 1) + (running_IPC / IPC_norm)) / d_selections;
        Config old_config = config;

        // Determine whether we need to run a restart check
        if (!reset_test && time_since_restart >= min_reset_steps && ((time_since_restart - 1) & time_since_restart) == 0) {
            reward_vec_bak = reward_vec;
            num_d_sel_vec_bak = num_d_sel_vec;
            d_time_steps_bak = d_time_steps;
            original_policy_perf = current_policy_cum_perf / (double)current_policy_perf_count;

            std::fill(reward_vec.begin(), reward_vec.end(), 0);
            std::fill(num_d_sel_vec.begin(), num_d_sel_vec.end(), 0);
            d_time_steps = 0;
            random_rr_arm = 0;
            current_policy_cum_perf = 0;
            current_policy_perf_count = 0;

            reset_test_len = time_since_restart >> 3;
            reset_test = true;
        } else if (reset_test && reset_test_len == 0) {
            reset_test = false;

            // judge the results of the reset test
            auto reset_experiment_value = current_policy_cum_perf / (double)current_policy_perf_count;
            // std::cout << "Reset-value: " << reset_experiment_value << ", original_value: " << original_policy_perf 
            //           << ", change: " << ((reset_experiment_value - original_policy_perf) / original_policy_perf)
            //           << std::endl;
            if((reset_experiment_value - original_policy_perf) / original_policy_perf < champsim::def::jiang_thresh) {
                // The reset did not buy us anything, so we'll reset to
                // what we had already learned before this.
                reward_vec = reward_vec_bak;
                num_d_sel_vec = num_d_sel_vec_bak;
                d_time_steps = d_time_steps_bak;

                current_policy_cum_perf = 0; // TODO: I'm not being consistent about how long we profile each segment here.
                current_policy_perf_count = 0;
            } else {
                time_since_restart = 0;
            }
        }

        if ((time_steps == (uint16_t)active_num_configs) && (champsim::def::normalize_reward_rr == 1))
        {

            // Traverse raw vector to find average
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

        config = get_winner_config();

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

        if (champsim::def::d_ucb_use_global_reward)
        {
            core_cycle_counts = cycle_counts;
            core_insts_retired = retired_counts;
        }

        vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(cpu_cycle, (uint16_t)config));
        rewards_over_time.push_back(reward_vec);
    }

    // Set the degrees of our prefetchers
    streamer->set_pref_degree(get_streamer_degree(config));
    stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

    stats.config.histogram[config][mode]++;
}

jiang::Config jiang::get_winner_config()
{
    // If we're enforcing a single arm choice, then choose that.
    if (champsim::def::force_arm != -1) {
        return (Config)champsim::def::force_arm;
    }

    double max_util = -0.0001;
    double curr_policy_util = -0.0001;
    Config best_cfg = (Config)0;

    if (random_rr_arm == (uint32_t)active_num_configs)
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
    time_since_restart++;
    if(reset_test && reset_test_len > 0) {
        reset_test_len--;
    }
    return best_cfg;
}

void jiang::invoke_prefetcher_next_line(champsim::address address)
{
    stats.pred.total++;
    champsim::block_number pf_addr{address};
    prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t jiang::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in) 
{
    return CPU;
}

void jiang::prefetcher_cycle_operate() 
{
    stride_pref->prefetcher_cycle_operate();
    streamer->prefetcher_cycle_operate();
}

void jiang::print_config()
{
    std::cout << "power7 config:" << std::endl
              << "champsim::def::power7_default_streamer_degree " << champsim::def::power7_default_streamer_degree << std::endl
              << "champsim::def::d_ucb_gamma " << champsim::def::d_ucb_gamma << std::endl
              << "champsim::def::power7_explore_epoch " << champsim::def::power7_explore_epoch << std::endl
              << "champsim::def::update_latency " << champsim::def::update_latency << std::endl
              << "champsim::def::exploration_bonus " << champsim::def::exploration_bonus << std::endl
              << "champsim::def::use_all_configs " << champsim::def::use_all_configs << std::endl
              << "champsim::def::force_arm " << champsim::def::force_arm << std::endl
              << "champsim::def::normalize_reward_rr " << champsim::def::normalize_reward_rr << std::endl
              << "champsim::def::d_ucb_use_global_reward " << champsim::def::d_ucb_use_global_reward << std::endl
              << std::endl;
}

void jiang::prefetcher_final_stats() 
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

    std::cout << std::endl;
    std::cout << "Vector of configurations in time:" << std::endl;
    for (uint64_t i = 0; i < vec_cfg_stats.size(); i++)
    {
        std::cout << vec_cfg_stats[i].first << "," << vec_cfg_stats[i].second;

        std::cout << "; [ ";
        for(uint64_t j = 0; j < active_num_configs; j++) {
            std::cout << j << ":" << rewards_over_time[i][j] << " ";
        }
        std::cout << "]";

        std::cout << std::endl;
    }

    streamer->prefetcher_final_stats();
    stride_pref->prefetcher_final_stats();
}
