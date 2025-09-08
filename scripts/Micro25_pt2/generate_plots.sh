#!/bin/bash

set -e

MICRO_SCRIPT_DIR=$( cd -- "$( dirname -- "${BASH_SOURCE[0]}" )" &> /dev/null && pwd )
SCRIPT_DIR=$MICRO_SCRIPT_DIR/..
PROJ_DIR=$SCRIPT_DIR/..
SIM_DIR=$PROJ_DIR/sims/Micro25
RESULTS_DIR=$PROJ_DIR/generated_results

############################################
### Locations of all of the result files ###
############################################

# Single-core
BL_1C_1866_1=$SIM_DIR/singlecore_baselines/homo.1.1866_1-2025-03-25-213635/outputs
BL_1C_1866_2=$SIM_DIR/singlecore_baselines/homo.1.1866_2-2025-03-25-213713/outputs
BL_1C_2400_1=$SIM_DIR/singlecore_baselines/homo.1.2400_1-2025-03-25-213456/outputs
BL_1C_2400_2=$SIM_DIR/singlecore_baselines/homo.1.2400_2-2025-03-25-213558/outputs

UM_1C_1866_1=$SIM_DIR/singlecore_umama/homo.1.1866_1-2025-04-01-164734/outputs
UM_1C_1866_2=$SIM_DIR/singlecore_umama/homo.1.1866_2-2025-04-01-164934/outputs
UM_1C_2400_1=$SIM_DIR/singlecore_umama/homo.1.2400_1-2025-04-01-164334/outputs
UM_1C_2400_2=$SIM_DIR/singlecore_umama/homo.1.2400_2-2025-04-01-164534/outputs

# Two-core
BL_2C_100S_1866_1=$SIM_DIR/baselines_bandwidth_2c/het.2.1866_1.100S-2025-03-26-071801/outputs
BL_2C_100S_1866_2=$SIM_DIR/baselines_bandwidth_2c/het.2.1866_2.100S-2025-03-26-071919/outputs
BL_2C_100S_2400_1=$SIM_DIR/baselines_sensitivity_2c/het.2.2400_1.100S-2025-03-26-091200/outputs
BL_2C_50S_2400_1=$SIM_DIR/baselines_sensitivity_2c/het.2.2400_1.50S-2025-03-26-091516/outputs
BL_2C_0S_2400_1=$SIM_DIR/baselines_sensitivity_2c/het.2.2400_1.0S-2025-03-26-091830/outputs
BL_2C_100S_2400_2=$SIM_DIR/baselines_bandwidth_2c/het.2.2400_2.100S-2025-03-26-071643/outputs

UM_2C_100S_1866_1=$SIM_DIR/umama_bandwidth_2c/het.2.1866_1.100S-2025-04-01-191834/outputs
UM_2C_100S_1866_2=$SIM_DIR/umama_bandwidth_2c/het.2.1866_2.100S-2025-04-01-191958/outputs
UM_2C_100S_2400_1=$SIM_DIR/umama_sensitivity_2c/het.2.2400_1.100S-2025-04-02-070853/outputs
UM_2C_50S_2400_1=$SIM_DIR/umama_sensitivity_2c/het.2.2400_1.50S-2025-04-02-070929/outputs
UM_2C_0S_2400_1=$SIM_DIR/umama_sensitivity_2c/het.2.2400_1.0S-2025-04-02-071035/outputs
UM_2C_100S_2400_2=$SIM_DIR/umama_bandwidth_2c/het.2.2400_2.100S-2025-04-01-191637/outputs

