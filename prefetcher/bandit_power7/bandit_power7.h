#pragma once

#include "address.h"
#include "champsim.h"
#include "modules.h"
#include "streamer.h"
#include "stride.h"

// TODO: get a proper configuration system set up
constexpr uint64_t power7_explore_epoch = 1000;
constexpr uint32_t power7_default_streamer_degree = 4;
constexpr double exploration_bonus = 0.04;
constexpr bool normalize_reward_rr = 1;
constexpr bool use_all_configs = false;
constexpr double d_ucb_gamma = 0.999;
constexpr double random_rr_prob = 0.001;
constexpr uint64_t update_latency = 50;
constexpr bool d_ucb_use_copycat = false;
constexpr size_t d_ucb_copycat_masters = 1;
constexpr bool d_ucb_use_global_reward = false;
constexpr size_t d_ucb_limit_explorers = 0;
constexpr bool d_ucb_limit_resources = false;
// #define d_ucb_system_resource_limit

#define NUM_PRUNED_CONFIGS 11


struct bandit_power7 : public champsim::modules::prefetcher {

public:
    using champsim::modules::prefetcher::prefetcher;

    enum Mode
    {
        Explore = 0,
        Exploit,

        NumModes
    };

    enum Config
    {
        Default = 0, /* streamer degree 4, stride disabled */
        Off,
        Next_Line,
        Shallowest, S_Shallowest,
        S_Medium,
        Deeper, S_Deeper, N_Deeper,
        Deepest_most, S_Deepest_most,
        //The rest 6 are used only for more arms experiment.
        Shallow, S_Shallow,
        Deep, S_Deep,
        Deepest, S_Deepest,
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

    Stats stats = {};

    uint64_t time_steps = 0;
    uint64_t time_since_restart = 1;

    uint64_t random_rr_arm;
    uint64_t active_num_configs;
    double d_time_steps;
    double IPC_norm;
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
    std::vector<std::pair<uint64_t,uint16_t>> vec_cfg_stats;

    StridePrefetcher *stride;
    Streamer *streamer;

    void update_prefetcher_d_ucb();
    Config get_winner_config();
    void invoke_prefetcher_next_line(champsim::address address);
};
