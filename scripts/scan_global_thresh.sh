#!/bin/bash

# Run all of the configurations of interest for this project.
# Should be called from the project root.

if [ "$#" -ne 1 ]; then
        echo "Illegal number of parameters. Must specify output directory."
	exit 1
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
PREFETCHERS+=" -S naive_ducb2_ws:"\
"L2C.prefetcher=naive_sampling,"\
"def.ns_global_buf_size=24,"\
"def.lsteps_per_gstep=5,"\
"def.ns_epsilon_greedy=false,"\
"def.ns_epsilon_arbit=false,"\
"def.exploration_bonus=0.01,"\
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
"def.norm_is_max=true,"\
"def.explore_epoch_instructions=50,"\
"def.conditional_global_reward=true"

echo $PREFETCHERS

PARAM_SCAN=""
PARAM_SCAN+=" -P def.conditional_global_threshold=0.1,0.25,0.35,0.5,0.65,0.75,0.85"

NUM_TRACES=20

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        python scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $NICE_USER $PREFETCHERS $PARAM_SCAN $DRY_RUN "$@" --max-traces $NUM_TRACES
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
#NAME=het.8
#run_sim -t tlists/sensitivity_scans/hetmix_1S_8C.tlist  $CONF_8CORE
NAME=het.4
run_sim -t tlists/sensitivity_scans/hetmix_1S_4C.tlist  $CONF_4CORE
#NAME=het.2
#run_sim -t tlists/sensitivity_scans/hetmix_1S_2C.tlist  $CONF_2CORE
