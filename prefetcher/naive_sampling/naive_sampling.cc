#include "naive_sampling.h"

#include <iostream>
#include <vector>
#include <numeric>

#include "cache.h"

#define CPU (intern_->cpu)
#define CPU_CYCLE(cpu) (champsim::get_cpu_cycles(cpu))
#define CPU_INSTR(cpu) (champsim::get_cpu_instrs(cpu))

// #define CHECKPOINT() std::cout << "Checkpoint " << __FILE__ << ":" << __LINE__ << std::endl
#define CHECKPOINT()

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

std::vector<bool> naive_sampling::phase_done;
bool naive_sampling::phase_override = false;
bool naive_sampling::global_phase;
uint64_t naive_sampling::last_phase_cycle;
uint64_t naive_sampling::phase_count;
std::vector<uint64_t> naive_sampling::global_config;
std::vector<uint64_t> naive_sampling::cycle_counts;
std::vector<uint64_t> naive_sampling::retired_counts;
std::vector<uint64_t> naive_sampling::core_insts_retired;
std::vector<uint64_t> naive_sampling::core_cycle_counts;
bool naive_sampling::statics_initialized = false;
bool naive_sampling::low_exploration = false;
uint64_t naive_sampling::next_gstep = champsim::def::lsteps_per_gstep;
std::vector<uint64_t> naive_sampling::prior_best = {};

bool naive_sampling::stale_global_phase;
std::vector<uint64_t> naive_sampling::stale_global_config;

std::vector<naive_sampling::global_context> naive_sampling::contexts;
uint64_t naive_sampling::context = 0;
uint64_t naive_sampling::stale_context = 0;

std::vector<double*> naive_sampling::IPC_norms;

std::string naive_sampling::get_config_string(Config cfg)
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

std::string naive_sampling::get_mode_string(Mode md)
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

uint32_t naive_sampling::get_streamer_degree(Config cfg)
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

