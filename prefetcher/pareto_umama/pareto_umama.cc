#include "pareto_umama.h"

#include <iostream>
#include <vector>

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

std::string pareto_umama::get_config_string(Config cfg)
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

std::string pareto_umama::get_mode_string(Mode md)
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

uint32_t pareto_umama::get_streamer_degree(Config cfg)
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

uint32_t pareto_umama::get_stride_degree(Config cfg)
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

void pareto_umama::prefetcher_initialize()
{
  // Select allowable configs
  if (champsim::def::use_all_configs) {
    // assert(false && "Cannot use the 'use_all_configs' option with the pareto_umama: ordering will be violated!");
    active_num_configs = Config::NumConfigs;
  } else {
    active_num_configs = NUM_PRUNED_CONFIGS;
  }

  // Initialize the various contexts
  contexts.resize(champsim::def::umama_num_contexts);

  for (size_t i = 0; i < contexts.size(); i++) {
    contexts[i].state = &(contexts[i].states[0]);

    for (auto &state : contexts[i].states) {
      state.random_rr_arm = 0;
      state.M2 = 0;

      state.d_time_steps = 0.0;
      for (uint16_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
        state.reward_vec.push_back(0.0);
        state.num_d_sel_vec.push_back(0.0);

        if (i == 0 && cfg_it == (uint16_t)config) {
          state.num_d_sel_vec[cfg_it] = 1.0;
          state.time_steps = 1.0;
          state.d_time_steps = 1.0;
        }
      }
    }

    for (uint16_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
      contexts[i].arms.push_back(cfg_it);
    }

    // Start in the local optimization phase
    contexts[i].global_optimization = false;
    contexts[i].phase_counter = 0;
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

uint32_t pareto_umama::prefetcher_cache_operate(champsim::address addr, champsim::address ip, uint8_t cache_hit, bool useful_prefetch, access_type type,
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

void pareto_umama::update_M2(double prior_avg, double curr_avg, double sample)
{
  assert(!std::isnan(prior_avg));
  assert(!std::isnan(curr_avg));
  assert(!std::isnan(sample));

  for (auto& c : contexts) {
    assert(c.state != nullptr);
    c.state->M2 = gamma * c.state->M2;
  }

  context->state->M2 += (sample - prior_avg) * (sample - curr_avg);
}

/**
 * Currently implemented as a linear division based on LLC MSHR occupancy.
 */
uint16_t pareto_umama::update_context()
{
  double memory_utilization = average_mshr_occupancy("LLC");
  uint16_t idx = (uint16_t)(memory_utilization * champsim::def::umama_num_contexts);
  context = &contexts[idx];
  return idx;
}

void pareto_umama::update_prefetcher_d_ucb()
{
  access_counter++;

  uint64_t cpu_cycle = CPU_CYCLE(CPU);
  uint64_t ret_insts = CPU_INSTR(CPU);

  // Check whether we need to swap between global and local optimization
  if (!context->global_optimization && context->phase_counter == champsim::def::pareto_exploration_period) {
    // Swap to global optimization

    CHECKPOINT();

    // Determine which arms should be enabled.
    // TODO: currently enabling all pareto-optimal arms, but this might need to be limited.
    double highest_value = 0;
    context->arms.clear();
    for(uint16_t i = 0; i < active_num_configs; i++) {
      // Crucially, assumes arms are logically ordered in increasing order of aggressiveness
      if(highest_value < context->state->reward_vec[i]) {
        highest_value = context->state->reward_vec[i];
        context->arms.push_back(i);
      }
    }

    // Change the active context
    context->state = &context->states[1];
    context->state->num_d_sel_vec[config] += 1;

    context->global_optimization = true;
    context->phase_counter = 0;

    CHECKPOINT();

  } else if (context->global_optimization && context->phase_counter == champsim::def::pareto_exploitation_period) {
    // swap to local optimization

    CHECKPOINT();

    // Change the active context
    context->state = &context->states[0];

    // Enable all arms again
    context->arms.clear();
    for(uint16_t i = 0; i < active_num_configs; i++) {
      context->arms.push_back(i);
    }

    // Reset everything
    // TODO: might be best if we can figure out a way around this
    context->state->random_rr_arm = 0;
    context->state->M2 = 0;
    context->state->d_time_steps = 1.0;
    context->state->reward_vec.clear();
    context->state->num_d_sel_vec.clear();
    for (uint16_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
      context->state->reward_vec.push_back(0.0);
      context->state->num_d_sel_vec.push_back(0.0);
    }
    context->state->num_d_sel_vec[config] = 1; // TODO: slightly incorrect, since we should decrement the previous state's counter as well, since they never get the reward.
    context->state->IPC_norm = 1.0;

    context->global_optimization = false;
    context->phase_counter = 0;

    CHECKPOINT();
  }

  if (access_counter == champsim::def::power7_explore_epoch) {
    CHECKPOINT();

    stale_cycle_stamp = cpu_cycle;
    stale_ret_inst_stamp = ret_insts;

    cycle_counts.clear();
    retired_counts.clear();
    for (size_t i = 0; i < NUM_CPUS; i++) {
      cycle_counts.push_back(CPU_CYCLE(i));
      retired_counts.push_back(CPU_INSTR(i));
    }

    CHECKPOINT();
  }

  if (access_counter >= champsim::def::power7_explore_epoch) {

    CHECKPOINT();

    if (cpu_cycle - stale_cycle_stamp >= champsim::def::update_latency) {
      cpu_cycle = stale_cycle_stamp;
      ret_insts = stale_ret_inst_stamp;
    } else {
      stats.config.histogram[config][mode]++;
      return;
    }

    CHECKPOINT();

    constexpr bool use_geomean = true;

    // Change policy.
    double local_IPC = (double)(ret_insts - ret_inst_stamp) / (double)(cpu_cycle - cycle_stamp);
    if (context->global_optimization) {
      double running_IPC = 0;

      if constexpr (use_geomean) {
        running_IPC = 1;
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = std::max((double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]), 0.001);
          running_IPC *= core_ipc;
        }
        running_IPC = std::pow(running_IPC, 1.0 / (double)NUM_CPUS);
      } else {
        for (size_t i = 0; i < NUM_CPUS; i++) {
          double core_ipc = (double)(retired_counts[i] - core_insts_retired[i]) / (double)(cycle_counts[i] - core_cycle_counts[i]);
          running_IPC += core_ipc;
        }
        running_IPC /= (double)NUM_CPUS;
      }

      local_IPC = running_IPC;
    }

    CHECKPOINT();

    assert(context != nullptr);
    assert(context->state != nullptr);

    if(!((uint64_t)config < context->state->reward_vec.size())) {
      std::cout << "config " << config << " exceeds size of reward vec (" << context->state->reward_vec.size() << ")" << std::endl;
    }
    assert((uint64_t)config < context->state->reward_vec.size());

    double avg_IPC = context->state->reward_vec[(uint64_t)config];
    double d_selections = context->state->num_d_sel_vec[(uint64_t)config];
    // selections is updated in get_winner_config according to Nm(t) = 1 + g * Nm(t-1).
    // thus, selections - 1 is the g * Nm(t-1) value. Thus this is the equation for updating the reward.
    context->state->reward_vec[(uint64_t)config] = (avg_IPC * (d_selections - 1) + (local_IPC / context->state->IPC_norm)) / d_selections;
    update_M2(avg_IPC, context->state->reward_vec[(uint64_t)config], local_IPC / context->state->IPC_norm);
    Config old_config = config;

    CHECKPOINT();

    if ((context->state->time_steps == context->arms.size()) && (champsim::def::normalize_reward_rr == 1)) {

      CHECKPOINT();

      // Traverse rew vector to find average
      double total_rew_rr = 0.0;
      for (auto it = context->state->reward_vec.begin(); it != context->state->reward_vec.end(); it++) {
        total_rew_rr += *it;
      }

      // Set IPC_norm to average
      context->state->IPC_norm = total_rew_rr / (double)context->arms.size();

      // Normalize existing vector values with average
      for (auto it = context->state->reward_vec.begin(); it != context->state->reward_vec.end(); it++) {
        *it = *it / context->state->IPC_norm;
      }

      // Normalize the variance as well
      context->state->M2 = context->state->M2 / (context->state->IPC_norm * context->state->IPC_norm);
    }

    CHECKPOINT();

    // Get the new contextual information before we decide on our next action.
    uint16_t new_context_idx = update_context();

    CHECKPOINT();

    double old_util, new_util;
    config = get_winner_config(old_util, new_util);

    CHECKPOINT();

    if (old_config != config) {
      EXPLORE();
    } else {
      NO_EXPLORE();
    }

    access_counter = 0;
    cycle_stamp = cpu_cycle;
    ret_inst_stamp = ret_insts;

    core_cycle_counts = cycle_counts;
    core_insts_retired = retired_counts;

    context_over_time.push_back(new_context_idx);
    vec_cfg_stats.push_back(std::pair<uint64_t, uint16_t>(CPU_CYCLE(CPU), (uint16_t)config));
    rewards_over_time.push_back(context->state->reward_vec);
    ipc_over_time.push_back(local_IPC);

    CHECKPOINT();

    context->phase_counter++;
  }

  // Set the degrees of our prefetchers
  streamer->set_pref_degree(get_streamer_degree(config));
  stride_pref->PREFETCH_DEGREE = get_stride_degree(config);

  stats.config.histogram[config][mode]++;
}

pareto_umama::Config pareto_umama::get_winner_config(double& old_util, double& new_util)
{
  // If we're enforcing a single arm choice, then choose that.
  if constexpr (champsim::def::force_arm != -1) {
    return (Config)(champsim::def::force_arm >= 0 ? champsim::def::force_arm : 0);
  }

  double max_util = -0.0001;
  double curr_policy_util = -0.0001;
  Config best_cfg = (Config)0;

  if (context->state->random_rr_arm >= context->arms.size()) {

    double variance;
    if(context->state->d_time_steps > 1) {
      variance = context->state->M2 / (context->state->d_time_steps - 1);
    } else {
      variance = 0;
    }
    
    for (uint32_t index = 0; index < active_num_configs; ++index) {
      double times_tried = (context->state->num_d_sel_vec[index] > 0.00001) ? context->state->num_d_sel_vec[index] : 0.00001;

      double cur_util;
      if constexpr (champsim::def::umama_variance) {
        cur_util = context->state->reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(variance * std::log(context->state->d_time_steps) / times_tried);
      } else {
        cur_util = context->state->reward_vec[index] + champsim::def::exploration_bonus * std::sqrt(std::log(context->state->d_time_steps) / times_tried);
      }

      if (index == config) {
        curr_policy_util = cur_util;
      }

      if (cur_util > max_util && std::find(context->arms.begin(), context->arms.end(), index) != context->arms.end()) {
        max_util = cur_util;
        best_cfg = (Config)index;
      }
    }

    if(!(max_util > 0 && curr_policy_util > 0)) {
      std::cerr << max_util << " " << curr_policy_util << " " << config << " " << best_cfg << " " << variance << " " << context->state->d_time_steps << " " << context->state->M2 << std::endl;
    }
    assert(max_util > 0 && curr_policy_util > 0);
  } else {
    // Test the arms out in reverse
    best_cfg = (Config)context->state->random_rr_arm;
    context->state->random_rr_arm++;
  }

  // Timestep update is done here.
  for (auto& c : contexts) {
    c.state->d_time_steps = 1.0;
    for (uint64_t cfg_it = 0; cfg_it < active_num_configs; cfg_it++) {
      c.state->num_d_sel_vec[cfg_it] = gamma * c.state->num_d_sel_vec[cfg_it];
      c.state->d_time_steps += c.state->num_d_sel_vec[cfg_it];
    }

    c.state->num_d_sel_vec[(uint64_t)best_cfg] += 1.0;
  }
  context->state->time_steps++;

  old_util = curr_policy_util;
  new_util = max_util;

  return best_cfg;
}

void pareto_umama::invoke_prefetcher_next_line(champsim::address address)
{
  stats.pred.total++;
  champsim::block_number pf_addr{address};
  prefetch_line(champsim::address{pf_addr + 1}, true, 0);
}

uint32_t pareto_umama::prefetcher_cache_fill(champsim::address addr, long set, long way, uint8_t prefetch, champsim::address evicted_addr, uint32_t metadata_in)
{
  return CPU;
}

void pareto_umama::prefetcher_cycle_operate()
{
  stride_pref->prefetcher_cycle_operate();
  streamer->prefetcher_cycle_operate();
}

void pareto_umama::print_config()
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

void pareto_umama::prefetcher_final_stats()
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
