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

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

# The prefetchers that we want to evaluate
PREFETCHERS=
# PREFETCHERS+=" -S no:L2C.prefetcher=no"
# PREFETCHERS+=" -S next_line:L2C.prefetcher=next_line"
# PREFETCHERS+=" -S ip_stride:L2C.prefetcher=ip_stride"
# PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
# PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"
# PREFETCHERS+=" -S copycat:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true"
# PREFETCHERS+=" -S grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_global_reward=true"
# PREFETCHERS+=" -S cc_grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true,def.d_ucb_use_global_reward=true"
PREFETCHERS+=" -S one_explorer:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=1"
PREFETCHERS+=" -S two_explorers:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=2"
#PREFETCHERS+=" -S hysteresis_0.05:L2C.prefetcher=bandit_power7,def.d_ucb_hysteresis=0.05" # TODO: would it be better to just decrease the exploration bonus?

echo $PREFETCHERS

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $PREFETCHERS $DRY_RUN "$@"
}

CONF_1CORE=" -P num_cores=1  -P LLC.sets=2048  -P LLC.max_tag_check=4   -P LLC.max_fill=4   -P LLC.mshr_size=32   -P physical_memory.data_rate=1200 -P physical_memory.channels=1"
CONF_2CORE=" -P num_cores=2  -P LLC.sets=4096  -P LLC.max_tag_check=8   -P LLC.max_fill=8   -P LLC.mshr_size=64   -P physical_memory.data_rate=2400 -P physical_memory.channels=1"
CONF_4CORE=" -P num_cores=4  -P LLC.sets=8192  -P LLC.max_tag_check=16  -P LLC.max_fill=16  -P LLC.mshr_size=128  -P physical_memory.data_rate=4800 -P physical_memory.channels=1"
CONF_8CORE=" -P num_cores=8  -P LLC.sets=16384 -P LLC.max_tag_check=32  -P LLC.max_fill=32  -P LLC.mshr_size=256  -P physical_memory.data_rate=4800 -P physical_memory.channels=2"
CONF_16CORE="-P num_cores=16 -P LLC.sets=32768 -P LLC.max_tag_check=64  -P LLC.max_fill=64  -P LLC.mshr_size=512  -P physical_memory.data_rate=4800 -P physical_memory.channels=4"
CONF_32CORE="-P num_cores=32 -P LLC.sets=65536 -P LLC.max_tag_check=128 -P LLC.max_fill=128 -P LLC.mshr_size=1024 -P physical_memory.data_rate=4800 -P physical_memory.channels=8"



#### Run all of the homogeneous workloads ####

# 80M instructions will take a while on the larger core counts, but it's necessary to
# allow the prefetchers to warm up sufficiently.
# 
# Becuase the bandit prefetcher uses IPC as its learning reward, we cannot enable the
# warmup mode, since it will skew IPC by e.g. enabling perfect branch prediction.
WARMUP=0
INSTRS=80000000

NAME=homo.1
run_sim -t tlists/homogeneous_1C.tlist  $CONF_1CORE
NAME=homo.2
run_sim -t tlists/homogeneous_2C.tlist  $CONF_2CORE
NAME=homo.4
run_sim -t tlists/homogeneous_4C.tlist  $CONF_4CORE
NAME=homo.8
run_sim -t tlists/homogeneous_8C.tlist  $CONF_8CORE
NAME=homo.16
run_sim -t tlists/homogeneous_16C.tlist $CONF_16CORE
NAME=homo.32
run_sim -t tlists/homogeneous_32C.tlist $CONF_32CORE



#### Run all of the heterogeneous workloads ####

# 15M instructions only for the slowest trace.
WARMUP=0
INSTRS=15000000

NAME=het.1
run_sim -t tlists/sensitive_hetmix_1C.tlist  $CONF_1CORE
NAME=het.2
run_sim -t tlists/sensitive_hetmix_2C.tlist  $CONF_2CORE
NAME=het.4
run_sim -t tlists/sensitive_hetmix_4C.tlist  $CONF_4CORE
NAME=het.8
run_sim -t tlists/sensitive_hetmix_8C.tlist  $CONF_8CORE
NAME=het.16
run_sim -t tlists/sensitive_hetmix_16C.tlist $CONF_16CORE
NAME=het.32
run_sim -t tlists/sensitive_hetmix_32C.tlist $CONF_32CORE

