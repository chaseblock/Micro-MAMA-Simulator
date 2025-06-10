#pragma once

#include "address.h"
#include "champsim.h"
#include "modules.h"
#include "streamer.h"
#include "ip_stride.h"

#define NUM_PRUNED_CONFIGS Config::NumConfigs


struct naive_sampling : public champsim::modules::prefetcher {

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

    struct config_record {
        double n;
        double ipc;
        std::vector<uint64_t> conf;
        std::vector<uint64_t> conf_l1d;
    };

    Stats stats = {};

    struct global_context {
        std::vector<config_record> global_rewards;
        
        double arbit_rewards[2];
        double arbit_n_sel[2];
        double arbit_IPC_norm;

        double M2;
    };

public:
    static std::vector<bool> phase_done;
    static bool phase_override;
    static bool global_phase;
    static uint64_t last_phase_cycle;
    static uint64_t phase_count;
    static uint64_t next_gstep;
    static std::vector<uint64_t> global_config;
    static std::vector<uint64_t> global_l1d_config;
    static bool statics_initialized;
    static bool low_exploration;
    static std::vector<uint64_t> prior_best;
    static std::vector<global_context> contexts;
    static uint64_t context;
    static vector<double*> IPC_norms;
    static vector<uint64_t> non_reuse_counters;
    static vector<uint64_t> access_counter;
    static std::vector<bool> use_global_reward;

    // Used when in stale-data mode
    static bool stale_global_phase;
    static std::vector<uint64_t> stale_global_config;
    static std::vector<uint64_t> stale_global_l1d_config;
    
    static uint64_t stale_context;

    static std::vector<uint64_t> core_insts_retired;
    static std::vector<uint64_t> core_cycle_counts;

    static std::vector<uint64_t> cycle_counts;
    static std::vector<uint64_t> retired_counts;

    static double global_reward;

private:
    double stale_ipc_update = -1;
    Config stale_config;


    std::vector<double> reward_vec;
    std::vector<double> num_d_sel_vec;
    double d_time_steps;

    uint64_t active_num_configs;
    double gamma;

    uint64_t local_timesteps = 0;
    double IPC_norm = 1;
    uint64_t local_rr_arm;
    uint64_t rr_count = 2; // Number of times to do a round-robin scan.
                           // Progressively decremented.
                           // The global supervisor will start listening when rr_count=1,
                           //   and will be enabled when rr_count=0

    uint64_t stale_cycle_stamp;
    uint64_t stale_phase_count;

    std::vector<std::vector<double>> rewards_over_time;
    // [timestep][config][entry]
    std::vector<std::vector<std::vector<config_record>>> global_rewards_time;
    std::vector<std::pair<uint64_t,uint16_t>> vec_cfg_stats;
    std::vector<double> ipc_over_time;
    std::vector<bool> global_opt_over_time;
    std::vector<double> global_reward_over_time;

    ip_stride *stride_pref;
    Streamer *streamer;

    void update_context();
    void update_prefetcher();
    Config get_winner_config();

    bool should_enable_global_reward();
    bool should_enable_global_coordination();
    
    void invoke_prefetcher_next_line(champsim::address address);
};