# Four-core
BL_4C_100S_1866_1=$SIM_DIR/htc_sims/baselines_bandwidth_4c/het.4.1866_1.100S-2025-03-28-232415/outputs
BL_4C_100S_1866_2=$SIM_DIR/htc_sims/baselines_bandwidth_4c/het.4.1866_2.100S-2025-03-28-232535/outputs
BL_4C_100S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.100S-2025-06-15-170433/outputs
BL_4C_50S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.50S-2025-06-15-170523/outputs
BL_4C_0S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.0S-2025-06-15-170616/outputs
#BL_4C_100S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.100S-2025-03-26-105821/outputs
#BL_4C_50S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.50S-2025-03-26-110140/outputs
#BL_4C_0S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.0S-2025-03-26-110456/outputs
BL_4C_100S_2400_2=$SIM_DIR/htc_sims/baselines_bandwidth_4c/het.4.2400_2.100S-2025-03-28-232255/outputs

UM_4C_100S_1866_1=$SIM_DIR/fourcore_bandwidth_umama/het.4.1866_1.100S-2025-04-02-102047/outputs
UM_4C_100S_1866_2=$SIM_DIR/fourcore_bandwidth_umama/het.4.1866_2.100S-2025-04-02-102108/outputs
UM_4C_100S_2400_1=$SIM_DIR/fourcore_sensitivity_umama_backup_cloudlab/het.4.2400_1.100S-2025-04-02-100131/outputs
UM_4C_50S_2400_1=$SIM_DIR/fourcore_sensitivity_umama_backup_cloudlab/het.4.2400_1.50S-2025-04-02-100553/outputs
UM_4C_0S_2400_1=$SIM_DIR/fourcore_sensitivity_umama_backup_cloudlab/het.4.2400_1.0S-2025-04-02-100625/outputs
UM_4C_100S_2400_2=$SIM_DIR/fourcore_bandwidth_umama/het.4.2400_2.100S-2025-04-02-102022/outputs

# Eight-core
BL_8C_100S_1866_1=$SIM_DIR/htc_sims/baselines_bandwidth_8c/het.8.1866_1.100S-2025-03-25-153422/outputs
BL_8C_100S_1866_2=$SIM_DIR/htc_sims/baselines_bandwidth_8c/het.8.1866_2.100S-2025-03-25-153544/outputs
BL_8C_100S_2400_1=$SIM_DIR/eightcore_sensitivity_baselines/het.8.2400_1.100S-2025-03-25-152041/outputs
BL_8C_50S_2400_1=$SIM_DIR/eightcore_sensitivity_baselines/het.8.2400_1.50S-2025-03-25-152135/outputs
BL_8C_0S_2400_1=$SIM_DIR/eightcore_sensitivity_baselines/het.8.2400_1.0S-2025-03-25-152228/outputs
BL_8C_100S_2400_2=$SIM_DIR/htc_sims/baselines_bandwidth_8c/het.8.2400_2.100S-2025-03-25-153259/outputs

UM_8C_100S_1866_1=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.1866_1.100S-2025-04-01-160726/outputs
UM_8C_100S_1866_2=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.1866_2.100S-2025-04-01-160808/outputs
UM_8C_100S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.100S-2025-04-01-160130/outputs
UM_8C_50S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.50S-2025-04-01-160144/outputs
UM_8C_0S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.0S-2025-04-01-160157/outputs
UM_8C_100S_2400_2=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.2400_2.100S-2025-04-01-160645/outputs

# Throttling experiments
BL_4C_THROTTLE=$SIM_DIR/baselines_throttling_4c/het.4.2400_1.100S-2025-04-01-172012/outputs
BL_8C_THROTTLE=$SIM_DIR/htc_sims_throttle/baselines_throttling_8c/het.8.2400_1.100S-2025-04-01-173648/outputs

UM_4C_THROTTLE_CONTROL="$SIM_DIR/umama_throttle_control_4c/het.4.2400_1.100S-2025-04-05-211031/outputs"
UM_8C_THROTTLE_CONTROL="$SIM_DIR/umama_throttle_control_8c/het.8.2400_1.100S-2025-04-05-211002/outputs"

