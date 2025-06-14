#!/bin/bash

NS_PARAMS=" -S naive_ducb2_ws:"\
"L2C.prefetcher=naive_sampling,"\
"L1D.prefetcher=naive_sampling_l1d,"\
"def.lsteps_per_gstep=5,"\
"def.ns_epsilon_greedy=false,"\
"def.ns_epsilon_arbit=false,"\
"def.exploration_bonus=0.01,"\
"def.arbit_exploration_bonus=0.1,"\
"def.d_ucb_gamma=0.995,"\
"def.ns_global_gamma=0.999,"\
"def.ns_arbit_gamma=0.99,"\
"def.ns_global_buf_size=2,"\
"def.naive_transition_requires_one=false,"\
"def.ns_use_harm=false,"\
"def.ns_use_gmean=false,"\
"def.ns_stale_data=true,"\
"def.phase_latency=200,"\
"def.umama_num_contexts=1,"\
"def.ns_arbit_avg_both_arms=true,"\
"def.ns_send_normalized_ipc=true,"\
"def.norm_is_max=false,"\
"def.ns_acc_harm=true,"\
"def.explore_epoch_instructions=50,"\
"def.ns_access_scaling=true,"\
"def.ns_access_scaling_type=1,"\
"def.ns_access_rate_scaling=true,"\
"def.conditional_global_reward=true,"\
"def.ns_bandwidth_conditional_grw=false,"\
"def.ns_bw_conditional_coordination=false,"\
"def.ns_local_stale_data=true,"\
"def.ns_multilevel_control=true"

NS_PARAMS_1C="$NS_PARAMS,"\
"def.conditional_global_threshold=0"

NS_PARAMS_2C="$NS_PARAMS,"\
"def.conditional_global_threshold=0.3"

NS_PARAMS_4C="$NS_PARAMS,"\
"def.conditional_global_threshold=0.65"

NS_PARAMS_8C="$NS_PARAMS,"\
"def.conditional_global_threshold=0.825"

NS_PARAMS_16C="$NS_PARAMS,"\
"def.conditional_global_threshold=0.9125"

export NS_PARAMS_1C
export NS_PARAMS_2C
export NS_PARAMS_4C
export NS_PARAMS_8C

