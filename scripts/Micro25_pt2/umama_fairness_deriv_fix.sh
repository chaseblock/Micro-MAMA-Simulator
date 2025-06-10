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
#DRY_RUN=-n # Complete dry run

OUTPUT_DIR=$1

# Uncomment the second line to enable nice-user mode for condor
NICE_USER=
#NICE_USER=--nice-user # Take a low-priority slot on the condor cluster

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

PARAM_SCAN=""
PARAM_SCAN+=" -P def.hmean_deriv_fix=true"
PARAM_SCAN+=" -P def.conditional_global_threshold=0.4,0.5,0.6,0.7,0.8,0.9,1"

# This will be called later as a macro
# Append additional argument to the call
run_sim() {
        python scripts/runsims.py -d $OUTPUT_DIR -w $WARMUP -i $INSTRS --name $NAME --config $BASE_CONFIG --condor $NICE_USER $PREFETCHERS $PARAM_SCAN $DRY_RUN "$@"
}

# Default value turns the simulation off
CONF_1CORE=" -n"
CONF_2CORE=" -n"
CONF_4CORE=" -n"
CONF_8CORE=" -n"

# Calibrated for a maximum of 4 or 8 core system
L1D_CONFIG=" -P L1D.sets=64   -P L1D.ways=8  -P L1D.mshr_size=16"
L2C_CONFIG=" -P L2C.sets=1024 -P L2C.ways=12 -P L2C.mshr_size=40 -P L2C.max_tag_check=3 -P L2C.max_fill=3"
LLC_CONFIG=" -P LLC.sets=8192 -P LLC.ways=10 -P LLC.max_tag_check=12 -P LLC.max_fill=12 -P LLC.mshr_size=120 -P LLC.rq_size=32 -P LLC.wq_size=32 -P LLC.pq_size=32 -P LLC.latency=100"
MEM_CONFIG=" -P physical_memory.data_rate=2400 -P physical_memory.channels=1 -P physical_memory.tRP=18 -P physical_memory.tRCD=18 -P physical_memory.tCAS=18 -P physical_memory.tRAS=38"

CONF_2CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG -P num_cores=2"
CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG -P num_cores=4"
CONF_8CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG -P num_cores=8"

#### Single core measurements ####
WARMUP=1000000
INSTRS=250000000

# All the traces that we have

#### Run all of the heterogeneous workloads ####

source $SCRIPT_DIR/ns_fairness_params.sh

# The prefetchers that we want to evaluate
#PREFETCHERS=$NS_PARAMS_8C
#NAME=het.8.2400_1.100S
#run_sim -t tlists/sensitivity_scans/hetmix_1S_8C.tlist $CONF_8CORE $MEM_CONFIG

# The prefetchers that we want to evaluate
#PREFETCHERS=$NS_PARAMS_4C
PREFETCHERS=$NS_PARAMS
NAME=het.4.2400_1.100S
run_sim -t tlists/sensitivity_scans/hetmix_1S_4C.tlist $CONF_4CORE $MEM_CONFIG

# The prefetchers that we want to evaluate
#PREFETCHERS=$NS_PARAMS_2C
#NAME=het.2.2400_1.100S
#run_sim -t tlists/sensitivity_scans/hetmix_1S_2C.tlist $CONF_2CORE $MEM_CONFIG

