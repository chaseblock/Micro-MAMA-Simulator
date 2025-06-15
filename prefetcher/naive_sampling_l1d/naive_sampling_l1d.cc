#include "naive_sampling_l1d.h"
#include "naive_sampling.h"

#include <iostream>
#include <vector>
#include <numeric>
#include <filesystem>

#include "cache.h"

#define CPU (intern_->cpu)
#define NAME (intern_->NAME)
#define CPU_CYCLE(cpu) (champsim::get_cpu_cycles(cpu))
#define CPU_INSTR(cpu) (champsim::get_cpu_instrs(cpu))

// Easy macro to make sure we don't divide by zero accidentally
#define NONZERO_NUM_INSTRUCTIONS(cpu) ((retired_counts[i] - core_insts_retired[i]) + 1)

// #define CHECKPOINT() std::cout << "Checkpoint " << __FILE__ << ":" << __LINE__ << std::endl
#define CHECKPOINT()

// Random permutations for the initial exploration
// constexpr int RANDOM_PERMS[32][13] = {
//   {2, 11, 10, 9, 7, 8, 6, 0, 12, 3, 1, 4, 5},
//   {8, 1, 12, 10, 6, 0, 7, 9, 2, 4, 11, 5, 3},
//   {7, 4, 9, 5, 12, 8, 0, 3, 6, 1, 11, 10, 2},
//   {0, 4, 6, 3, 9, 7, 8, 11, 12, 2, 10, 1, 5},
//   {7, 0, 5, 3, 1, 12, 8, 6, 10, 2, 4, 9, 11},
//   {12, 5, 2, 4, 9, 6, 10, 1, 11, 3, 7, 0, 8},
//   {2, 11, 4, 1, 10, 8, 12, 6, 0, 5, 3, 7, 9},
//   {7, 5, 9, 2, 10, 8, 12, 3, 1, 0, 11, 4, 6},
//   {3, 0, 7, 5, 12, 9, 10, 11, 1, 6, 8, 4, 2},
//   {0, 7, 5, 12, 6, 10, 4, 2, 8, 1, 9, 3, 11},
//   {5, 0, 1, 9, 6, 12, 4, 11, 2, 7, 3, 10, 8},
//   {6, 1, 0, 8, 5, 11, 2, 12, 7, 3, 10, 4, 9},
//   {4, 12, 7, 8, 1, 6, 2, 9, 0, 5, 11, 3, 10},
//   {8, 4, 2, 3, 7, 5, 1, 11, 12, 6, 0, 10, 9},
//   {10, 12, 3, 5, 9, 0, 4, 11, 7, 2, 1, 6, 8},
//   {5, 6, 10, 7, 12, 11, 2, 0, 1, 8, 4, 9, 3},
//   {11, 0, 1, 12, 7, 9, 4, 6, 8, 10, 3, 2, 5},
//   {3, 7, 11, 5, 12, 8, 4, 2, 1, 9, 10, 0, 6},
//   {6, 9, 1, 5, 10, 3, 11, 12, 8, 2, 0, 7, 4},
//   {8, 12, 0, 4, 5, 10, 1, 9, 11, 3, 2, 6, 7},
//   {12, 6, 1, 8, 10, 0, 5, 2, 9, 7, 3, 11, 4},
//   {11, 1, 6, 8, 9, 12, 0, 7, 2, 3, 10, 4, 5},
//   {12, 1, 3, 9, 5, 10, 6, 4, 11, 2, 8, 7, 0},
//   {9, 0, 10, 6, 5, 2, 8, 3, 11, 4, 12, 7, 1},
//   {4, 5, 11, 0, 1, 3, 6, 9, 2, 10, 12, 7, 8},
//   {0, 9, 2, 4, 6, 8, 3, 11, 5, 12, 7, 10, 1},
//   {11, 9, 4, 0, 5, 10, 1, 6, 8, 3, 7, 2, 12},
//   {1, 2, 9, 8, 4, 6, 5, 7, 0, 12, 10, 3, 11},
//   {8, 0, 3, 12, 4, 2, 7, 9, 6, 11, 10, 5, 1},
//   {12, 9, 0, 11, 1, 7, 3, 6, 10, 4, 2, 8, 5},
//   {4, 9, 3, 5, 10, 0, 2, 7, 1, 8, 6, 12, 11},
//   {2, 11, 3, 10, 9, 6, 0, 4, 5, 12, 8, 1, 7}
// };

