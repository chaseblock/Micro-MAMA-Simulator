#!/bin/bash

# Run all of the configurations of interest for this project.
# Should be called from the project root.

if [ "$#" -ne 1 ]; then
        echo "Illegal number of parameters. Must specify output directory."
fi

# Uncomment the second line to turn on dry-run mode
DRY_RUN=   # Full simulation
# DRY_RUN=-N # Compile and generate collateral, but don't simulate
DRY_RUN=-n # Complete dry run

OUTPUT_DIR=$1

# Uncomment the second line to enable nice-user mode for condor
NICE_USER=
#NICE_USER=--nice-user # Take a low-priority slot on the condor cluster

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

# The prefetchers that we want to evaluate
PREFETCHERS=
PREFETCHERS+=" -S no:L2C.prefetcher=no"
PREFETCHERS+=" -S ip_stride:L2C.prefetcher=ip_stride"
PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"
PREFETCHERS+=" -S bingo:L2C.prefetcher=bingo"

echo $PREFETCHERS

PARAM_SCAN=""

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        python scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $NICE_USER $PREFETCHERS $PARAM_SCAN $DRY_RUN "$@"
}

# Run a batch of jobs on some machines that are connected via ssh
SSH_NUM_THREADS=32
SSH_MACHINE_LIST= # Must override
run_sim_ssh() {
        python scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG $PREFETCHERS $PARAM_SCAN --nt $SSH_NUM_THREADS $DRY_RUN "$@" --ssh $SSH_MACHINE_LIST
}

# Default value turns the simulation off
CONF_1CORE=" -n"

# Calibrated for a maximum of 4 or 8 core system
L1D_CONFIG=" -P L1D.sets=64   -P L1D.ways=8  -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=1024 -P L2C.ways=12 -P L2C.mshr_size=40 -P L2C.max_tag_check=3 -P L2C.max_fill=3"
LLC_CONFIG=" -P LLC.sets=8192 -P LLC.ways=10 -P LLC.max_tag_check=12 -P LLC.max_fill=12 -P LLC.mshr_size=120 -P LLC.rq_size=32 -P LLC.wq_size=32 -P LLC.pq_size=32 -P LLC.latency=100"

CONF_1CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG -P num_cores=1"

#### Single core measurements ####
WARMUP=1000000
INSTRS=250000000

# All the traces that we have

# These will be issued separately, but the commands are generated here to be copied from the output

NAME=homo.1.2400_1
MEM_CONFIG=" -P physical_memory.data_rate=2400 -P physical_memory.channels=1 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"
run_sim -t tlists/homogeneous_1C.tlist  $CONF_1CORE $MEM_CONFIG

PREFETCHERS=
PREFETCHERS+=" -S no:L2C.prefetcher=no"
PREFETCHERS+=" -S scooby:L2C.prefetcher=scooby"
PREFETCHERS+=" -S bandit:L2C.prefetcher=bandit_power7"

NAME=homo.1.2400_2
MEM_CONFIG=" -P physical_memory.data_rate=2400 -P physical_memory.channels=2 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"
run_sim -t tlists/homogeneous_1C.tlist  $CONF_1CORE $MEM_CONFIG

NAME=homo.1.1866_1
MEM_CONFIG=" -P physical_memory.data_rate=1866 -P physical_memory.channels=1 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"
run_sim -t tlists/homogeneous_1C.tlist  $CONF_1CORE $MEM_CONFIG

NAME=homo.1.1866_2
MEM_CONFIG=" -P physical_memory.data_rate=1866 -P physical_memory.channels=2 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"
run_sim -t tlists/homogeneous_1C.tlist  $CONF_1CORE $MEM_CONFIG