#include "umama.h"

#include <iostream>
#include <vector>

#include "cache.h"

#define CPU (intern_->cpu)
#define CPU_CYCLE(cpu) (champsim::get_cpu_cycles(cpu))
#define CPU_INSTR(cpu) (champsim::get_cpu_instrs(cpu))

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

std::string umama::get_config_string(Config cfg)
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

std::string umama::get_mode_string(Mode md)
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

uint32_t umama::get_streamer_degree(Config cfg)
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

uint32_t umama::get_stride_degree(Config cfg)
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

// Hardcoded for now: just the number of prefetcher components turned on/off by the various policies
uint32_t umama::get_demand(Config cfg)
{
  switch (cfg) {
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

void umama::prefetcher_initialize()
{
  // Select allowable configs
  if (champsim::def::use_all_configs) {
    active_num_configs = Config::NumConfigs;
  } else {
    active_num_configs = NUM_PRUNED_CONFIGS;
  }

  // Initialize the various contexts
  contexts.resize(champsim::def::umama_num_contexts);

  for (size_t i = 0; i < contexts.size(); i++) {
    contexts[i].random_rr_arm = 0;
    contexts[i].M2 = 0;

    contexts[i].d_time_steps = 0.0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
      contexts[i].reward_vec.push_back(0.0);
      contexts[i].common_reward_vec.push_back(0.0);
      contexts[i].num_d_sel_vec.push_back(0.0);

      if (i == 0 && cfg_it == (uint64_t)config) {
        contexts[i].num_d_sel_vec[cfg_it] = 1.0;
        contexts[i].time_steps = 1.0;
        contexts[i].d_time_steps = 1.0;
      }
    }
  }

  context = &contexts[0];

  // Initialize the D_UCB algorithm
  gamma = champsim::def::d_ucb_gamma;
  access_counter = 0;
  cycle_stamp = 0;
  ret_inst_stamp = 0;
  for (size_t i = 0; i < NUM_CPUS; i++) {
    core_cycle_counts.push_back(0);
    core_insts_retired.push_back(0);
  }

  /* create component prefetchers */
  streamer = new Streamer(intern_);
  assert(streamer);
  stride_pref = new ip_stride(intern_);
  assert(stride_pref);
}

uint32_t umama::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
                                         uint32_t metadata_in)
{
  if (intern_->warmup) {
    return 0; // Don't do anything during the warmup phase
  }

  stats.called++;

  update_prefetcher_d_ucb();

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

void umama::update_M2(double prior_avg, double curr_avg, double sample)
{
  for (auto& c : contexts) {
    c.M2 = gamma * c.M2;
  }

  context->M2 += (sample - prior_avg) * (sample - curr_avg);
}

/**
 * Currently implemented as a linear division based on LLC MSHR occupancy.
 */
uint16_t umama::update_context()
{
  double memory_utilization = average_mshr_occupancy("LLC");
  uint16_t idx = (uint16_t)(memory_utilization * champsim::def::umama_num_contexts);
  context = &contexts[idx];
  return idx;
}

void umama::update_prefetcher_d_ucb()
{
  access_counter++;

  uint64_t cpu_cycle = CPU_CYCLE(CPU);
  uint64_t ret_insts = CPU_INSTR(CPU);

  if (access_counter == champsim::def::power7_explore_epoch) {
    stale_cycle_stamp = cpu_cycle;
    stale_ret_inst_stamp = ret_insts;

    if (champsim::def::umama_cap_global_loss || champsim::def::d_ucb_use_global_reward) {
      cycle_counts.clear();
      retired_counts.clear();

      for (size_t i = 0; i < NUM_CPUS; i++) {
        cycle_counts.push_back(CPU_CYCLE(i));
        retired_counts.push_back(CPU_INSTR(i));
      }
    }
  }

  if (access_counter >= champsim::def::power7_explore_epoch) {

    if (cpu_cycle - stale_cycle_stamp >= champsim::def::update_latency) {
      cpu_cycle = stale_cycle_stamp;
      ret_insts = stale_ret_inst_stamp;
    } else {
      stats.config.histogram[config][mode]++;
      return;
    }

    // Update the common reward tracker if we're using that
    if (champsim::def::umama_cap_global_loss) {
      double common_rew = 0;
      for (size_t i = 0; i < NUM_CPUS; i++) {
        common_rew += (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]);
      }
      common_rew /= (double)NUM_CPUS;
      context->common_reward_vec[(uint64_t)config] =
          (context->common_reward_vec[(uint64_t)config] * (context->num_d_sel_vec[(uint64_t)config] - 1) + (common_rew / context->common_IPC_norm))
          / context->num_d_sel_vec[(uint64_t)config];
    }

    // Change policy.
    double local_IPC = (double)(ret_insts - ret_inst_stamp) / (double)(cpu_cycle - cycle_stamp);
    if constexpr (champsim::def::d_ucb_use_global_reward) {
      double running_IPC = 0;
      for (size_t i = 0; i < NUM_CPUS; i++) {
        running_IPC += (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]);
      }
      running_IPC /= (double)NUM_CPUS;

      running_IPC = running_IPC * champsim::def::d_ucb_global_reward_factor + local_IPC * (1 - champsim::def::d_ucb_global_reward_factor);

      local_IPC = running_IPC;
    }

    double avg_IPC = context->reward_vec[(uint64_t)config];
    double d_selections = context->num_d_sel_vec[(uint64_t)config];
    // selections is updated in get_winner_config according to Nm(t) = 1 + g * Nm(t-1).
    // thus, selections - 1 is the g * Nm(t-1) value. Thus this is the equation for updating the reward.
    context->reward_vec[(uint64_t)config] = (avg_IPC * (d_selections - 1) + (local_IPC / context->IPC_norm)) / d_selections;
    update_M2(avg_IPC, context->reward_vec[(uint64_t)config], local_IPC / context->IPC_norm);
    Config old_config = config;

    if ((context->time_steps == (uint16_t)active_num_configs) && (champsim::def::normalize_reward_rr == 1)) {

      // Traverse rew vector to find average
      double total_rew_rr = 0.0;
      double total_rew_com = 0.0;
      for (auto it = context->reward_vec.begin(); it != context->reward_vec.end(); it++) {
        total_rew_rr += *it;
      }
      for (auto it = context->common_reward_vec.begin(); it != context->common_reward_vec.end(); it++) {
        total_rew_com += *it;
      }

      // Set IPC_norm to average
      context->IPC_norm = total_rew_rr / ((uint16_t)active_num_configs);
      context->common_IPC_norm = total_rew_com / ((uint16_t)active_num_configs);

      // Normalize existing vector values with average
      for (auto it = context->reward_vec.begin(); it != context->reward_vec.end(); it++) {
        *it = *it / context->IPC_norm;
      }
      for (auto it = context->common_reward_vec.begin(); it != context->common_reward_vec.end(); it++) {
        *it = *it / context->common_IPC_norm;
      }


      // Normalize the variance as well
      context->M2 = context->M2 / (context->IPC_norm * context->IPC_norm);
    }

    // Get the new contextual information before we decide on our next action.
    uint16_t new_context_idx = update_context();

    double old_util, new_util;
    config = get_winner_config(old_util, new_util);

    if (old_config != config) {
      EXPLORE();
    } else {
      NO_EXPLORE();
    }

    access_counter = 0;
    cycle_stamp = cpu_cycle;
    ret_inst_stamp = ret_insts;

    if constexpr (champsim::def::d_ucb_use_global_reward || champsim::def::umama_cap_global_loss) {
      core_cycle_counts = cycle_counts;
      core_insts_retired = retired_counts;
    }

    context_over_time.push_back(new_context_idx);
    vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(cpu_cycle, (uint16_t)config));
    rewards_over_time.push_back(context->reward_vec);
    ipc_over_time.push_back(local_IPC);
  }

  // Set the degrees of our prefetchers
  streamer->set_pref_degree(get_streamer_degree(config));
  stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

  stats.config.histogram[config][mode]++;
}