constexpr int RANDOM_PERMS[32][13] = {
  {2, 0, 3, 1, 4, 5},
  {1, 0, 2, 4, 5, 3},
  {4, 5, 0, 3, 1, 2},
  {0, 4, 3, 2, 1, 5},
  {0, 5, 3, 1, 2, 4},
  {5, 2, 4, 1, 3, 0},
  {2, 4, 1, 0, 5, 3},
  {5, 2, 3, 1, 0, 4},
  {3, 0, 5, 1, 4, 2},
  {0, 5, 4, 2, 1, 3},
  {5, 0, 1, 4, 2, 3},
  {1, 0, 5, 2, 3, 4},
  {4, 1, 2, 0, 5, 3},
  {4, 2, 3, 5, 1, 0},
  {3, 5, 0, 4, 2, 1},
  {5, 2, 0, 1, 4, 3},
  {0, 1, 4, 3, 2, 5},
  {3, 5, 4, 2, 1, 0},
  {1, 5, 3, 2, 0, 4},
  {0, 4, 5, 1, 3, 2},
  {1, 0, 5, 2, 3, 4},
  {1, 0, 2, 3, 4, 5},
  {1, 3, 5, 4, 2, 0},
  {0, 5, 2, 3, 4, 1},
  {4, 5, 0, 1, 3, 2},
  {0, 2, 4, 3, 5, 1},
  {4, 0, 5, 1, 3, 2},
  {1, 2, 4, 5, 0, 3},
  {0, 3, 4, 2, 5, 1},
  {0, 1, 3, 4, 2, 5},
  {4, 3, 5, 0, 2, 1},
  {2, 3, 0, 4, 5, 1}
};

#define EXPLORE()         \
  {                       \
    stats.mode.explore++; \
    mode = Mode::Explore; \
  }

#define NO_EXPLORE()      \
  {                       \
    stats.mode.exploit++; \
    mode = Mode::Exploit; \
  }

/**
 * Hacky solution for getting the MSHR occupancy of a cache.
 */
extern double average_mshr_occupancy(std::string name);

extern double get_perfect_trace_norm(std::string trace_name);

std::string naive_sampling_l1d::get_config_string(Config cfg)
{
  switch (cfg) {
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
  // case Config::S_Shallow:
  //   return "S_Shallow";
  // case Config::N_Deeper:
  //   return "N_Deeper";
  // case Config::S_Medium:
  //   return "S_Medium";
  // case Config::Deep:
  //   return "Deep";
  // case Config::S_Deep:
  //   return "S_Deep";
  // case Config::Deeper:
  //   return "Deeper";
  // case Config::S_Deeper:
  //   return "S_Deeper";
  // case Config::Deepest:
  //  return "Deepest";
  // case Config::S_Deepest:
  //   return "S_Deepest";
  // case Config::Deepest_most:
  //   return "Deepest_most";
  // case Config::S_Deepest_most:
  //   return "S_Deepest_most";
  default:
    return "UNK";
  }
}

std::string naive_sampling_l1d::get_mode_string(Mode md)
{
  switch (md) {
  case Mode::Explore:
    return "Explore";
  case Mode::Exploit:
    return "Exploit";
  default:
    return "UNK";
  }
}

uint32_t naive_sampling_l1d::get_streamer_degree(Config cfg)
{
  switch (cfg) {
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
  // case Config::S_Shallow:
  //   return 3;
  // case Config::S_Medium:
  //   return 4;
  // case Config::Deep:
  // case Config::S_Deep:
  //   return 5;
  // case Config::Deeper:
  // case Config::N_Deeper:
  // case Config::S_Deeper:
  //   return 6;
  // case Config::Deepest:
  // case Config::S_Deepest:
  //   return 7;
  // case Config::Deepest_most:
  // case Config::S_Deepest_most:
  //   return 15;
  default:
    return champsim::def::power7_default_streamer_degree;
  }
}

uint32_t naive_sampling_l1d::get_stride_degree(Config cfg)
{
  switch (cfg) {
  case Config::Default:
  case Config::Off:
  case Config::Next_Line:
  case Config::Shallowest:
  case Config::Shallow:
  // case Config::Deep:
  // case Config::N_Deeper:
  // case Config::Deeper:
  // case Config::Deepest:
    return 0;
  case Config::S_Shallowest:
  // case Config::S_Shallow:
    return 2;
  // case Config::S_Medium:
  // case Config::S_Deep:
  //  return 4;
  // case Config::S_Deeper:
  // case Config::S_Deepest:
  //   return 8;
  // case Config::S_Deepest_most:
  //   return 15;
  default:
    return 0;
  }
}

uint32_t naive_sampling_l1d::get_demand(Config cfg)
{
  uint32_t total_degree = get_stride_degree(cfg) + get_streamer_degree(cfg);

  if ((config == Config::Next_Line) /*|| (config == Config::N_Deeper)*/) {
    total_degree += 1;
  }

  return total_degree;
}

