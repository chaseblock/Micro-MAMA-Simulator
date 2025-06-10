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
constexpr int RANDOM_PERMS[32][17] = {
  {2, 11, 10, 9, 7, 8, 6, 0, 14, 13, 16, 15, 12, 3, 1, 4, 5},
  {8, 13, 1, 15, 12, 10, 6, 14, 0, 7, 9, 2, 4, 11, 16, 5, 3},
  {14, 7, 4, 9, 5, 12, 8, 0, 3, 6, 13, 16, 15, 1, 11, 10, 2},
  {16, 13, 0, 4, 6, 3, 15, 9, 7, 14, 8, 11, 12, 2, 10, 1, 5},
  {7, 0, 5, 3, 1, 14, 16, 12, 8, 13, 6, 10, 2, 15, 4, 9, 11},
  {12, 13, 5, 2, 4, 9, 6, 10, 1, 14, 11, 16, 3, 7, 15, 0, 8},
  {2, 11, 15, 16, 4, 1, 10, 14, 8, 13, 12, 6, 0, 5, 3, 7, 9},
  {7, 5, 9, 15, 14, 2, 16, 10, 8, 12, 3, 1, 0, 13, 11, 4, 6},
  {3, 0, 7, 14, 5, 12, 9, 10, 16, 11, 1, 6, 15, 8, 4, 13, 2},
  {0, 7, 16, 5, 12, 15, 6, 10, 14, 4, 2, 8, 1, 9, 13, 3, 11},
  {5, 0, 1, 9, 16, 6, 13, 12, 14, 4, 15, 11, 2, 7, 3, 10, 8},
  {13, 6, 1, 0, 8, 5, 11, 14, 2, 12, 7, 3, 15, 10, 4, 16, 9},
  {13, 4, 12, 7, 8, 1, 6, 2, 16, 9, 15, 0, 5, 11, 14, 3, 10},
  {14, 15, 8, 4, 13, 2, 3, 7, 5, 1, 11, 12, 6, 0, 10, 9, 16},
  {16, 14, 10, 12, 15, 3, 5, 9, 0, 4, 11, 7, 2, 1, 6, 8, 13},
  {5, 6, 10, 13, 7, 16, 14, 12, 11, 2, 15, 0, 1, 8, 4, 9, 3},
  {14, 11, 0, 1, 12, 7, 9, 4, 13, 16, 6, 15, 8, 10, 3, 2, 5},
  {3, 7, 11, 5, 12, 14, 8, 4, 2, 16, 1, 9, 13, 10, 0, 6, 15},
  {6, 9, 1, 14, 5, 16, 10, 3, 11, 12, 8, 13, 2, 0, 15, 7, 4},
  {15, 8, 16, 14, 12, 0, 4, 5, 10, 1, 9, 11, 3, 2, 13, 6, 7},
  {13, 12, 15, 16, 6, 1, 8, 10, 14, 0, 5, 2, 9, 7, 3, 11, 4},
  {11, 1, 6, 8, 9, 12, 13, 16, 0, 7, 2, 3, 15, 10, 4, 5, 14},
  {12, 1, 3, 9, 5, 16, 15, 10, 6, 4, 11, 2, 8, 7, 13, 14, 0},
  {9, 14, 0, 10, 6, 15, 16, 5, 2, 13, 8, 3, 11, 4, 12, 7, 1},
  {4, 5, 11, 0, 14, 1, 3, 13, 6, 9, 15, 2, 16, 10, 12, 7, 8},
  {15, 0, 9, 2, 4, 6, 8, 3, 11, 5, 12, 16, 13, 7, 10, 1, 14},
  {11, 9, 4, 0, 5, 10, 1, 6, 16, 15, 8, 3, 14, 7, 13, 2, 12},
  {1, 2, 9, 8, 4, 6, 5, 7, 13, 0, 15, 12, 10, 14, 16, 3, 11},
  {8, 0, 3, 12, 14, 4, 2, 7, 9, 6, 16, 13, 11, 10, 5, 15, 1},
  {12, 9, 0, 11, 1, 14, 15, 13, 7, 3, 6, 10, 4, 2, 16, 8, 5},
  {13, 4, 9, 3, 5, 15, 10, 0, 14, 2, 7, 1, 8, 6, 16, 12, 11},
  {14, 2, 11, 3, 10, 16, 9, 6, 13, 0, 15, 4, 5, 12, 8, 1, 7}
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

std::vector<bool> naive_sampling::phase_done;
std::vector<bool> naive_sampling::use_global_reward;
bool naive_sampling::phase_override = false;
bool naive_sampling::global_phase;
uint64_t naive_sampling::last_phase_cycle;
uint64_t naive_sampling::phase_count;
std::vector<uint64_t> naive_sampling::global_config;
std::vector<uint64_t> naive_sampling::global_l1d_config;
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
std::vector<uint64_t> naive_sampling::stale_global_l1d_config;

std::vector<naive_sampling::global_context> naive_sampling::contexts;
uint64_t naive_sampling::context = 0;
uint64_t naive_sampling::stale_context = 0;

std::vector<double*> naive_sampling::IPC_norms(NUM_CPUS, nullptr);
std::vector<uint64_t> naive_sampling::non_reuse_counters;
std::vector<uint64_t> naive_sampling::access_counter;

double naive_sampling::global_reward;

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

bool naive_sampling::should_enable_global_reward()
{
  if constexpr (champsim::def::ns_bandwidth_conditional_grw) {
    double memory_utilization = 0;
    try {
      memory_utilization = average_mshr_occupancy("LLC");
    } catch(out_of_range& e) {
      std::cerr << "'LLC' MSHR occupancy not found while checking global reward! (cycle " << CPU_CYCLE(CPU) << ")" << std::endl;
    }
    if (memory_utilization > champsim::def::ns_bandwidth_conditional_grw_threshold) {
      return true;
    } else {
      return false;
    }
  } else {
    return true;
  }
}

bool naive_sampling::should_enable_global_coordination()
{
  if constexpr (champsim::def::ns_no_global_phase) {
    return false;
  }

  if constexpr (champsim::def::ns_bw_conditional_coordination) {
    double memory_utilization = 0;
    try {
      memory_utilization = average_mshr_occupancy("LLC");
    } catch(out_of_range& e) {
      std::cerr << "'LLC' MSHR occupancy not found while checking global coordination! (cycle " << CPU_CYCLE(CPU) << ")" << std::endl;
    }
    if (memory_utilization > champsim::def::ns_bw_conditional_coordination_threshold) {
      return true;
    } else {
      return false;
    }
  } else {
    return true;
  }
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

double get_perfect_trace_norm(std::string trace_name)
{
  extern std::string onecore_results_path;

  // Remove the suffix
  auto suffix_start = trace_name.find(".champsimtrace.xz");
  if(suffix_start != std::string::npos)
    trace_name.erase(trace_name.begin() + suffix_start, trace_name.end());

  // Remove extra parts of the path
  auto name_start = trace_name.rfind("/");
  if(name_start != std::string::npos)
    trace_name.erase(trace_name.begin(), trace_name.begin() + name_start + 1);
  
  // Open the file containing the no-prefetcher single-core result
  std::string pattern = "no:" + trace_name + ".out";
  
  bool found_base_file = false;
  std::string base_file_path;
  for (const auto & entry : std::filesystem::directory_iterator(onecore_results_path)) {
    std::string entry_path = entry.path();
    if(entry_path.find(pattern) != std::string::npos)
    {
      base_file_path = entry_path;
      found_base_file = true;
    }
  }

  if(!found_base_file) {
    std::cout << "Could not find a file matching pattern " << std::endl
              << "  " << pattern << std::endl
              << " in path "
              << "  " << onecore_results_path << std::endl;
    
    assert(false);
  }

  ifstream text;
  text.open(base_file_path);
  std::string line;
  while(std::getline(text, line)) {
    if(line.find("Simulation complete") != std::string::npos) {
      line.erase(line.begin() + line.find(" (Simulation time"), line.end());
      line.erase(line.begin(), line.begin() + line.find("IPC: ") + 5);
      break;
    }
  }

  double result = std::stod(line);

  std::cout << "Base IPC for trace " << trace_name << ": " << result << std::endl;

  text.close();

  return result;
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
  config = (Config)0;

  if(!statics_initialized) {
    // IPC_norms.resize(NUM_CPUS);

    for (size_t i = 0; i < NUM_CPUS; i++) {
      cycle_counts.push_back(0);
      retired_counts.push_back(0);
      core_cycle_counts.push_back(0);
      core_insts_retired.push_back(0);

      phase_done.push_back(false);
      global_config.push_back((Config)0);
      stale_global_config.push_back((Config)0);
      if constexpr (champsim::def::ns_multilevel_control) {
        global_l1d_config.push_back((Config)0);
        stale_global_l1d_config.push_back((Config)0);
      }
      non_reuse_counters.push_back(0);
      access_counter.push_back(0);
      use_global_reward.push_back(false);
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

    global_reward = 0;

    statics_initialized = true;
  }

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
  if(IPC_norms[CPU] == nullptr) {
    if constexpr (champsim::def::perfect_heuristic) {
      extern std::vector<std::string> trace_names;
      
      IPC_norms[CPU] = new double(get_perfect_trace_norm(trace_names[CPU]));
    } else {
      IPC_norms[CPU] = &IPC_norm;
    }
  }

  if (intern_->warmup) {
    return 0; // Don't do anything during the warmup phase
  }

  if (!cache_hit || useful_prefetch)
  {
    // This is the first time (recently) that this line is being accessed,
    // so log this as something that would have been a cache miss without
    // a prefetcher.
    non_reuse_counters[CPU]++;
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
      if constexpr (champsim::def::ns_use_harm) {
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]) + 0.01;
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }
          ipc += 1 / core_ipc;
        }
        ipc = (double)NUM_CPUS / ipc;
      } else if constexpr (champsim::def::ns_use_gmean) {
        ipc = 1;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]) + 0.01;
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }
          ipc *= core_ipc;
        }
        ipc = std::pow(ipc, 1.0 / (double)NUM_CPUS);
      } else if constexpr (champsim::def::ns_access_scaling) {
        double total_accesses = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double count = (double) non_reuse_counters[i];
          
          if constexpr (champsim::def::ns_access_rate_scaling) {
            count /= (double)(NONZERO_NUM_INSTRUCTIONS(i));
          }

          total_accesses += count;
        }

        // Calculate core ipcs
        vector<double> core_ipcs;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }
          core_ipcs.push_back(core_ipc);
        }

        auto sum_of_unweighted_ipcs = std::reduce(core_ipcs.begin(), core_ipcs.end());
	
        // Same as arithmetic mean, but with extra weighting factor
        double total_weight = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {

          double weight = 1;
          if(champsim::def::perfect_heuristic) {
            // The IPC norm is the proper weight, which has already been applied.
            weight = 1 - (core_ipcs[i]) / sum_of_unweighted_ipcs;
            ipc += core_ipcs[i];
            total_weight += 1;

          } else {
            if (total_accesses > 0) {
              if constexpr (champsim::def::ns_access_rate_scaling) {
                // Compare the misses/instr to the other cores
                double rate = ((double) non_reuse_counters[i] / (double)(NONZERO_NUM_INSTRUCTIONS(i)));
                weight = 1.0 - rate / total_accesses + 0.01;
              } else {
                // Compare the misses/time to the other cores
                weight = 1.0 - ((double) non_reuse_counters[i] / total_accesses) + 0.01;
              }
            }

            if constexpr (champsim::def::ns_access_scaling_type == 2)
            {
              // In this variant, we add the miss ratio to the weight, prioritizing cores with a higher
              // miss ratio.
              weight = 1.5 * weight + ((double) non_reuse_counters[i] / (double) access_counter[i]);
            }

            total_weight += weight;
            auto core_ipc = core_ipcs[i] * weight;
            ipc += core_ipc;
          }

          // If the weight is below a certain point, enable global reward for a given core
          if(should_enable_global_reward() && weight < champsim::def::conditional_global_threshold) {
            use_global_reward[i] = true;
          } else {
            use_global_reward[i] = false;
          }
        }

        ipc /= total_weight;
      } else if constexpr (champsim::def::ns_access_scaling_harm) {
        double total_accesses = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double count = (double) non_reuse_counters[i];
          
          if constexpr (champsim::def::ns_access_rate_scaling) {
            count /= (double)(NONZERO_NUM_INSTRUCTIONS(i));
          }

          total_accesses += count;
        }
	
        std::vector<double> ipcs;
        std::vector<double> inverse_baselines;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }

          // Compare the misses/instr to the other cores
          double rate = ((double) non_reuse_counters[i] / (double)(NONZERO_NUM_INSTRUCTIONS(i)));
          double inverse_baseline_approx = 1.0;
          if (total_accesses > 0) {
            inverse_baseline_approx = 1.0 - rate / total_accesses;
          }

          ipcs.push_back(core_ipc);
          inverse_baselines.push_back(inverse_baseline_approx);

          ipc += 1.0 / (core_ipc * inverse_baseline_approx + 0.0001);
        }

        ipc = NUM_CPUS / ipc;

        // Compute the weight as the derivative of the harmonic mean with respect to each core's
        // performance.
        double common_term = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          common_term += 1.0 / (ipcs[i] * inverse_baselines[i] + 0.0001);
        }
        common_term = ((double) NUM_CPUS) / common_term;

        for (size_t i = 0; i < NUM_CPUS; i++) {
          double weight;
          if constexpr (champsim::def::hmean_deriv_fix) {
            weight = std::pow(common_term / (ipcs[i] * inverse_baselines[i] + 0.0001), 2) * inverse_baselines[i];
          } else {
            weight = common_term * (1.0 / (ipcs[i] * inverse_baselines[i] + 0.0001));
          }

          // If the weight is below a certain point, enable global reward for a given core
          if(should_enable_global_reward() && weight < champsim::def::conditional_global_threshold) {
            use_global_reward[i] = true;
          } else {
            use_global_reward[i] = false;
          }
        }

      } else if constexpr (champsim::def::ns_mix_amean_hmean) {
        // This is a hybrid of the arithmetic and harmonic means.

        double total_accesses = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double count = (double) non_reuse_counters[i];
          
          if constexpr (champsim::def::ns_access_rate_scaling) {
            count /= (double)(NONZERO_NUM_INSTRUCTIONS(i));
          }

          total_accesses += count;
        }

        std::vector<double> ipcs;
        std::vector<double> inverse_baselines;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }

          // Compare the misses/instr to the other cores
          double rate = ((double) non_reuse_counters[i] / (double)(NONZERO_NUM_INSTRUCTIONS(i)));
          double inverse_baseline_approx = 1.0;
          if (total_accesses > 0) {
            inverse_baseline_approx = 1.0 - rate / total_accesses;
          }

          ipcs.push_back(core_ipc);
          inverse_baselines.push_back(inverse_baseline_approx);

          ipc += 1.0 / (core_ipc * inverse_baseline_approx);
        }

        ipc = (champsim::def::ns_mix_ratio * NUM_CPUS / ipc)
            + ((1 - champsim::def::ns_mix_ratio) * std::inner_product(
                                                          ipcs.begin(),
                                                          ipcs.end(),
                                                          inverse_baselines.begin(), 
                                                          0.0) / NUM_CPUS
              );

        // Compute the weight as the derivative of the harmonic mean with respect to each core's
        // performance.
        double common_term = 0;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          common_term += 1.0 / (ipcs[i] * inverse_baselines[i] + 0.001);
        }
        common_term = ((double) NUM_CPUS) / common_term;

        for (size_t i = 0; i < NUM_CPUS; i++) {
          double weight = common_term * (1.0 / (ipcs[i] * inverse_baselines[i] + 0.001));

          weight = (champsim::def::ns_mix_ratio * weight)
                  + ((1 - champsim::def::ns_mix_ratio) * (inverse_baselines[i]));

          // If the weight is below a certain point, enable global reward for a given core
          if(should_enable_global_reward() && weight < champsim::def::conditional_global_threshold) {
            use_global_reward[i] = true;
          } else {
            use_global_reward[i] = false;
          }
        }

      } else {
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(NONZERO_NUM_INSTRUCTIONS(i)) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          if(champsim::def::ns_send_normalized_ipc) {
            core_ipc /= *IPC_norms[i];
          }
          ipc += core_ipc;
        }
        ipc /= (double)NUM_CPUS;
      }

      if constexpr (champsim::def::d_ucb_use_global_reward || champsim::def::conditional_global_reward)
      {
        auto& arbit_norm = champsim::def::ns_stale_data
                          ? contexts[stale_context].arbit_IPC_norm
                          : contexts[context].arbit_IPC_norm;

        global_reward = ipc / arbit_norm;
      }

      CHECKPOINT();

      if(rr_count <= 1) {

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
            if (!champsim::def::ns_multilevel_control || i.conf_l1d == global_l1d_config) {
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
        }

        CHECKPOINT();

        // Insert a new entry if it does not exist
        if (!found_entry) {
          if (global_reward_update_set.size() < champsim::def::ns_global_buf_size) {
            global_reward_update_set.push_back(config_record{1, ipc, global_config, global_l1d_config});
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
              global_reward_update_set[min_idx] = config_record{1, ipc, global_config, global_l1d_config};
            }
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
      vector<uint64_t> best_config_l1d;
      if(best_entry != global_reward_set.end()) {
        best_config = best_entry->conf;
        best_config_l1d = best_entry->conf_l1d;
      } else {
        best_config.resize(NUM_CPUS);
        std::fill(best_config.begin(), best_config.end(), 0);

        best_config_l1d.resize(NUM_CPUS);
        std::fill(best_config_l1d.begin(), best_config_l1d.end(), 0);
      }

      low_exploration = (best_config == prior_best);
      prior_best = best_config;

      if(champsim::def::ns_stale_data) {
        global_phase = stale_global_phase;
      }

      // Update the DUCB trackers for the global arbiter
      if(!champsim::def::ns_epsilon_arbit && rr_count == 0) {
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
        // Since we accumulate the gstep in parts, we need to increment this in parts
        arbit_n_update_set[global_phase] += (1.0 / (double)champsim::def::lsteps_per_gstep);

        auto& arbit_reward_set = contexts[context].arbit_rewards;

        // Normalize the rewards
        if(arbit_reward_set[0] > 0.00001 && arbit_reward_set[1] > 0.00001) {
          double avg_arbit_rew = (arbit_reward_set[0] + arbit_reward_set[1]) / 2;
          arbit_norm *= avg_arbit_rew;
          for(auto& v : arbit_reward_set) {
            v /= avg_arbit_rew;
          }
        }
      }

      if(phase_count >= next_gstep) {
        // std::cout << "  rr_count=" << rr_count << std::endl;
        if(rr_count == 0) {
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

            auto& arbit_reward_set = contexts[context].arbit_rewards;
            auto& arbit_n_set = contexts[context].arbit_n_sel;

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

            // Discount the entries
            for(auto& c : contexts) {
              for(auto& n : c.arbit_n_sel) {
                n *= champsim::def::ns_arbit_gamma;
              }
            }
          }
        } else {
          stale_global_phase = false;
        }

        next_gstep = phase_count + champsim::def::lsteps_per_gstep;
      }

      if(!should_enable_global_coordination()) {
        stale_global_phase = false;
        global_phase = false;
      }

      if(!champsim::def::ns_stale_data) {
        global_phase = stale_global_phase;
      }

      global_config = best_config;
      global_l1d_config = best_config_l1d;

      // Account for staleness
      if(champsim::def::ns_stale_data) {
        std::swap(global_config, stale_global_config);
        std::swap(global_l1d_config, stale_global_l1d_config);
      }

      CHECKPOINT();
    }
  }

  // Update local IPC tracker when phase changes
  if(phase_count > stale_phase_count) {
    double local_ipc = (double)(retired_counts[CPU] - core_insts_retired[CPU]) / (double)(cycle_counts[CPU] - core_cycle_counts[CPU]);
    if constexpr (champsim::def::d_ucb_use_global_reward) {
      local_ipc = global_reward;
    } else if constexpr (champsim::def::conditional_global_reward) {
      if(use_global_reward[CPU]) {
        local_ipc = global_reward;
      }
    }
    assert(!std::isnan(local_ipc));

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

    // Normalize every once and a while if running UCB algorithm
    if(!champsim::def::ns_epsilon_greedy && (local_timesteps == active_num_configs || !champsim::def::norm_once)) {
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

    access_counter[CPU] = 0;
    non_reuse_counters[CPU] = 0;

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
    global_reward_over_time.push_back(use_global_reward[CPU]);

    stale_phase_count = phase_count;

    CHECKPOINT();
  }

  stride_pref->prefetcher_cycle_operate();
  streamer->prefetcher_cycle_operate();
}

void naive_sampling::update_prefetcher()
{
  access_counter[CPU]++;

  if (champsim::def::explore_epoch_instructions <= retired_counts[CPU] - core_insts_retired[CPU])
  {
    if (access_counter[CPU] == champsim::def::power7_explore_epoch) {
      phase_done[CPU] = true;
    }

    if (champsim::def::allow_phase_override) {
      if (access_counter[CPU] == 5 * champsim::def::power7_explore_epoch) {
        phase_override = true;
      }
    }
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

          if(cur_util > max_util && (!global_phase || get_demand((Config)i) <= global_config[CPU])) 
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
        } else {
          next_gstep = phase_count + champsim::def::lsteps_per_gstep;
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

    std::cout << " { ";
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

    std::cout << " " << global_reward_over_time[i];

    std::cout << std::endl;
  }

  streamer->prefetcher_final_stats();
  stride_pref->prefetcher_final_stats();
}
