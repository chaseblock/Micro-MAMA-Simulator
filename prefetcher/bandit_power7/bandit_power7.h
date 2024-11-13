#pragma once

#include "address.h"
#include "champsim.h"
#include "modules.h"
#include "streamer.h"
#include "ip_stride.h"

#define NUM_PRUNED_CONFIGS Config::NumConfigs


struct bandit_power7 : public champsim::modules::prefetcher {

public:
    using champsim::modules::prefetcher::prefetcher;

    enum Variant
    {
        D_UCB = 0,

        NumVariants
    };

    enum Mode
    {
        Explore = 0,
        Exploit,

        NumModes
    };

    // Original config from micro-armed bandit
    // enum Config
    // {
    //     Default = 0, /* streamer degree 4, stride disabled */
    //     Off,
    //     Next_Line,
    //     Shallowest, S_Shallowest,
    //     S_Medium,
    //     Deeper, S_Deeper, N_Deeper,
    //     Deepest_most, S_Deepest_most,
    //     //The rest 6 are used only for more arms experiment.
    //     Shallow, S_Shallow,
    //     Deep, S_Deep,
    //     Deepest, S_Deepest,
    //     NumConfigs
    // };

    // Order based on scan of constant-choice for four-core heterogeneous wokload mixes
    // enum Config
    // {
    //     Default = 0,    /* streamer degree 5, stride disabled */ // Total=5
    //     Off,            // Total=0
    //     Shallow,        // Total=3
    //     S_Shallow,      // Total=5
    //     S_Shallowest,   // Total=4
    //     Shallowest,     // Total=2
    //     S_Medium,       // Total=8
    //     Deep,           // Total=5
    //     S_Deep,         // Total=9
    //     Next_Line,      // Total=1
    //     N_Deeper,       // Total=7
    //     S_Deeper,       // Total=14
        
    //     // Remaining 5 are used for more-arms experiments
    //     Deeper,         // Total=6
    //     S_Deepest,      // Total=15
    //     Deepest,        // Total=7
    //     // Off, 
    //     S_Deepest_most, // Total=30
    //     Deepest_most,   // Total=15

    //     NumConfigs
    // };

    // Same as above, but ordered in terms of aggressiveness, so that we can get nice plots
    // enum Config
    // {
    //     Off,            // Total=0
    //     Next_Line,      // Total=1
    //     Shallowest,     // Total=2
    //     Shallow,        // Total=3
    //     S_Shallowest,   // Total=4
    //     Default,    /* streamer degree 5, stride disabled */ // Total=5
    //     S_Shallow,      // Total=5
    //     Deep,           // Total=5
    //     N_Deeper,       // Total=7
    //     S_Medium,       // Total=8
    //     S_Deep,         // Total=9
    //     S_Deeper,       // Total=14
        
    //     // Remaining 5 are used for more-arms experiments
    //     // Deeper,         // Total=6
    //     // S_Deepest,      // Total=15
    //     // Deepest,        // Total=7
    //     // // Off, 
    //     // S_Deepest_most, // Total=30
    //     // Deepest_most,   // Total=15

    //     Deeper,         // Total=6
    //     Deepest,        // Total=7
    //     S_Deepest,      // Total=15
    //     Deepest_most,   // Total=15
    //     S_Deepest_most, // Total=30

    //     NumConfigs
    // };

    // Totally ordered in terms of aggressiveness (no pruning)
    enum Config
    {
        Off,            // Total=0
        Next_Line,      // Total=1
        Shallowest,     // Total=2
        Shallow,        // Total=3
        S_Shallowest,   // Total=4
        Default,    /* streamer degree 4, stride disabled */ // Total=4
        S_Shallow,      // Total=5
        Deep,           // Total=5
        Deeper,         // Total=6
        Deepest,        // Total=7
        N_Deeper,       // Total=7
        S_Medium,       // Total=8
        S_Deep,         // Total=9
        S_Deeper,       // Total=14
        Deepest_most,   // Total=15
        S_Deepest,      // Total=15
        S_Deepest_most, // Total=30

        NumConfigs
    };

    // Utility functions
    std::string get_config_string(Config cfg);
    std::string get_mode_string(Mode mode);
    uint32_t get_streamer_degree(Config config);
    uint32_t get_stride_degree(Config config);
    uint32_t get_demand(Config config);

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
    Variant variant;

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

    Stats stats = {};

    bool has_token = false;

    uint64_t time_steps = 0;
    uint64_t time_since_restart = 1;

    uint64_t random_rr_arm;
    uint64_t active_num_configs;
    double d_time_steps;
    double IPC_norm = 1.0;
    double gamma;

    uint64_t access_counter;
    uint64_t cycle_stamp;
    uint64_t ret_inst_stamp;
    uint64_t stale_cycle_stamp;
    uint64_t stale_ret_inst_stamp;

    std::vector<uint64_t> core_insts_retired;
    std::vector<uint64_t> core_cycle_counts;

    std::vector<double> num_d_sel_vec;
    std::vector<double> reward_vec;
    std::vector<std::vector<double>> rewards_over_time;
    std::vector<std::pair<uint64_t,uint16_t>> vec_cfg_stats;
    std::vector<double> ipc_over_time;

    std::vector<uint64_t> cycle_counts;
    std::vector<uint64_t> retired_counts;

    ip_stride *stride_pref;
    Streamer *streamer;

    void update_prefetcher_d_ucb();
    void update_prefetcher_marden();
    void update_prefetcher_exp3();

    Config get_winner_config(double &old_util, double &new_util);
    void invoke_prefetcher_next_line(champsim::address address);
};