void naive_sampling_l1d::prefetcher_initialize()
{
  active_num_configs = Config::NumConfigs;

  for (uint16_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
    reward_vec.push_back(0.0);
    num_d_sel_vec.push_back(0.0);
  }

  gamma = champsim::def::ns_global_gamma;
  config = (Config)0;

  local_rr_arm = 0;
  stale_phase_count = 0;

  /* create component prefetchers */
  streamer = new StreamerL1D(intern_);
  assert(streamer);
  stride_pref = new ip_stride_l1d(intern_);
  assert(stride_pref);
}

uint32_t naive_sampling_l1d::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                                  uint32_t metadata_in)
{
  if(naive_sampling::IPC_norms[CPU] == nullptr) {
    if constexpr (champsim::def::perfect_heuristic) {
      extern std::vector<std::string> trace_names;
      
      naive_sampling::IPC_norms[CPU] = new double(get_perfect_trace_norm(trace_names[CPU]));
    } else {
      naive_sampling::IPC_norms[CPU] = &IPC_norm;
    }
  }

  if (intern_->warmup) {
    return 0; // Don't do anything during the warmup phase
  }

  stats.called++;

  update_prefetcher();

  /* invoke each individual prefetcher */
  // At this point they already have the correct parameters.
  streamer->prefetcher_cache_operate(addr, ip, cache_hit, useful_prefetch, type, metadata_in);

  if (stride_pref->PREFETCH_DEGREE > 0) {
    stride_pref->prefetcher_cache_operate(addr, ip, cache_hit, useful_prefetch, type, metadata_in);
  }

  if ((config == Config::Next_Line) /*|| (config == Config::N_Deeper)*/) {
    // Always fetching next line in this config.
    invoke_prefetcher_next_line(addr);
  }

  return 0;
}

void naive_sampling_l1d::prefetcher_cycle_operate()
{
  // Update rewards, etc. if required.

  if(intern_->warmup) {
    // Do nothing else in warmup phase
    return;
  }

  // Update local IPC tracker when phase changes
  if(naive_sampling::phase_count > stale_phase_count) {
    double local_ipc = (double)(naive_sampling::retired_counts[CPU] - core_insts_retired)
                     / (double)(naive_sampling::cycle_counts[CPU]   - core_cycle_counts);
    if constexpr (champsim::def::d_ucb_use_global_reward) {
      local_ipc = naive_sampling::global_reward;
    } else if constexpr (champsim::def::conditional_global_reward) {
      if(naive_sampling::use_global_reward[CPU]) {
        local_ipc = naive_sampling::global_reward;
      }
    }

    // Update the rewards / counts
    for(auto& n : num_d_sel_vec) {
      n *= champsim::def::d_ucb_gamma;
    }

    double ipc_update = local_ipc;
    Config config_to_update = config;
    if constexpr (champsim::def::ns_local_stale_data) {
      ipc_update = stale_ipc_update;
      config_to_update = stale_config;
    }

    if (ipc_update > 0) {
      reward_vec[config_to_update] = (reward_vec[config_to_update] * num_d_sel_vec[config_to_update] + ipc_update / IPC_norm) 
	      				/ (num_d_sel_vec[config_to_update] + 1);
      num_d_sel_vec[config_to_update] += 1.0;
    }

    // Store the IPC update for the next round
    stale_ipc_update = local_ipc;
    stale_config = config;

    d_time_steps = 0;
    for(auto& n : num_d_sel_vec) {
      d_time_steps += n;
    }

    local_timesteps++;

    // Normalize every once and a while
    if(local_timesteps == active_num_configs || !champsim::def::norm_once) {
      if(local_timesteps % active_num_configs == 0) {
        double norm_factor = 0;

        if constexpr (champsim::def::norm_is_max) {
          norm_factor = 0;
          for(auto& r : reward_vec) {
            norm_factor = std::max(norm_factor, r);
          }

          if(norm_factor == 0) {
            norm_factor = 1;
          }
        } else if constexpr (champsim::def::norm_is_min) {
          norm_factor = 999999;
          for(auto& r : reward_vec) {
            if(r > 0) {
              norm_factor = std::min(norm_factor, r);
            }
          }

          if(norm_factor == 999999) {
            norm_factor = 1;
          }
        } else if constexpr (champsim::def::norm_is_ducbmin) {
          size_t smallest_idx = 0;
          for(size_t i = 0; i < reward_vec.size(); i++) {
            if(reward_vec[i] > 0 && reward_vec[smallest_idx] > reward_vec[i]) {
              smallest_idx = i;
            }
          }

          norm_factor = reward_vec[smallest_idx] + champsim::def::exploration_bonus * std::sqrt(std::log(d_time_steps) / num_d_sel_vec[smallest_idx]);
        } else {
          double ipc_sum = 0;
          uint64_t num_terms = 0;
          for(auto& r : reward_vec) {
            ipc_sum += r;
            if(r > 0) {
              num_terms++;
            }
          }
          double avg_ipc = ipc_sum / (double)num_terms;
          
          norm_factor = avg_ipc;
        }

        IPC_norm *= norm_factor;
        for(auto& reward : reward_vec) {
          reward /= norm_factor;
        }
      }
    }

    CHECKPOINT();

    Config old_config = config;
    config = get_winner_config();
    naive_sampling::global_l1d_config[CPU] = config;

    CHECKPOINT();

    if (old_config != config) {
      EXPLORE();
    } else {
      NO_EXPLORE();
    }

    CHECKPOINT();

    vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(CPU_CYCLE(CPU), (uint16_t)config));
    rewards_over_time.push_back(reward_vec);
    ipc_over_time.push_back(local_ipc);
    stale_phase_count = naive_sampling::phase_count;

    CHECKPOINT();
  }

  core_insts_retired = naive_sampling::core_insts_retired[CPU];
  core_cycle_counts  = naive_sampling::core_cycle_counts[CPU];

  stride_pref->prefetcher_cycle_operate();
  streamer->prefetcher_cycle_operate();
}