UM_4C_THROTTLE="$SIM_DIR/umama_throttling_4c/het.4.2400_1.100S-2025-04-05-202105/outputs"
UM_8C_THROTTLE="$SIM_DIR/umama_throttling_8c/het.8.2400_1.100S-2025-04-05-201749/outputs"

UM_4C_THROTTLE_NOGRW="$SIM_DIR/htc_sims_throttle/umama_throttling_nogrw_4c/het.4.2400_1.100S-2025-04-05-212054/outputs"
UM_8C_THROTTLE_NOGRW="$SIM_DIR/htc_sims_throttle/umama_throttling_nogrw_8c/het.8.2400_1.100S-2025-04-05-211951/outputs"

UM_4C_THROTTLE_LOCALCTX="$SIM_DIR/umama_throttle_control_localctxt/het.4.2400_1.100S-2025-04-08-224406/outputs"
UM_8C_THROTTLE_LOCALCTX="$SIM_DIR/umama_throttle_control_localctxt/het.8.2400_1.100S-2025-04-08-224001/outputs"

BL_4C_THROTTLE_NO="$SIM_DIR/throttling_no_4c/het.4.2400_1.100S-2025-04-07-121443/outputs"
BL_8C_THROTTLE_NO="$SIM_DIR/throttling_no_8c/het.8.2400_1.100S-2025-04-07-121321/outputs"

UM_4C_THROTTLE_LCTX_NOGRW_20STEP="$SIM_DIR/htc_sims_throttle/umama_throttle_control_4c_no-grw-on-throttle_20step/het.4.2400_1.100S-2025-04-08-232427/outputs"
UM_8C_THROTTLE_LCTX_NOGRW_20STEP="$SIM_DIR/htc_sims_throttle/umama_throttle_control_8c_no-grw-on-throttle_20step/het.8.2400_1.100S-2025-04-08-232533/outputs"

UM_4C_THROTTLE_LCTX_20STEP="$SIM_DIR/htc_sims_throttle/umama_throttle_control_4c_20step/het.4.2400_1.100S-2025-04-08-232728/outputs"
UM_8C_THROTTLE_LCTX_20STEP="$SIM_DIR/htc_sims_throttle/umama_throttle_control_8c_20step/het.8.2400_1.100S-2025-04-08-232834/outputs"

# JAV Cache Scan
UM_4C_JAV_SCAN="$SIM_DIR/jav-scan-partial/het.4-2025-04-02-073449/outputs"
UM_4C_JAV_SCAN+=" $SIM_DIR/jav-scan-partial-8/het.4-2025-04-02-105336/outputs"
UM_4C_JAV_SCAN+=" $SIM_DIR/htc_sims/jav_scan/het.4-2025-04-01-185144/outputs"
# Started late, probably not going to finish
#UM_4C_JAV_SCAN+=" $SIM_DIR/jav-scan-larger/het.4-2025-04-09-183011/outputs"

# Ablation
UM_8C_ABLATION_NO_GRW="$SIM_DIR/ablation_8c/het.8.2400_1.100S-2025-04-02-072344/outputs"
UM_8C_ABLATION_NO_JAV=" $SIM_DIR/ablation_8c/het.8.2400_1.100S-2025-04-02-071844/outputs/"

# Fairness experiments
UM_2C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.2.2400_1.100S-2025-04-03-182230/outputs"
UM_4C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.4.2400_1.100S-2025-04-03-182150/outputs"
UM_8C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.8.2400_1.100S-2025-04-03-182109/outputs"

#UM_2C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.2.2400_1.100S-2025-04-02-220709/outputs"
#UM_4C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.4.2400_1.100S-2025-04-02-220629/outputs"
#UM_8C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.8.2400_1.100S-2025-04-02-220547/outputs"

UM_4C_FAIRNESS="sims/Micro25-camera/umama-fair-derivfix/het.4.2400_1.100S-2025-08-03-082851/outputs"
UM_8C_FAIRNESS="sims/Micro25-camera/umama-fair-derivfix/het.8.2400_1.100S-2025-08-03-082838/outputs"

