#!/bin/bash

# Run all of the configurations of interest for this project.
# Should be called from the project root.

if [ "$#" -ne 1 ]; then
        echo "Illegal number of parameters. Must specify output directory."
fi

# Uncomment the second line to turn on dry-run mode
DRY_RUN=   # Full simulation
# DRY_RUN=-N # Compile and generate collateral, but don't simulate
# DRY_RUN=-n # Complete dry run

OUTPUT_DIR=$1

# Uncomment the second line to enable nice-user mode for condor
NICE_USER=
NICE_USER=--nice-user # Take a low-priority slot on the condor cluster

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

# The prefetchers that we want to evaluate
PREFETCHERS=
PREFETCHERS+=" -S no:L2C.prefetcher=no"
# PREFETCHERS+=" -S next_line:L2C.prefetcher=next_line"
PREFETCHERS+=" -S ip_stride:L2C.prefetcher=ip_stride"
# PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"
# PREFETCHERS+=" -S bandit_all_arms:L2C.prefetcher=bandit_power7,def.use_all_configs=true" # This is now default
# PREFETCHERS+=" -S copycat:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true"
PREFETCHERS+=" -S grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_global_reward=true"
# PREFETCHERS+=" -S cc_grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true,def.d_ucb_use_global_reward=true"
PREFETCHERS+=" -S umama_variance:L2C.prefetcher=umama,def.umama_variance=true,def.exploration_bonus=0.18"
# PREFETCHERS+=" -S umama_context:L2C.prefetcher=umama,def.umama_num_contexts=4"
# PREFETCHERS+=" -S umama_cap:L2C.prefetcher=umama,def.umama_cap_global_loss=true,def.umama_global_loss_frac=0.95"
# PREFETCHERS+=" -S umama_grw:L2C.prefetcher=umama,def.umama_num_contexts=4,def.umama_variance=true,exploration_bonus=0.1,def.d_ucb_use_global_reward=true"
PREFETCHERS+=" -S umama_vartext:L2C.prefetcher=umama,def.umama_variance=true,def.exploration_bonus=0.18,def.umama_num_contexts=4"
# PREFETCHERS+=" -S umama_concap:L2C.prefetcher=umama,def.umama_num_contexts=4,def.umama_cap_global_loss=true,def.umama_global_loss_frac=0.95"
# PREFETCHERS+=" -S umama_capvar:L2C.prefetcher=umama,def.umama_cap_global_loss=true,def.umama_global_loss_frac=0.95,def.umama_variance=true,exploration_bonus=0.1"
# PREFETCHERS+=" -S umama_all:L2C.prefetcher=umama,def.umama_variance=true,def.exploration_bonus=0.18,def.umama_num_contexts=4,def.umama_cap_global_loss=true,def.umama_global_loss_frac=0.95"
# PREFETCHERS+=" -S two_level:L2C.prefetcher=pareto_umama,def.umama_variance=true,def.exploration_bonus=0.18,def.umama_num_contexts=1,def.pareto_exploration_period=40,def.pareto_exploitation_period=1000"
# PREFETCHERS+=" -S tl_context:L2C.prefetcher=pareto_umama,def.umama_variance=true,def.exploration_bonus=0.18,def.umama_num_contexts=4,def.pareto_exploration_period=40,def.pareto_exploitation_period=1000"
# PREFETCHERS+=" -S prior_ex:L2C.prefetcher=bandit_power7,def.d_ucb_priority_exploration=true"
# PREFETCHERS+=" -S one_explorer:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=1"
# PREFETCHERS+=" -S two_explorers:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=2"
# PREFETCHERS+=" -S hysteresis_0.05:L2C.prefetcher=bandit_power7,def.d_ucb_hysteresis=0.05" # TODO: would it be better to just decrease the exploration bonus?
# PREFETCHERS+=" -S marden:L2C.prefetcher=marden,def.marden_epsilon=0.1,def.marden_decay=0.999,def.power7_explore_epoch=1000"
# PREFETCHERS+=" -S jiang:L2C.prefetcher=jiang,def.jiang_thresh=0.1"
# PREFETCHERS+=" -S unreasonably_perfect:L2C.prefetcher=no,L2C.unrealistic_perfection=true"
PREFETCHERS+=" -S naive_epsilon:L2C.prefetcher=naive_sampling,def.ns_global_buf_size=64,def.lsteps_per_gstep=20,def.e_0=0.4,def.exploration_bonus=0.05,def.ns_acc_harm=true,def.ns_epsilon_greedy=true"
PREFETCHERS+=" -S naive_ducb:L2C.prefetcher=naive_sampling,def.ns_global_buf_size=64,def.lsteps_per_gstep=20,def.e_0=0.4,def.exploration_bonus=0.05,def.ns_acc_harm=false,def.ns_epsilon_greedy=true"