void naive_sampling_l1d::update_prefetcher()
{
  // Set the degrees of our prefetchers
  streamer->set_pref_degree(get_streamer_degree(config));
  stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

  stats.config.histogram[config][mode]++;
}

naive_sampling_l1d::Config naive_sampling_l1d::get_winner_config()
{
  Config best_cfg = (Config)0;

  if (naive_sampling::global_phase) {
    return (Config)naive_sampling::global_l1d_config[CPU];
  } else {
    if(local_rr_arm < active_num_configs) {
      best_cfg = (Config) RANDOM_PERMS[CPU][local_rr_arm];
      local_rr_arm++;

    } else {
      
      double max_util = -0.0001;
      for(uint32_t i = 0; i < (uint32_t)active_num_configs; ++i) {
        double cur_util;
        if(num_d_sel_vec[i] < 0.00001) {
          cur_util = 1000000000000;
        } else {
          cur_util = reward_vec[i] + champsim::def::exploration_bonus * std::sqrt(std::log(d_time_steps) / num_d_sel_vec[i]);
        }

        if(cur_util > max_util && (!naive_sampling::global_phase || get_demand((Config)i) <= naive_sampling::global_l1d_config[CPU])) 
        {
          max_util = cur_util;
          best_cfg = (Config)i;
        }
      }
    }

    // We may want to scan again, to ensure that the supervisor gets properly-normalized results
    if(rr_count > 0 && local_rr_arm == active_num_configs) {
      rr_count--;

      if(rr_count > 0) {
        local_rr_arm = 0;
      }
    }
  }

  return best_cfg;
}

void naive_sampling_l1d::invoke_prefetcher_next_line(champsim::address address)
{
  stats.pred.total++;
  champsim::block_number pf_addr{address};
  prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t naive_sampling_l1d::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr,
                                               uint32_t metadata_in)
{
  return CPU;
}

void naive_sampling_l1d::print_config()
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
            << std::endl;
}

void naive_sampling_l1d::prefetcher_final_stats()
{
  std::cout << "CPU = " << CPU << std::endl;

  print_config();

  std::cout << "power7.called " << stats.called << std::endl
            << "power7.mode.explore " << stats.mode.explore << std::endl
            << "power7.mode.exploit " << stats.mode.exploit << std::endl
            << "power7.mode.explore_to_exploit " << stats.mode.explore_to_exploit << std::endl
            << "power7.mode.exploit_to_explore " << stats.mode.exploit_to_explore << std::endl
            << std::endl;

  for (uint32_t cfg = 0; cfg < (uint32_t)active_num_configs; ++cfg) {
    for (uint32_t md = (uint32_t)Mode::Explore; md < (uint32_t)Mode::NumModes; ++md) {
      std::cout << "power7.config." << get_config_string((Config)cfg) << "." << get_mode_string((Mode)md) << " " << stats.config.histogram[cfg][md]
                << std::endl;
    }
  }
  std::cout << std::endl;

  std::cout << "power7.pred.total " << stats.pred.total << std::endl
            << "power7.pred.streamer " << stats.pred.streamer << std::endl
            << "power7.pred.stride " << stats.pred.stride << std::endl
            << std::endl;

  std::cout << std::endl;
  std::cout << "Vector of configurations in time:" << std::endl;
  for (uint64_t i = 0; i < vec_cfg_stats.size(); i++) {
    std::cout << vec_cfg_stats[i].first << "," << vec_cfg_stats[i].second;

    std::cout << "; [ ";
    for (uint64_t j = 0; j < active_num_configs; j++) {
      std::cout << j << ":" << rewards_over_time[i][j] << " ";
    }
    std::cout << "]";

    std::cout << " " << ipc_over_time[i];

    std::cout << std::endl;
  }

  streamer->prefetcher_final_stats();
  stride_pref->prefetcher_final_stats();
}
