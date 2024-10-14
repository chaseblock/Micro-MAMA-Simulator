#include "marden.h"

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

std::string marden::get_config_string(Config cfg)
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

std::string marden::get_mode_string(Mode md)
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

uint32_t marden::get_streamer_degree(Config cfg)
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

uint32_t marden::get_stride_degree(Config cfg)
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

void marden::prefetcher_initialize() 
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
    access_counter = 0;
    cycle_stamp = 0;
    ret_inst_stamp = 0;

    /* create component prefetchers */
    streamer = new Streamer(intern_);
    assert(streamer);
    stride_pref = new ip_stride(intern_);
    assert(stride_pref);
}

uint32_t marden::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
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

/**
 * A scheme based on Marden et al. (https://ieeexplore.ieee.org/stamp/stamp.jsp?tp=&arnumber=6426834)
 * 
 * Here, we ignore the 'c' term, since for large enough
 * n, e**c becomes negligible.
 */
void marden::update_prefetcher()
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
        content_state = ((double)rand() / (double)RAND_MAX) < std::pow(champsim::def::marden_epsilon, 1 - normalized_reward)
                        ? State::Content
                        : State::Discontent;

        if(content_state == State::Content) {
            config = config;
        } else {
            // We are discontent, so we will pick a new policy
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

        vec_cfg_stats.push_back(StepStats(
            cpu_cycle,
            marden_min_reward,
            marden_max_reward,
            (uint16_t)config
        ));
    }

    stats.config.histogram[config][mode]++;
}

void marden::invoke_prefetcher_next_line(champsim::address address)
{
    stats.pred.total++;
    champsim::block_number pf_addr{address};
    prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t marden::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in) 
{
    return CPU;
}

void marden::prefetcher_cycle_operate() 
{
    stride_pref->prefetcher_cycle_operate();
    streamer->prefetcher_cycle_operate();
}

void marden::print_config()
{
    std::cout << "marden config:" << std::endl
              << "champsim::def::power7_default_streamer_degree " << champsim::def::power7_default_streamer_degree << std::endl
              << "champsim::def::power7_explore_epoch " << champsim::def::power7_explore_epoch << std::endl
              << "champsim::def::update_latency " << champsim::def::update_latency << std::endl
              << "champsim::def::use_all_configs " << champsim::def::use_all_configs << std::endl
              << std::endl;
}

void marden::prefetcher_final_stats() 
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
        std::cout << vec_cfg_stats[i].cpu_cycle << "," << vec_cfg_stats[i].config
                  << "(" << vec_cfg_stats[i].marden_min_reward << "," << vec_cfg_stats[i].marden_max_reward << ")"
                  << std::endl;
    }

    streamer->prefetcher_final_stats();
    stride_pref->prefetcher_final_stats();
}
