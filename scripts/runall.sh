#!/bin/bash

# Run all of the configurations of interest for this project.
# Should be called from the project root.

if [ "$#" -ne 1 ]; then
        echo "Illegal number of parameters. Must specify output directory."
fi

# Uncomment the second line to turn on dry-run mode
DRY_RUN=   # Full simulation
#DRY_RUN=-N # Compile and generate collateral, but don't simulate
#DRY_RUN=-n # Complete dry run

OUTPUT_DIR=$1

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

WARMUP=0
INSTRS=10000000

# The prefetchers that we want to evaluate
PREFETCHERS=no,scooby,bandit_power7

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        scripts/runsims -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor -P L2C.prefetcher=$PREFETCHERS $DRY_RUN "$@"
}

# Run all of the homogeneous workloads
# TODO: should we be scaling the size of the LLC with the number of cores?
NAME=homo.1
run_sim -t tlists/homogeneous_1C.tlist  -P num_cores=1  -P LLC.sets=1024  -P physical_memory.frequency=1200 -P physical_memory.channels=1
NAME=homo.2
run_sim -t tlists/homogeneous_2C.tlist  -P num_cores=2  -P LLC.sets=2048  -P physical_memory.frequency=2400 -P physical_memory.channels=1
NAME=homo.4
run_sim -t tlists/homogeneous_4C.tlist  -P num_cores=4  -P LLC.sets=4096  -P physical_memory.frequency=4800 -P physical_memory.channels=1
NAME=homo.8
run_sim -t tlists/homogeneous_8C.tlist  -P num_cores=8  -P LLC.sets=8192  -P physical_memory.frequency=4800 -P physical_memory.channels=2
NAME=homo.16
run_sim -t tlists/homogeneous_16C.tlist -P num_cores=16 -P LLC.sets=16384 -P physical_memory.frequency=4800 -P physical_memory.channels=4
NAME=homo.32
run_sim -t tlists/homogeneous_32C.tlist -P num_cores=32 -P LLC.sets=32768 -P physical_memory.frequency=4800 -P physical_memory.channels=8

# Run all of the heterogeneous workloads
NAME=het.1
run_sim -t tlists/sensitive_hetmix_1C.tlist  -P num_cores=1  -P LLC.sets=1024  -P physical_memory.frequency=1200 -P physical_memory.channels=1
NAME=het.2
run_sim -t tlists/sensitive_hetmix_2C.tlist  -P num_cores=2  -P LLC.sets=2048  -P physical_memory.frequency=2400 -P physical_memory.channels=1
NAME=het.4
run_sim -t tlists/sensitive_hetmix_4C.tlist  -P num_cores=4  -P LLC.sets=4096  -P physical_memory.frequency=4800 -P physical_memory.channels=1
NAME=het.8
run_sim -t tlists/sensitive_hetmix_8C.tlist  -P num_cores=8  -P LLC.sets=8192  -P physical_memory.frequency=4800 -P physical_memory.channels=2
NAME=het.16
run_sim -t tlists/sensitive_hetmix_16C.tlist -P num_cores=16 -P LLC.sets=16384 -P physical_memory.frequency=4800 -P physical_memory.channels=4
NAME=het.32
run_sim -t tlists/sensitive_hetmix_32C.tlist -P num_cores=32 -P LLC.sets=32768 -P physical_memory.frequency=4800 -P physical_memory.channels=8