UM_2C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.2.2400_1.100S-2025-04-03-144858/outputs"
UM_4C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.4.2400_1.100S-2025-04-03-144838/outputs"
UM_8C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.8.2400_1.100S-2025-04-03-144817/outputs"

UM_2C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.2.2400_1.100S-2025-04-03-140005/outputs"
UM_4C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.4.2400_1.100S-2025-04-03-135944/outputs"
UM_8C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.8.2400_1.100S-2025-04-03-135924/outputs"

# Perfect heuristic
UM_4C_PERFECT="$SIM_DIR/umama_perfect_4c/het.4.2400_1.100S-2025-04-02-214424/outputs"
UM_8C_PERFECT="$SIM_DIR/umama_perfect_8c/het.8.2400_1.100S-2025-04-02-214242/outputs"
UM_4C_PERFECT_BETTERWEIGHT="$SIM_DIR/umama_perfect_4c_betterweight/het.4.2400_1.100S-2025-04-04-104708/outputs"
UM_8C_PERFECT_BETTERWEIGHT="$SIM_DIR/umama_perfect_8c_betterweight/het.8.2400_1.100S-2025-04-04-104518/outputs"

# GRW
# These use the gmean
GRW_4C_100S_2400_1="$SIM_DIR/grw_4c/het.4.2400_1.100S-2025-04-02-122646/outputs"
GRW_8C_100S_2400_1="$SIM_DIR/grw_8c/het.8.2400_1.100S-2025-04-02-122613/outputs"

UM_GRW_4C="$SIM_DIR/umama_allgrw_4c/het.4.2400_1.100S-2025-04-06-215522/outputs"
UM_GRW_8C="$SIM_DIR/umama_allgrw_8c/het.8.2400_1.100S-2025-04-06-215451/outputs"

PARETO_SCAN_MIX="$SIM_DIR/pareto_scan/het.4.2400_1.100S.mixed-2025-04-08-121941/outputs"
PARETO_SCAN_GMEAN="$SIM_DIR/pareto_scan/het.4.2400_1.100S.gmean-2025-04-08-122029/outputs"

# Set up results folder
mkdir -p $RESULTS_DIR

WLIST=

# Generate the wlist to use for all experiments.
# Comment out the next few lines if you do not
# want to use a common wlist.
#python $SCRIPT_DIR/collect_stats.py                     \
#        -o $RESULTS_DIR/wlist_tmp.csv                   \
#        --restrict-single-core $PROJ_DIR/sensitive      \
#        $BL_1C_2400_1 $UM_1C_2400_1                     \
#        $BL_4C_100S_2400_1 $UM_4C_100S_2400_1           \
#        $BL_8C_100S_2400_1 $UM_8C_100S_2400_1           \
#        -F $UM_8C_ABLATION_NO_GRW no_grw                \
#        -F $UM_8C_ABLATION_NO_JAV no_jav                \
#        -F $UM_8C_PERFECT profiled                      \
#        -F $BL_1C_1866_1 1866_1                         \
#        -F $UM_1C_1866_1 1866_1                         \
#        -F $BL_4C_100S_1866_1 1866_1                    \
#        -F $UM_4C_100S_1866_1 1866_1                    \
#        -F $BL_8C_100S_1866_1 1866_1                    \
#        -F $UM_8C_100S_1866_1 1866_1                    \
#        -F $BL_1C_1866_2 1866_2                         \
#        -F $UM_1C_1866_2 1866_2                         \
#        -F $BL_4C_100S_1866_2 1866_2                    \
#        -F $UM_4C_100S_1866_2 1866_2                    \
#        -F $BL_8C_100S_1866_2 1866_2                    \
#        -F $UM_8C_100S_1866_2 1866_2                    \
#        -F $BL_1C_2400_2 2400_2                         \
#        -F $UM_1C_2400_2 2400_2                         \
#        -F $BL_4C_100S_2400_2 2400_2                    \
#        -F $UM_4C_100S_2400_2 2400_2                    \
#        -F $BL_8C_100S_2400_2 2400_2                    \
#        -F $UM_8C_100S_2400_2 2400_2                    \
#        -F $UM_4C_FAIRNESS fair                         \
#        -F $UM_8C_FAIRNESS fair                         \
#        --gen-wlist
#mv wlist "$RESULTS_DIR/wlist"

