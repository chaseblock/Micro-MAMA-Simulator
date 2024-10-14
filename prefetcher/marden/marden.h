#pragma once

#include "address.h"
#include "champsim.h"
#include "modules.h"
#include "streamer.h"
#include "ip_stride.h"

#define NUM_PRUNED_CONFIGS 12


struct marden : public champsim::modules::prefetcher {

public:
    using champsim::modules::prefetcher::prefetcher;

    enum State
    {
        Content = 0,
        Discontent
    };

    enum Mode
    {
        Explore = 0,
        Exploit,

        NumModes
    };

    // Order based on scan of constant-choice for four-core heterogeneous wokload mixes
    enum Config
    {
        Default = 0, /* streamer degree 4, stride disabled */
        Off, // Should actually follow Deepest
        Shallow,
        S_Shallow,
        S_Shallowest,
        Shallowest,
        S_Medium,
        Deep,
        S_Deep,
        Next_Line,
        N_Deeper,
        S_Deeper,
        
        // Remaining 5 are used for more-arms experiments
        Deeper,
        S_Deepest,
        Deepest,
        // Off, 
        S_Deepest_most,
        Deepest_most,

        NumConfigs
    };

    // Utility functions
    std::string get_config_string(Config cfg);
    std::string get_mode_string(Mode mode);
    uint32_t get_streamer_degree(Config config);
    uint32_t get_stride_degree(Config config);

    // Necessary functions for prefetchers to have
    void prefetcher_initialize();
    uint32_t prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                    uint32_t metadata_in);
    uint32_t prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in);
    void prefetcher_cycle_operate();
    void prefetcher_final_stats();
    void print_config();


private:
    Config config;
    Mode mode;

    struct Stats
    {
        uint64_t called;
        struct
        {
            uint64_t explore;
            uint64_t exploit;
            uint64_t explore_to_exploit;
            uint64_t exploit_to_explore;
        } mode;

        struct
        {
            uint64_t histogram[Config::NumConfigs][Mode::NumModes];
        } config;

        struct
        {
            uint64_t total;
            uint64_t streamer;
            uint64_t stride;
        } pred;
    };

    // We want to print out the learning process: this is how we do that.
    struct StepStats
    {
        StepStats(uint64_t cycle, double min, double max, uint16_t conf)
            : cpu_cycle(cycle), marden_min_reward(min), marden_max_reward(max), 
              config(conf) {} 

        uint64_t cpu_cycle;
        double   marden_min_reward;
        double   marden_max_reward;
        uint16_t config;
    };

    Stats stats = {};

    uint64_t active_num_configs;

    uint64_t access_counter;
    uint64_t cycle_stamp;
    uint64_t ret_inst_stamp;
    uint64_t stale_cycle_stamp;
    uint64_t stale_ret_inst_stamp;

    std::vector<StepStats> vec_cfg_stats;

    ip_stride *stride_pref;
    Streamer *streamer;

    State content_state = State::Discontent;
    double marden_max_reward = 0;
    double marden_min_reward = 0;


    void update_prefetcher();
    void invoke_prefetcher_next_line(champsim::address address);
};
