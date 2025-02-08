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
# # PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"
# # PREFETCHERS+=" -S bandit_all_arms:L2C.prefetcher=bandit_power7,def.use_all_configs=true" # This is now default
# # PREFETCHERS+=" -S copycat:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true"

# PREFETCHERS+=" -S grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_global_reward=true"
# PREFETCHERS+=" -S cc_grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true,def.d_ucb_use_global_reward=true"

# PREFETCHERS+=" -S umama_variance:L2C.prefetcher=umama,def.umama_variance=true,def.exploration_bonus=0.18"
# PREFETCHERS+=" -S umama_context:L2C.prefetcher=umama,def.umama_num_contexts=4"
# PREFETCHERS+=" -S umama_cap:L2C.prefetcher=umama,def.umama_cap_global_loss=true,def.umama_global_loss_frac=0.95"
# PREFETCHERS+=" -S umama_grw:L2C.prefetcher=umama,def.umama_num_contexts=4,def.umama_variance=true,exploration_bonus=0.1,def.d_ucb_use_global_reward=true"
# PREFETCHERS+=" -S umama_vartext:L2C.prefetcher=umama,def.umama_variance=true,def.exploration_bonus=0.18,def.umama_num_contexts=4"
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
# PREFETCHERS+=" -S naive_epsilon:L2C.prefetcher=naive_sampling,def.ns_global_buf_size=64,def.lsteps_per_gstep=20,def.e_0=0.4,def.e_l=0.4,def.ns_epsilon_greedy=true"
# PREFETCHERS+=" -S naive_ducb:L2C.prefetcher=naive_sampling,def.ns_global_buf_size=64,def.lsteps_per_gstep=20,def.e_0=0.4,def.exploration_bonus=0.05,def.ns_epsilon_greedy=false"

PREFETCHERS+=" -S naive_ducb2_ws:"\
"L2C.prefetcher=naive_sampling,"\
"def.ns_global_buf_size=24,"\
"def.lsteps_per_gstep=5,"\
"def.ns_epsilon_greedy=false,"\
"def.ns_epsilon_arbit=false,"\
"def.exploration_bonus=0.02,"\
"def.d_ucb_gamma=0.995,"\
"def.naive_transition_requires_one=false,"\
"def.ns_use_harm=false,"\
"def.ns_stale_data=true,"\
"def.ns_use_gmean=false,"\
"def.phase_latency=200,"\
"def.ns_global_gamma=0.9995,"\
"def.umama_num_contexts=1,"\
"def.ns_arbit_avg_both_arms=true,"\
"def.ns_send_normalized_ipc=true,"\
"def.ns_acc_harm=true,"\
"def.ns_arbit_gamma=0.995,"\
"def.arbit_exploration_bonus=0.1,"\
"def.norm_is_max=false,"\
"def.explore_epoch_instructions=50"
echo $PREFETCHERS

PARAM_SCAN=""
# PARAM_SCAN+=" -P def.norm_is_max=false"
# PARAM_SCAN+=" -P def.norm_is_min=false"
# PARAM_SCAN+=" -P def.norm_is_ducbmin=true"
# PARAM_SCAN+=" -P def.ns_acc_harm=true"
# PARAM_SCAN+=" -P def.ns_arbit_gamma=0.995,0.985"
# PARAM_SCAN+=" -P def.arbit_exploration_bonus=0.2,0.05"

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $NICE_USER $PREFETCHERS $PARAM_SCAN $DRY_RUN "$@"
}

# Run a batch of jobs on some machines that are connected via ssh
SSH_NUM_THREADS=32
SSH_MACHINE_LIST= # Must override
run_sim_ssh() {
        scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG $PREFETCHERS $PARAM_SCAN --nt $SSH_NUM_THREADS $DRY_RUN "$@" --ssh $SSH_MACHINE_LIST
}

# Default value turns the simulation off
CONF_1CORE=" -n"
CONF_2CORE=" -n"
CONF_4CORE=" -n"
CONF_8CORE=" -n"
CONF_16CORE="-n"
CONF_32CORE="-n"

# Calibrated for a maximum of 4 or 8 core system
L1D_CONFIG=" -P L1D.sets=64   -P L1D.ways=8  -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=1024 -P L2C.ways=12 -P L2C.mshr_size=40 -P L2C.max_tag_check=3 -P L2C.max_fill=3"
LLC_CONFIG=" -P LLC.sets=8192 -P LLC.ways=10 -P LLC.max_tag_check=12 -P LLC.max_fill=12 -P LLC.mshr_size=120 -P LLC.rq_size=32 -P LLC.wq_size=32 -P LLC.pq_size=32 -P LLC.latency=100"
MEM_CONFIG=" -P physical_memory.data_rate=2400 -P physical_memory.channels=1 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"

CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
CONF_2CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
CONF_8CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"
CONF_16CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16"
CONF_32CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32"

#### Single core measurements ####
WARMUP=1000000
INSTRS=250000000

# All the traces that we have

#### Run all of the heterogeneous workloads ####
NAME=het.4
run_sim -t tlists/sensitivity_scans/hetmix_0.25S_4C.tlist  $CONF_4CORE
NAME=het.8
run_sim -t tlists/sensitivity_scans/hetmix_0.25S_8C.tlist  $CONF_8CORE

# These will be issued separately, but the commands are generated here to be copied from the output

NAME=homo.1
# SSH_MACHINE_LIST="node0.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node1.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node2.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node3.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node4.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node5.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node6.blocked-230672.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node7.blocked-230672.bandits0.emulab.net"
# run_sim_ssh -t tlists/high_1c_bandit_speedup/homogeneous_1C.tlist  $CONF_1CORE -n
# run_sim -t tlists/high_1c_bandit_speedup/homogeneous_1C.tlist  $CONF_1CORE

NAME=het.2
# SSH_MACHINE_LIST="node0.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node1.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node2.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node3.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node4.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node5.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node6.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node7.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node8.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node9.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node10.blocked-230673.bandits0.emulab.net"
# SSH_MACHINE_LIST+=" node11.blocked-230673.bandits0.emulab.net"
# run_sim_ssh -t tlists/high_1c_bandit_speedup/sensitive_hetmix_2C.tlist  $CONF_2CORE -n
run_sim -t tlists/sensitivity_scans/hetmix_0.25S_2C.tlist  $CONF_2CORE