WLIST="--use-wlist $RESULTS_DIR/wlist"


## Process all of the (1,2,4,8)-core workloads @ 2400/1 for all possible sensitivities
#python $SCRIPT_DIR/collect_stats.py             \
#        -o $RESULTS_DIR/100S_2400_1.csv         \
#        $WLIST                                  \
#        --restrict-single-core $PROJ_DIR/sensitive      \
#        $BL_1C_2400_1 $UM_1C_2400_1             \
#        $BL_4C_100S_2400_1 $UM_4C_100S_2400_1   \
#        $BL_8C_100S_2400_1 $UM_8C_100S_2400_1
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_2400_1.csv --out $RESULTS_DIR/100S_2400_1 \
#        --dont-plot-no
#
##python $SCRIPT_DIR/collect_stats.py         \
##        -o $RESULTS_DIR/50S_2400_1.csv      \
##        $BL_1C_2400_1 $UM_1C_2400_1         \
##        $BL_4C_50S_2400_1 $UM_4C_50S_2400_1 \
##        $BL_8C_50S_2400_1 $UM_8C_50S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/50S_2400_1.csv --out $RESULTS_DIR/50S_2400_1 \
##        --dont-plot-no
##
##python $SCRIPT_DIR/collect_stats.py       \
##        -o $RESULTS_DIR/0S_2400_1.csv     \
##        --restrict-single-core $PROJ_DIR/unsensitive \
##        $BL_1C_2400_1 $UM_1C_2400_1       \
##        $BL_4C_0S_2400_1 $UM_4C_0S_2400_1 \
##        $BL_8C_0S_2400_1 $UM_8C_0S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/0S_2400_1.csv --out $RESULTS_DIR/0S_2400_1 \
##        --dont-plot-no
#
## Process the workloads at each of the other bandwidth settings, only for 100% sensitive mixes
#python $SCRIPT_DIR/collect_stats.py           \
#        -o $RESULTS_DIR/100S_1866_1.csv       \
#        $WLIST                                \
#        --restrict-single-core $PROJ_DIR/sensitive \
#        $BL_1C_1866_1 $UM_1C_1866_1           \
#        $BL_4C_100S_1866_1 $UM_4C_100S_1866_1 \
#        $BL_8C_100S_1866_1 $UM_8C_100S_1866_1
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_1866_1.csv --out $RESULTS_DIR/100S_1866_1 \
#        --dont-plot-no
#
#python $SCRIPT_DIR/collect_stats.py           \
#        -o $RESULTS_DIR/100S_1866_2.csv       \
#        $WLIST                                \
#        --restrict-single-core $PROJ_DIR/sensitive \
#        $BL_1C_1866_2 $UM_1C_1866_2           \
#        $BL_4C_100S_1866_2 $UM_4C_100S_1866_2 \
#        $BL_8C_100S_1866_2 $UM_8C_100S_1866_2
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_1866_2.csv --out $RESULTS_DIR/100S_1866_2 \
#        --dont-plot-no
#
#python $SCRIPT_DIR/collect_stats.py           \
#        -o $RESULTS_DIR/100S_2400_2.csv       \
#        $WLIST                                \
#        --restrict-single-core $PROJ_DIR/sensitive \
#        $BL_1C_2400_2 $UM_1C_2400_2           \
#        $BL_4C_100S_2400_2 $UM_4C_100S_2400_2 \
#        $BL_8C_100S_2400_2 $UM_8C_100S_2400_2
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_2400_2.csv --out $RESULTS_DIR/100S_2400_2 \
#        --dont-plot-no
#
### Process the throttling data
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttling.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE throttle     \
##        -F $UM_8C_THROTTLE throttle     \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttling.csv --out $RESULTS_DIR/throttling \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_control.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE_CONTROL throttle_control \
##        -F $UM_8C_THROTTLE_CONTROL throttle_control \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_control.csv --out $RESULTS_DIR/throttle_control \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_nogrw.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE_NOGRW throttle_nogrw \
##        -F $UM_8C_THROTTLE_NOGRW throttle_nogrw \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_nogrw.csv --out $RESULTS_DIR/throttle_nogrw \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_localctx.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE_LOCALCTX throttle_localctx \
##        -F $UM_8C_THROTTLE_LOCALCTX throttle_localctx \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_localctx.csv --out $RESULTS_DIR/throttle_localctx \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_no.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $BL_4C_THROTTLE_NO throttle  \
##        -F $BL_8C_THROTTLE_NO throttle  \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_no.csv --out $RESULTS_DIR/throttle_no \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_20step.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE_LCTX_20STEP throttle_20step  \
##        -F $UM_8C_THROTTLE_LCTX_20STEP throttle_20step  \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_20step.csv --out $RESULTS_DIR/throttle_20step \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/throttle_20step_nogrw.csv  \
##        -x scooby_throttle              \
##        -F $BL_4C_THROTTLE throttle     \
##        -F $BL_8C_THROTTLE throttle     \
##        -F $UM_4C_THROTTLE_LCTX_NOGRW_20STEP throttle_20step_nogrw  \
##        -F $UM_8C_THROTTLE_LCTX_NOGRW_20STEP throttle_20step_nogrw  \
##        $BL_1C_2400_1 $UM_1C_2400_1     \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttle_20step_nogrw.csv --out $RESULTS_DIR/throttle_20step_nogrw \
##        --plot-all --dont-plot-no -v
#
## Process the JAV cache scan
#python $SCRIPT_DIR/collect_stats.py     \
#        -o $RESULTS_DIR/jav_scan.csv    \
#        $WLIST                          \
#        $BL_1C_2400_1                   \
#        $BL_4C_100S_2400_1              \
#        $UM_4C_JAV_SCAN
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/jav_scan.csv --out $RESULTS_DIR/jav_scan --full-config
#
## Process the ablation data
#python $SCRIPT_DIR/collect_stats.py      \
#        -o $RESULTS_DIR/ablation.csv     \
#        $WLIST                           \
#        -x ip_stride                     \
#        -x scooby                        \
#        -x bingo                         \
#        -F $UM_8C_ABLATION_NO_GRW no_grw \
#        -F $UM_8C_ABLATION_NO_JAV no_jav \
#        -F $UM_8C_PERFECT profiled       \
#        $UM_8C_100S_2400_1               \
#        $BL_1C_2400_1                    \
#        $BL_8C_100S_2400_1
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/ablation.csv --out $RESULTS_DIR/ablation \
#        --dont-plot-no --coreconfig-to-plot 8

