#!/bin/bash

# Run all of the configurations of interest for this project.
# Should be called from the project root.

if [ "$#" -ne 1 ]; then
        echo "Illegal number of parameters. Must specify output directory."
fi

# Uncomment the second line to turn on dry-run mode
DRY_RUN=   # Full simulation
# DRY_RUN=-N # Compile and generate collateral, but don't simulate
#DRY_RUN=-n # Complete dry run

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
PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"
PREFETCHERS+=" -S copycat:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true"
PREFETCHERS+=" -S grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_global_reward=true"
PREFETCHERS+=" -S cc_grw:L2C.prefetcher=bandit_power7,def.d_ucb_use_copycat=true,def.d_ucb_use_global_reward=true"
PREFETCHERS+=" -S prior_ex:L2C.prefetcher=bandit_power7,def.d_ucb_priority_exploration=true"
PREFETCHERS+=" -S one_explorer:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=1"
PREFETCHERS+=" -S two_explorers:L2C.prefetcher=bandit_power7,def.d_ucb_limit_explorers=2"
PREFETCHERS+=" -S hysteresis_0.05:L2C.prefetcher=bandit_power7,def.d_ucb_hysteresis=0.05" # TODO: would it be better to just decrease the exploration bonus?
# PREFETCHERS+=" -S marden:L2C.prefetcher=marden,def.marden_epsilon=0.1,def.marden_decay=0.999,def.power7_explore_epoch=1000"
# PREFETCHERS+=" -S jiang:L2C.prefetcher=jiang,def.jiang_thresh=0.1"
# PREFETCHERS+=" -S unreasonably_perfect:L2C.prefetcher=no,L2C.unrealistic_perfection=true"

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


# Original scaling configurations: attempts to maintain approximately the same bandwidth per core as we scale
#CONF_1CORE=" -P num_cores=1  -P LLC.sets=2048  -P LLC.max_tag_check=4   -P LLC.max_fill=4   -P LLC.mshr_size=32   -P physical_memory.data_rate=1200 -P physical_memory.channels=1"
#CONF_2CORE=" -P num_cores=2  -P LLC.sets=4096  -P LLC.max_tag_check=8   -P LLC.max_fill=8   -P LLC.mshr_size=64   -P physical_memory.data_rate=2400 -P physical_memory.channels=1"
#CONF_4CORE=" -P num_cores=4  -P LLC.sets=8192  -P LLC.max_tag_check=16  -P LLC.max_fill=16  -P LLC.mshr_size=128  -P physical_memory.data_rate=4800 -P physical_memory.channels=1"
#CONF_8CORE=" -P num_cores=8  -P LLC.sets=16384 -P LLC.max_tag_check=32  -P LLC.max_fill=32  -P LLC.mshr_size=256  -P physical_memory.data_rate=4800 -P physical_memory.channels=2"
#CONF_16CORE="-P num_cores=16 -P LLC.sets=32768 -P LLC.max_tag_check=64  -P LLC.max_fill=64  -P LLC.mshr_size=512  -P physical_memory.data_rate=4800 -P physical_memory.channels=4"
#CONF_32CORE="-P num_cores=32 -P LLC.sets=65536 -P LLC.max_tag_check=128 -P LLC.max_fill=128 -P LLC.mshr_size=1024 -P physical_memory.data_rate=4800 -P physical_memory.channels=8"


# Constrained scaling at constant frequency
# This is because changing the data_rate also affects the latency of an uncontentious system
# CONF_1CORE=" -P num_cores=1  -P LLC.sets=2048  -P LLC.max_tag_check=2  -P LLC.max_fill=2  -P LLC.mshr_size=16  -P physical_memory.data_rate=4400 -P physical_memory.channels=1"
# CONF_2CORE=" -P num_cores=2  -P LLC.sets=4096  -P LLC.max_tag_check=4  -P LLC.max_fill=4  -P LLC.mshr_size=32  -P physical_memory.data_rate=4400 -P physical_memory.channels=1"
# CONF_4CORE=" -P num_cores=4  -P LLC.sets=8192  -P LLC.max_tag_check=8  -P LLC.max_fill=8  -P LLC.mshr_size=64  -P physical_memory.data_rate=4400 -P physical_memory.channels=2"
# CONF_8CORE=" -P num_cores=8  -P LLC.sets=16384 -P LLC.max_tag_check=16 -P LLC.max_fill=16 -P LLC.mshr_size=128 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_16CORE="-P num_cores=16 -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_32CORE="-P num_cores=32 -P LLC.sets=65536 -P LLC.max_tag_check=64 -P LLC.max_fill=64 -P LLC.mshr_size=512 -P physical_memory.data_rate=4400 -P physical_memory.channels=8"