umama::Config umama::get_winner_config(double& old_util, double& new_util)
{
  // If we're enforcing a single arm choice, then choose that.
  if constexpr (champsim::def::force_arm != -1) {
    return (Config)(champsim::def::force_arm >= 0 ? champsim::def::force_arm : 0);
  }

  double max_util = -0.0001;
  double curr_policy_util = -0.0001;
  Config best_cfg = (Config)0;

  if (context->random_rr_arm == (uint32_t)active_num_configs) {
    // TODO: should we use this sort of upper-confidence bound estimator for the global reward,
    //       or should we just directly use the mean?
    vector<double> global_values;
    for (size_t i = 0; i < context->common_reward_vec.size(); i++) {
      double times_tried = (context->num_d_sel_vec[i] > 0.00001) ? context->num_d_sel_vec[i] : 0.00001;
      global_values.push_back(context->common_reward_vec[i] + champsim::def::exploration_bonus * std::sqrt(std::log(context->d_time_steps) / times_tried));
    }
    double max_global_perf = *std::max_element(global_values.begin(), global_values.end());

    for (uint32_t index = 0; index < (uint32_t)active_num_configs; ++index) {
      double times_tried = (context->num_d_sel_vec[index] > 0.00001) ? context->num_d_sel_vec[index] : 0.00001;
      double variance = context->M2 / (context->d_time_steps - 1);
      variance = std::min(variance, champsim::def::variance_cap);

      double cur_util;
      if constexpr (champsim::def::umama_variance) {
        cur_util = context->reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(variance * std::log(context->d_time_steps) / times_tried);
      } else {
        cur_util = context->reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(std::log(context->d_time_steps) / times_tried);
      }

      if (index == config) {
        curr_policy_util = cur_util;
      }

      if (cur_util > max_util) {
        bool common_reward_disables = false;

        // Potentially disable arms that are known to result in poor global performance.
        if (champsim::def::umama_cap_global_loss && (global_values[index] < champsim::def::umama_global_loss_frac * max_global_perf)) {
          common_reward_disables = true;
        }

        if (!common_reward_disables) {
          max_util = cur_util;
          best_cfg = (Config)index;
        }
      }
    }

    assert(max_util > 0 && curr_policy_util > 0);
  } else {
    // Test the arms out in reverse
    best_cfg = (Config)context->random_rr_arm;
    context->random_rr_arm++;
  }

  // Timestep update is done here.
  for (auto& c : contexts) {
    c.d_time_steps = 1.0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
      c.num_d_sel_vec[cfg_it] = gamma * c.num_d_sel_vec[cfg_it];
      c.d_time_steps += c.num_d_sel_vec[cfg_it];
    }

    c.num_d_sel_vec[(uint64_t)best_cfg] += 1.0;
  }
  context->time_steps++;

  old_util = curr_policy_util;
  new_util = max_util;

  return best_cfg;
}

void umama::invoke_prefetcher_next_line(champsim::address address)
{
  stats.pred.total++;
  champsim::block_number pf_addr{address};
  prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t umama::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in)
{
  return CPU;
}

void umama::prefetcher_cycle_operate()
{
  stride_pref->prefetcher_cycle_operate();
  streamer->prefetcher_cycle_operate();
}

void umama::print_config()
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

void umama::prefetcher_final_stats()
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
    std::cout << ", " << context_over_time[i];

    std::cout << std::endl;
  }

  streamer->prefetcher_final_stats();
  stride_pref->prefetcher_final_stats();
}