# Process the fairness data
python $SCRIPT_DIR/collect_stats.py     \
        -x ip_stride                    \
        -o $RESULTS_DIR/fairness.csv    \
        $WLIST                          \
        -F $UM_4C_FAIRNESS fair         \
        -F $UM_8C_FAIRNESS fair         \
        $BL_1C_2400_1                   \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness.csv --out $RESULTS_DIR/fairness \
        --coreconfig-to-plot 4 8

##python $SCRIPT_DIR/collect_stats.py     \
##        -x ip_stride                    \
##        -o $RESULTS_DIR/fairness_base.csv    \
##        -F $UM_4C_FAIRNESS_BASE fair_base         \
##        -F $UM_8C_FAIRNESS_BASE fair_base         \
##        $BL_1C_2400_1                   \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_base.csv --out $RESULTS_DIR/fairness_base \
##        --plot-all -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -x ip_stride                    \
##        -o $RESULTS_DIR/fairness_extragrw.csv    \
##        -F $UM_4C_FAIRNESS_EXTRAGRW fair_exgrw         \
##        -F $UM_8C_FAIRNESS_EXTRAGRW fair_exgrw         \
##        $BL_1C_2400_1                   \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_extragrw.csv --out $RESULTS_DIR/fairness_extragrw \
##        --plot-all -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -x ip_stride                    \
##        -o $RESULTS_DIR/fairness_nogrw.csv    \
##        -F $UM_4C_FAIRNESS_NOGRW fair_nogrw         \
##        -F $UM_8C_FAIRNESS_NOGRW fair_nogrw         \
##        $BL_1C_2400_1                   \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_nogrw.csv --out $RESULTS_DIR/fairness_nogrw \
##        --plot-all -v
#
## Process the perfect-heuristic data
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/perfect.csv     \
##        -F $UM_4C_PERFECT perfect       \
##        -F $UM_8C_PERFECT perfect       \
##        $BL_1C_2400_1                   \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/perfect.csv --out $RESULTS_DIR/perfect \
##        --plot-all --dont-plot-no -v
##
##python $SCRIPT_DIR/collect_stats.py     \
##        -o $RESULTS_DIR/perfect_betterweight.csv     \
##        -F $UM_4C_PERFECT_BETTERWEIGHT perfect_betterweight       \
##        -F $UM_8C_PERFECT_BETTERWEIGHT perfect_betterweight       \
##        $BL_1C_2400_1                   \
##        $BL_4C_100S_2400_1              \
##        $BL_8C_100S_2400_1              \
##        $UM_4C_100S_2400_1              \
##        $UM_8C_100S_2400_1
##python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/perfect_betterweight.csv --out $RESULTS_DIR/perfect_betterweight \
##        --plot-all --dont-plot-no -v
#
## Global-reward-only
#python $SCRIPT_DIR/collect_stats.py     \
#        -o $RESULTS_DIR/grw.csv         \
#        -F $GRW_4C_100S_2400_1 grw      \
#        -F $GRW_8C_100S_2400_1 grw      \
#        $BL_1C_2400_1                   \
#        $BL_4C_100S_2400_1              \
#        $BL_8C_100S_2400_1              \
#        $UM_4C_100S_2400_1              \
#        $UM_8C_100S_2400_1
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/grw.csv --out $RESULTS_DIR/grw \
#        --plot-all --dont-plot-no -v
#
#python $SCRIPT_DIR/collect_stats.py     \
#        -o $RESULTS_DIR/umama_allgrw.csv         \
#        $WLIST                          \
#        -F $UM_GRW_4C grw      \
#        -F $UM_GRW_8C grw      \
#        $BL_1C_2400_1                   \
#        $BL_4C_100S_2400_1              \
#        $BL_8C_100S_2400_1              \
#        $UM_4C_100S_2400_1              \
#        $UM_8C_100S_2400_1
#python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/umama_allgrw.csv --out $RESULTS_DIR/umama_allgrw \
#        --plot-all --dont-plot-no -v

python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/pareto.csv      \
        $WLIST                          \
        -F $UM_4C_FAIRNESS fair         \
        -F $PARETO_SCAN_MIX mix         \
        -F $PARETO_SCAN_GMEAN gmean     \
        $BL_1C_2400_1                   \
        $BL_4C_100S_2400_1              \
        $UM_4C_100S_2400_1              
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/pareto.csv --out $RESULTS_DIR/pareto \
        --dont-plot-no -v --plot-all --full-config