# A more bandwidth-constained version of the above
# CONF_1CORE=" -P num_cores=1  -P LLC.sets=2048  -P LLC.max_tag_check=2  -P LLC.max_fill=2  -P LLC.mshr_size=16  -P physical_memory.data_rate=4400 -P physical_memory.channels=1"
# CONF_2CORE=" -P num_cores=2  -P LLC.sets=4096  -P LLC.max_tag_check=4  -P LLC.max_fill=4  -P LLC.mshr_size=32  -P physical_memory.data_rate=4400 -P physical_memory.channels=1"
# CONF_4CORE=" -P num_cores=4  -P LLC.sets=8192  -P LLC.max_tag_check=8  -P LLC.max_fill=8  -P LLC.mshr_size=64  -P physical_memory.data_rate=4400 -P physical_memory.channels=1"
# CONF_8CORE=" -P num_cores=8  -P LLC.sets=16384 -P LLC.max_tag_check=16 -P LLC.max_fill=16 -P LLC.mshr_size=128 -P physical_memory.data_rate=4400 -P physical_memory.channels=2"
# CONF_16CORE="-P num_cores=16 -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=2"
# CONF_32CORE="-P num_cores=32 -P LLC.sets=65536 -P LLC.max_tag_check=64 -P LLC.max_fill=64 -P LLC.mshr_size=512 -P physical_memory.data_rate=4400 -P physical_memory.channels=2"

# Scaling the number of cores, but keeping the rest of the system the same to simulate
# a single system, but where only some of the cores are active.
# CONF_1CORE=" -P num_cores=1  -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_2CORE=" -P num_cores=2  -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_4CORE=" -P num_cores=4  -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_8CORE=" -P num_cores=8  -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"
# CONF_16CORE="-P num_cores=16 -P LLC.sets=32768 -P LLC.max_tag_check=32 -P LLC.max_fill=32 -P LLC.mshr_size=256 -P physical_memory.data_rate=4400 -P physical_memory.channels=4"

# A more bandwidth-constained version of the above, single-system core scaling
# L2C_CONFIG=" -P L2C.sets=2048  -P L2C.ways=16"
# LLC_CONFIG=" -P LLC.sets=65536 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=2 -P LLC.mshr_size=512 -P LLC.rq_size=128 -P LLC.wq_size=128 -P LLC.pq_size=128"
# MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=4"
# CONF_1CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
# CONF_2CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
# CONF_4CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
# CONF_8CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"
# CONF_16CORE="$L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16"
# CONF_32CORE="$L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32"

# Calibrated using a four-core system and scaled appropriately
# 'L1D.mshr_size': 16, 'L2C.sets': 2048, 'L2C.ways': 16, 'L2C.mshr_size': 16, 'LLC.sets': 65536, 'LLC.ways': 12, 'LLC.max_tag_check': 6, 'LLC.max_fill': 6, 'LLC.mshr_size': 120, 'LLC.rq_size': 16, 'LLC.wq_size': 16, 'LLC.pq_size': 16, 'LLC.latency': 100, 'physical_memory.data_rate': 3200, 'physical_memory.channels': 2, 'num_cores': 4, 'L2C.prefetcher': 'bandit_power7', 'def.d_ucb_use_copycat': True
# L2C_CONFIG=" -P L2C.sets=2048  -P L2C.ways=16 -P L2C.mshr_size=16"
# LLC_CONFIG=" -P LLC.sets=65536 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=6 -P LLC.mshr_size=960 -P LLC.rq_size=128 -P LLC.wq_size=128 -P LLC.pq_size=128 -P LLC.latency=100"
# MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=4"
# CONF_1CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
# CONF_2CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
# CONF_4CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
# CONF_8CORE=" $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"
# CONF_16CORE="$L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16"
# CONF_32CORE="$L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32"

# With some further tuning (10/07/24)
# L1D_CONFIG=" -P L1D.sets=64    -P L1D.ways=12 -P L1D.mshr_size=16"
# L2C_CONFIG=" -P L2C.sets=2048  -P L2C.ways=16 -P L2C.mshr_size=20"
# LLC_CONFIG=" -P LLC.sets=65536 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=6 -P LLC.mshr_size=960 -P LLC.rq_size=128 -P LLC.wq_size=128 -P LLC.pq_size=128 -P LLC.latency=100"
# MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=4"
# CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
# CONF_2CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
# CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
# CONF_8CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"
# CONF_16CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16"
# CONF_32CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32"

# Dropping L2 size and L1 size (10/08/24)
L1D_CONFIG=" -P L1D.sets=64    -P L1D.ways=8  -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=1024  -P L2C.ways=16 -P L2C.mshr_size=20"
LLC_CONFIG=" -P LLC.sets=65536 -P LLC.ways=12 -P LLC.max_tag_check=6 -P LLC.max_fill=6 -P LLC.mshr_size=960 -P LLC.rq_size=128 -P LLC.wq_size=128 -P LLC.pq_size=128 -P LLC.latency=100"
MEM_CONFIG=" -P physical_memory.data_rate=3200 -P physical_memory.channels=4"
CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=1"
CONF_2CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=2"
CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=4"
CONF_8CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=8"
CONF_16CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=16"
CONF_32CORE="$L1D_CONFIG $L2C_CONFIG $LLC_CONFIG $MEM_CONFIG -P num_cores=32"

#### Run all of the homogeneous workloads ####

# 80M instructions will take a while on the larger core counts, but it's necessary to
# allow the prefetchers to warm up sufficiently.
# 
# Becuase the bandit prefetcher uses IPC as its learning reward, we cannot enable the
# warmup mode, since it will skew IPC by e.g. enabling perfect branch prediction.
WARMUP=0
INSTRS=100000000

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

# 20M instructions only for the slowest trace.
WARMUP=0
INSTRS=60000000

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