uint32_t naive_sampling::get_stride_degree(Config cfg)
{
  switch (cfg) {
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

uint32_t naive_sampling::get_demand(Config cfg)
{
  uint32_t total_degree = get_stride_degree(cfg) + get_streamer_degree(cfg);

  if ((config == Config::Next_Line) || (config == Config::N_Deeper)) {
    total_degree += 1;
  }

  return total_degree;
}

/**
 * Currently implemented as a linear division based on LLC MSHR occupancy.
 */
void naive_sampling::update_context()
{
  double memory_utilization = 0;
  try {
    memory_utilization = average_mshr_occupancy("LLC");
  } catch(out_of_range& e) {
    std::cerr << "'LLC' MSHR occupancy not found while updating context! (cycle " << CPU_CYCLE(CPU) << ")" << std::endl;
  }
  uint16_t idx = (uint16_t)(memory_utilization * champsim::def::umama_num_contexts);
  stale_context = context;
  context = idx;
}

void naive_sampling::prefetcher_initialize()
{
  // Select allowable configs
  if (champsim::def::use_all_configs) {
    // assert(false && "Cannot use the 'use_all_configs' option with the naive_sampling: ordering will be violated!");
    active_num_configs = Config::NumConfigs;
  } else {
    active_num_configs = NUM_PRUNED_CONFIGS;
  }

  for (uint16_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
    reward_vec.push_back(0.0);
    num_d_sel_vec.push_back(0.0);
  }

  gamma = champsim::def::ns_global_gamma;
  access_counter = 0;
  config = (Config)0;

  if(!statics_initialized) {
    IPC_norms.resize(NUM_CPUS);

    for (size_t i = 0; i < NUM_CPUS; i++) {
      cycle_counts.push_back(0);
      retired_counts.push_back(0);
      core_cycle_counts.push_back(0);
      core_insts_retired.push_back(0);

      phase_done.push_back(false);
      global_config.push_back((Config)0);
      stale_global_config.push_back((Config)0);
    }

    for (size_t i = 0; i < champsim::def::umama_num_contexts; i++) {
      global_context c;
      c.arbit_rewards[0] = 0;
      c.arbit_rewards[1] = 0;
      c.arbit_n_sel[0] = 0;
      c.arbit_n_sel[1] = 0;
      c.arbit_IPC_norm = 1;

      contexts.push_back(c);
    }

    update_context();

    statics_initialized = true;
  }

  IPC_norms[CPU] = &IPC_norm;

  local_rr_arm = 0;
  phase_count = 0;
  stale_phase_count = 0;
  last_phase_cycle = 0;
  global_phase = false;
  stale_global_phase = false;

  /* create component prefetchers */
  streamer = new Streamer(intern_);
  assert(streamer);
  stride_pref = new ip_stride(intern_);
  assert(stride_pref);
}

uint32_t naive_sampling::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                                  uint32_t metadata_in)
{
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

  if ((config == Config::Next_Line) || (config == Config::N_Deeper)) {
    // Always fetching next line in this config.
    invoke_prefetcher_next_line(addr);
  }

  return 0;
}

void naive_sampling::prefetcher_cycle_operate()
{
  // Update rewards, etc. if required.

  if(intern_->warmup) {
    // Do nothing else in warmup phase
    return;
  }

  // If more than half of our CPUs are done with their memory
  // accesses for this phase, then we want to move on.
  auto num_done = std::count(phase_done.begin(), phase_done.end(), true);

  bool phase_complete;
  if(NUM_CPUS == 1 || champsim::def::naive_transition_requires_one) {
    phase_complete = (num_done >= 1);
  } else {
    phase_complete = num_done > (int)(NUM_CPUS / 2);
  }

  if(phase_override) {
    phase_complete = true;
  }

  // These actions are really taken by the LLC, but we use CPU
  // 0 here as a stand-in.
  if(CPU == 0) {

    if (CPU_CYCLE(CPU) - last_phase_cycle < champsim::def::phase_latency) {
      for(size_t i = 0; i < NUM_CPUS; i++) {
        cycle_counts[i] = CPU_CYCLE(i);
        retired_counts[i] = CPU_INSTR(i);
      }

      update_context();
    }

    // Update the cycle/instruction counts
    if (!phase_complete) {
      CHECKPOINT();

      last_phase_cycle = CPU_CYCLE(CPU);

      CHECKPOINT();

    } else if (CPU_CYCLE(CPU) - last_phase_cycle >= champsim::def::phase_latency + champsim::def::update_latency) {
      // Global updates

      CHECKPOINT();

      std::fill(phase_done.begin(), phase_done.end(), false);
      phase_override = false;

      // Compute the average IPC
      double ipc = 0;
      if(champsim::def::ns_use_harm) {
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]) + 0.01;
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[CPU];
          }
          ipc += 1 / core_ipc;
        }
        ipc = (double)NUM_CPUS / ipc;
      } else if(champsim::def::ns_use_gmean) {
        ipc = 1;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]) + 0.01;
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[CPU];
          }
          ipc *= core_ipc;
        }
        ipc = std::pow(ipc, 1.0 / (double)NUM_CPUS);
      } else {
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[CPU];
          }
          ipc += core_ipc;
        }
        ipc /= (double)NUM_CPUS;
      }

      CHECKPOINT();

      // Determine whether the current configuration exists in the global tracker
      bool found_entry = false;
      auto& global_reward_update_set = champsim::def::ns_stale_data 
                                      ? contexts[stale_context].global_rewards 
                                      : contexts[context].global_rewards;
      
      // Decay all entries
      for (auto& c : contexts) {
        for (auto& i : c.global_rewards) {
          i.n = i.n * gamma;
        }
      }
      
      for (auto& i : global_reward_update_set) {
        if (i.conf == global_config) {
          found_entry = true;

          // Update the entry
          if(champsim::def::ns_acc_harm) {
            i.ipc = (i.n + 1) / (i.n / (i.ipc + 0.00001) + 1 / (ipc + 0.00001));
          } else {
            i.ipc = (i.ipc * i.n + ipc) / (i.n + 1);
          }
          i.n += 1.0;
        }
      }

      CHECKPOINT();

      // Insert a new entry if it does not exist
      if (!found_entry) {
        if (global_reward_update_set.size() < champsim::def::ns_global_buf_size) {
          global_reward_update_set.push_back(config_record{1, ipc, global_config});
        } else {
          size_t min_idx = 0;
          double min_ipc = global_reward_update_set[0].ipc;

          for (size_t i = 1; i < global_reward_update_set.size(); i++) {
            if (global_reward_update_set[i].ipc < min_ipc) {
              min_idx = i;
              min_ipc = global_reward_update_set[i].ipc;
            }
          }

          // Replace the least useful entry with the new one
          if(min_ipc < ipc) {
            global_reward_update_set[min_idx] = config_record{1, ipc, global_config};
          }
        }
      }

      CHECKPOINT();

      phase_count++;

      auto& global_reward_set = contexts[context].global_rewards;

      auto best_entry = std::max_element(global_reward_set.begin(), global_reward_set.end(), [](auto a, auto b) {
        return a.ipc < b.ipc;
      });

      vector<uint64_t> best_config;
      if(best_entry != global_reward_set.end()) {
        best_config = best_entry->conf;
      } else {
        best_config.resize(NUM_CPUS);
        std::fill(best_config.begin(), best_config.end(), 0);
      }

      low_exploration = (best_config == prior_best);
      prior_best = best_config;

      if(champsim::def::ns_stale_data) {
        global_phase = stale_global_phase;
      }

      if(phase_count >= next_gstep) {
        if(champsim::def::ns_epsilon_arbit) {
          // Use an epsilon-greedy method to determine local/global for the next timestep
          
          // Determine whether we are going to perform local exploration or exploit a global configuration
          double exploration_thresh = champsim::def::e_0;
          if(low_exploration && champsim::def::e_0_low >= 0) {
            exploration_thresh = champsim::def::e_0_low;
          }
          
          bool explore = ((double)std::rand() / (double)RAND_MAX) < exploration_thresh;
          if(explore) {
            // Exploration means each core chooses its own config
            stale_global_phase = false;
          } else {
            // Exploitation means we take the maximum of our known configs
            stale_global_phase = true;
          }

        } else {
          // Use DUCB to determine local/global for the next timestep

          // Update the global value tracker with the reward from this step
          for(auto& c : contexts) {
            for(auto& n : c.arbit_n_sel) {
              n *= champsim::def::ns_arbit_gamma;
            }
          }

          auto& arbit_rewards_update_set = champsim::def::ns_stale_data 
                                          ? contexts[stale_context].arbit_rewards 
                                          : contexts[context].arbit_rewards;
          auto& arbit_n_update_set = champsim::def::ns_stale_data 
                                          ? contexts[stale_context].arbit_n_sel 
                                          : contexts[context].arbit_n_sel;
          auto& arbit_norm = champsim::def::ns_stale_data 
                                          ? contexts[stale_context].arbit_IPC_norm 
                                          : contexts[context].arbit_IPC_norm;

          if(global_phase && !champsim::def::ns_arbit_avg_both_arms) {
            arbit_rewards_update_set[global_phase] = best_entry->ipc; // The value of the global arm is always the value of the best configuration in it
          } else {
            // The value of the local exploration is some averaged value over time
            arbit_rewards_update_set[global_phase] = (
                                                      arbit_rewards_update_set[global_phase] * arbit_n_update_set[global_phase] 
                                                      + ipc / arbit_norm
                                                     ) / (arbit_n_update_set[global_phase] + 1);
          }
          arbit_n_update_set[global_phase] += 1;

          auto& arbit_reward_set = contexts[context].arbit_rewards;
          auto& arbit_n_set = contexts[context].arbit_n_sel;

          // Normalize the rewards
          if(arbit_reward_set[0] > 0.00001 && arbit_reward_set[1] > 0.00001) {
            double avg_arbit_rew = (arbit_reward_set[0] + arbit_reward_set[1]) / 2;
            arbit_norm *= avg_arbit_rew;
            for(auto& v : arbit_reward_set) {
              v /= avg_arbit_rew;
            }
          }

          // Determine whether we use the top global performer or explore during the next time step
          double max_util = -0.0001;
          double t = arbit_n_set[0] + arbit_n_set[1];
          for(uint32_t i = 0; i < 2; ++i) {
            double cur_util;
            if(arbit_n_set[i] < 0.00001) {
              cur_util = 1000000000000;
            } else {
              cur_util = arbit_reward_set[i] + champsim::def::arbit_exploration_bonus * std::sqrt(std::log(t) / arbit_n_set[i]);
            }

            if(cur_util > max_util) 
            {
              max_util = cur_util;
              stale_global_phase = i;
            }
          }
        }

        next_gstep = phase_count + champsim::def::lsteps_per_gstep;
      }

      if(!champsim::def::ns_stale_data) {
        global_phase = stale_global_phase;
      }

      global_config = best_config;

      // Account for staleness
      if(champsim::def::ns_stale_data) {
        std::swap(global_config, stale_global_config);
      }

      CHECKPOINT();
    }
  }

  // Update local IPC tracker when phase changes
  if(phase_count > stale_phase_count) {
    double local_ipc = (double)(retired_counts[CPU] - core_insts_retired[CPU]) / (double)(cycle_counts[CPU] - core_cycle_counts[CPU]);
    assert(!std::isnan(local_ipc));

    // Update the rewards / counts
    for(auto& n : num_d_sel_vec) {
      n *= champsim::def::d_ucb_gamma;
    }

    reward_vec[config] = (reward_vec[config] * num_d_sel_vec[config] + local_ipc / IPC_norm) / (num_d_sel_vec[config] + 1);
    num_d_sel_vec[config] += 1.0;

    d_time_steps = 0;
    for(auto& n : num_d_sel_vec) {
      d_time_steps += n;
    }

    local_timesteps++;

    // Normalize every once and a while if running UCB algorithm
    if(!champsim::def::ns_epsilon_greedy && (local_timesteps == active_num_configs || !champsim::def::norm_once)) {
      if(local_timesteps % active_num_configs == 0) {
        double ipc_sum = 0;
        for(auto& r : reward_vec) {
          ipc_sum += r;
        }
        double avg_ipc = ipc_sum / (double)active_num_configs;

        IPC_norm *= avg_ipc;
        for(auto& reward : reward_vec) {
          reward /= avg_ipc;
        }
      }
    }

    CHECKPOINT();

    Config old_config = config;
    config = get_winner_config();

    if(champsim::def::ns_tracks_resources) {
      global_config[CPU] = get_demand(config);
    } else {
      global_config[CPU] = config;
    }

    CHECKPOINT();

    if (old_config != config) {
      EXPLORE();
    } else {
      NO_EXPLORE();
    }

    access_counter = 0;

    core_cycle_counts[CPU] = cycle_counts[CPU];
    core_insts_retired[CPU] = retired_counts[CPU];

    CHECKPOINT();

    vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(CPU_CYCLE(CPU), (uint16_t)config));
    rewards_over_time.push_back(reward_vec);
    std::vector<std::vector<config_record>> global_state_log;
    for(uint64_t c = 0; c < champsim::def::umama_num_contexts; c++) {
      global_state_log.push_back(contexts[c].global_rewards);
    }
    global_rewards_time.push_back(global_state_log);
    ipc_over_time.push_back(local_ipc);
    global_opt_over_time.push_back(global_phase);

    stale_phase_count = phase_count;

    CHECKPOINT();
  }

  stride_pref->prefetcher_cycle_operate();
  streamer->prefetcher_cycle_operate();
}

