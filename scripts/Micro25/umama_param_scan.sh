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
NICE_USER=--nice-user # Take a low-priority slot on the condor cluster

# Basic things like what to name the experiments, etc.
NAME=exp
BASE_CONFIG=champsim_config.json

SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )

# The prefetchers that we want to evaluate
source $SCRIPT_DIR/ns_params.sh
PREFETCHERS=$NS_PARAMS_4C
echo $PREFETCHERS

PARAM_SCAN=""
PARAM_SCAN+=" -P def.lsteps_per_gstep=5"
#PARAM_SCAN+=" -P def.exploration_bonus=0.01,0.02,0.05"
#PARAM_SCAN+=" -P def.arbit_exploration_bonus=0.02,0.05,0.1"
#PARAM_SCAN+=" -P def.d_ucb_gamma=0.99,0.995,0.999,0.9995"
#PARAM_SCAN+=" -P def.ns_global_gamma=0.99,0.995,0.999,0.9995"
#PARAM_SCAN+=" -P def.ns_arbit_gamma=0.99,0.995,0.999,0.9995"
#PARAM_SCAN+=" -P def.ns_global_buf_size=1,8,16,32,64,128"
#PARAM_SCAN+=" -P def.norm_is_max=false"
#PARAM_SCAN+=" -P def.conditional_global_threshold=0.4,0.5,0.6,0.7"

#PARAM_SETS=(
#        " -P def.arbit_exploration_bonus=0.02 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.995 -P def.ns_arbit_gamma=0.995 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#
#        " -P def.arbit_exploration_bonus=0.02 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.9995 -P def.ns_arbit_gamma=0.9995 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.02 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.9995 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.05 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.9995 -P def.ns_arbit_gamma=0.9995 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.9995 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.99 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.995 -P def.ns_global_buf_size=32 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.995 -P def.ns_global_buf_size=128 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.995 -P def.ns_global_buf_size=64 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.99 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.999 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#)

#PARAM_SETS=(
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.99 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.99 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.99 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.999 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.98 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.99 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.98 -P def.ns_global_gamma=0.99 -P def.ns_arbit_gamma=0.999 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.99 -P def.ns_global_gamma=0.98 -P def.ns_arbit_gamma=0.99 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.99 -P def.ns_global_gamma=0.98 -P def.ns_arbit_gamma=0.999 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.98 -P def.ns_global_gamma=0.98 -P def.ns_arbit_gamma=0.99 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.98 -P def.ns_global_gamma=0.98 -P def.ns_arbit_gamma=0.999 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#)

#PARAM_SETS=(
#        " -P def.arbit_exploration_bonus=0.1  -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.15 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.2  -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.05 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.02 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.999 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.1 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=1 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#)

#PARAM_SETS=(
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=32 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=32 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=32 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=32 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=64 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.25 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=64 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=64 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
#        " -P def.arbit_exploration_bonus=0.3 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=64 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
#)

PARAM_SETS=(
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=4 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=2 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=1 -P def.norm_is_max=false -P def.conditional_global_threshold=0.6"
)

PARAM_SETS=(
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8  -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
        " -P def.arbit_exploration_bonus=0.4 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8  -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
        " -P def.arbit_exploration_bonus=0.5 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=8  -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
        " -P def.arbit_exploration_bonus=0.6 -P def.d_ucb_gamma=0.995 -P def.ns_global_gamma=0.999 -P def.ns_arbit_gamma=0.96 -P def.ns_global_buf_size=16 -P def.norm_is_max=false -P def.conditional_global_threshold=0.65"
)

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

CONF_4CORE=" $L1D_CONFIG $L2C_CONFIG $LLC_CONFIG -P num_cores=4"

#### Single core measurements ####
WARMUP=1000000
INSTRS=250000000

# All the traces that we have

#### Run all of the heterogeneous workloads ####

for s in "${PARAM_SETS[@]}"
do
        echo $s

        NAME=het.4.2400_1.100S
        run_sim -t tlists/sensitivity_scans/hetmix_1S_4C.tlist $CONF_4CORE $MEM_CONFIG --rand-trace-seed 0 $s
done