echo $PREFETCHERS

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $NICE_USER $PREFETCHERS $DRY_RUN "$@"
}

# Default value turns the simulation off
CONF_1CORE=" -n"
CONF_2CORE=" -n"
CONF_4CORE=" -n"
CONF_8CORE=" -n"
CONF_16CORE="-n"
CONF_32CORE="-n"

# This scales back the LLC and memory configuration to fit a four-core system
# so that we can start seeing interference with smaller core counts.
# L1D_CONFIG=" -P L1D.sets=64   -P L1D.ways=8  -P L1D.mshr_size=32"
# L2C_CONFIG=" -P L2C.sets=1024 -P L2C.ways=16 -P L2C.mshr_size=48"
# LLC_CONFIG=" -P LLC.sets=8192 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=6 -P LLC.mshr_size=150 -P LLC.rq_size=32 -P LLC.wq_size=32 -P LLC.pq_size=32 -P LLC.latency=100"
# MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=1"

# Recalibrated again
L1D_CONFIG=" -P L1D.sets=64   -P L1D.ways=8  -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=1024 -P L2C.ways=12 -P L2C.mshr_size=40 -P L2C.max_tag_check=3 -P L2C.max_fill=3"
LLC_CONFIG=" -P LLC.sets=8192 -P LLC.ways=10 -P LLC.max_tag_check=12 -P LLC.max_fill=12 -P LLC.mshr_size=120 -P LLC.rq_size=32 -P LLC.wq_size=32 -P LLC.pq_size=32 -P LLC.latency=100"
MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=2"

CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
CONF_2CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
# CONF_8CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"  ## DISABLED
# CONF_16CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16" ## DISABLED
# CONF_32CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32" ## DISABLED

#### Run all of the homogeneous workloads ####

# 80M instructions will take a while on the larger core counts, but it's necessary to
# allow the prefetchers to warm up sufficiently.
# 
# Becuase the bandit prefetcher uses IPC as its learning reward, we cannot enable the
# warmup mode, since it will skew IPC by e.g. enabling perfect branch prediction.
WARMUP=10000000
INSTRS=300000000

# NAME=homo.1
# run_sim -t tlists/short_tests/homogeneous_1C.tlist  $CONF_1CORE
# NAME=homo.2
# run_sim -t tlists/short_tests/homogeneous_2C.tlist  $CONF_2CORE
# NAME=homo.4
# run_sim -t tlists/short_tests/homogeneous_4C.tlist  $CONF_4CORE
# # NAME=homo.8
# # run_sim -t tlists/short_tests/homogeneous_8C.tlist  $CONF_8CORE
# # NAME=homo.16
# # run_sim -t tlists/short_tests/homogeneous_16C.tlist $CONF_16CORE
# # NAME=homo.32
# # run_sim -t tlists/short_tests/homogeneous_32C.tlist $CONF_32CORE


# Traces that appear to be very sensitive to multicore effects
NAME=homo.1
run_sim -t tlists/new_sensitivity/homogeneous_1C.tlist  $CONF_1CORE
NAME=homo.2
run_sim -t tlists/new_sensitivity/homogeneous_2C.tlist  $CONF_2CORE
NAME=homo.4
run_sim -t tlists/new_sensitivity/homogeneous_4C.tlist  $CONF_4CORE
# NAME=homo.8
# run_sim -t tlists/new_sensitivity/homogeneous_8C.tlist  $CONF_8CORE
# NAME=homo.16
# run_sim -t tlists/new_sensitivity/homogeneous_16C.tlist $CONF_16CORE
# NAME=homo.32
# run_sim -t tlists/new_sensitivity/homogeneous_32C.tlist $CONF_32CORE


#### Run all of the heterogeneous workloads ####

# 20M instructions only for the slowest trace.
WARMUP=10000000
INSTRS=250000000

NAME=het.1
run_sim -t tlists/new_sensitivity/sensitive_hetmix_1C.tlist  $CONF_1CORE
NAME=het.2
run_sim -t tlists/new_sensitivity/sensitive_hetmix_2C.tlist  $CONF_2CORE
NAME=het.4
run_sim -t tlists/new_sensitivity/sensitive_hetmix_4C.tlist  $CONF_4CORE
# # NAME=het.8
# # run_sim -t tlists/new_sensitivity/sensitive_hetmix_8C.tlist  $CONF_8CORE
# # NAME=het.16
# # run_sim -t tlists/new_sensitivity/sensitive_hetmix_16C.tlist $CONF_16CORE
# # NAME=het.32
# # run_sim -t tlists/new_sensitivity/sensitive_hetmix_32C.tlist $CONF_32CORE