void naive_sampling::update_prefetcher()
{
  access_counter++;

  if (access_counter == champsim::def::power7_explore_epoch) {
    phase_done[CPU] = true;
  }

  if (access_counter == 5 * champsim::def::power7_explore_epoch) {
    phase_override = true;
  }

  // Set the degrees of our prefetchers
  streamer->set_pref_degree(get_streamer_degree(config));
  stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

  stats.config.histogram[config][mode]++;
}

naive_sampling::Config naive_sampling::get_winner_config()
{
  Config best_cfg = (Config)0;

  if (global_phase && !champsim::def::ns_tracks_resources) {
    return (Config)global_config[CPU];
  } else {
    if(champsim::def::ns_epsilon_greedy) {
      // Use epsilon-greedy sampling for our local exploration
      bool explore = ((double)std::rand() / (double)RAND_MAX) < champsim::def::e_l;
      if (explore) {
        // Choose a random arm
        return (Config)(std::rand() / ((RAND_MAX + 1u) / active_num_configs));
      } else {
        // Pick the best arm
        return (Config)(std::distance(reward_vec.begin(), std::max_element(reward_vec.begin(), reward_vec.end())));
      }
    } else {
      // Use DUCB for our local exploration

      if(local_rr_arm < active_num_configs) {
        best_cfg = (Config) local_rr_arm;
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

          if(cur_util > max_util && (!global_phase || get_demand((Config)i) <= global_config[CPU])) 
          {
            max_util = cur_util;
            best_cfg = (Config)i;
          }
        }
      }
    }
  }

  return best_cfg;
}

void naive_sampling::invoke_prefetcher_next_line(champsim::address address)
{
  stats.pred.total++;
  champsim::block_number pf_addr{address};
  prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t naive_sampling::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr,
                                               uint32_t metadata_in)
{
  return CPU;
}

void naive_sampling::print_config()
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

void naive_sampling::prefetcher_final_stats()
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
    std::cout << " " << global_opt_over_time[i];

    std::cout << "{ ";
    for(uint64_t c = 0; c < global_rewards_time[i].size(); c++) {
      std::cout << "[ ";
      for(uint64_t j = 0; j < global_rewards_time[i][c].size(); j++) {
        std::cout << "(";
        for(uint64_t k = 0; k < global_rewards_time[i][c][j].conf.size(); k++) {
          std::cout << global_rewards_time[i][c][j].conf[k] << ",";
        }
        std::cout << "):";
        std::cout << global_rewards_time[i][c][j].ipc << " ";
      }
      std::cout << "]";
    }
    std::cout << " }";

    std::cout << std::endl;
  }

  streamer->prefetcher_final_stats();
  stride_pref->prefetcher_final_stats();
}
