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
BL_4C_100S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.100S-2025-03-26-105821/outputs
BL_4C_50S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.50S-2025-03-26-110140/outputs
BL_4C_0S_2400_1=$SIM_DIR/htc_sims/baselines_sensitivity_4c/het.4.2400_1.0S-2025-03-26-110456/outputs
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
BL_8C_100S_2400_2=$SIM_DIR/htc_sims/baselines_bandwidth_8c/het.8.1866_2.100S-2025-03-25-153544/outputs

UM_8C_100S_1866_1=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.1866_1.100S-2025-04-01-160726/outputs
UM_8C_100S_1866_2=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.1866_2.100S-2025-04-01-160808/outputs
UM_8C_100S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.100S-2025-04-01-160130/outputs
UM_8C_50S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.50S-2025-04-01-160144/outputs
UM_8C_0S_2400_1=$SIM_DIR/umama_sensitivity_8c/het.8.2400_1.0S-2025-04-01-160157/outputs
UM_8C_100S_2400_2=$SIM_DIR/htc_sims/umama_bandwidth_8c/het.8.2400_2.100S-2025-04-01-160645/outputs

# Throttling experiments
BL_4C_THROTTLE=$SIM_DIR/baselines_throttling_4c/het.4.2400_1.100S-2025-04-01-172012/outputs
BL_8C_THROTTLE=$SIM_DIR/htc_sims_throttle/baselines_throttling_8c/het.8.2400_1.100S-2025-04-01-173648/outputs

# JAV Cache Scan
UM_4C_JAV_SCAN="$SIM_DIR/jav-scan-partial/het.4-2025-04-02-073449/outputs"
UM_4C_JAV_SCAN+=" $SIM_DIR/jav-scan-partial-8/het.4-2025-04-02-105336/outputs"
UM_4C_JAV_SCAN+=" $SIM_DIR/htc_sims/jav_scan/het.4-2025-04-01-185144/outputs"

# Ablation
UM_8C_ABLATION_NO_GRW="$SIM_DIR/ablation_8c/het.8.2400_1.100S-2025-04-02-072344/outputs"
UM_8C_ABLATION_NO_JAV=" $SIM_DIR/ablation_8c/het.8.2400_1.100S-2025-04-02-071844/outputs/"

# Fairness experiments
UM_2C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.2.2400_1.100S-2025-04-03-182230/outputs"
UM_4C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.4.2400_1.100S-2025-04-03-182150/outputs"
UM_8C_FAIRNESS_BASE="$SIM_DIR/htc_sims/umama_fairness_base/het.8.2400_1.100S-2025-04-03-182109/outputs"

UM_2C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.2.2400_1.100S-2025-04-02-220709/outputs"
UM_4C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.4.2400_1.100S-2025-04-02-220629/outputs"
UM_8C_FAIRNESS="$SIM_DIR/htc_sims/umama_fairness/het.8.2400_1.100S-2025-04-02-220547/outputs"

UM_2C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.2.2400_1.100S-2025-04-03-144858/outputs"
UM_4C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.4.2400_1.100S-2025-04-03-144838/outputs"
UM_8C_FAIRNESS_EXTRAGRW="$SIM_DIR/umama_fairness_extragrw/het.8.2400_1.100S-2025-04-03-144817/outputs"

UM_2C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.2.2400_1.100S-2025-04-03-140005/outputs"
UM_4C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.4.2400_1.100S-2025-04-03-135944/outputs"
UM_8C_FAIRNESS_NOGRW="$SIM_DIR/umama_fairness_no_grw/het.8.2400_1.100S-2025-04-03-135924/outputs"

# Perfect heuristic
UM_4C_PERFECT="$SIM_DIR/umama_perfect_4c/het.4.2400_1.100S-2025-04-02-214424/outputs"
UM_8C_PERFECT="$SIM_DIR/umama_perfect_8c/het.8.2400_1.100S-2025-04-02-214242/outputs"
UM_4C_PERFECT_BETTERWEIGHT="$SIMDIR/umama_perfect_4c_betterweight/het.4.2400_1.100S-2025-04-04-104708/outputs"
UM_8C_PERFECT_BETTERWEIGHT="$SIMDIR/umama_perfect_8c_betterweight/het.8.2400_1.100S-2025-04-04-104518/outputs"

# Set up results folder
mkdir -p $RESULTS_DIR

# Process all of the (1,2,4,8)-core workloads @ 2400/1 for all possible sensitivities
# TODO: we should try to only collect single-core results from those used in the heterogeneous mixes
python $SCRIPT_DIR/collect_stats.py           \
        -o $RESULTS_DIR/100S_2400_1.csv       \
        $BL_1C_2400_1 $UM_1C_2400_1           \
        $BL_2C_100S_2400_1 $UM_2C_100S_2400_1 \
        $BL_4C_100S_2400_1 $UM_4C_100S_2400_1 \
        $BL_8C_100S_2400_1 $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_2400_1.csv --out $RESULTS_DIR/100S_2400_1

python $SCRIPT_DIR/collect_stats.py         \
        -o $RESULTS_DIR/50S_2400_1.csv      \
        $BL_1C_2400_1 $UM_1C_2400_1         \
        $BL_2C_50S_2400_1 $UM_2C_50S_2400_1 \
        $BL_4C_50S_2400_1 $UM_4C_50S_2400_1 \
        $BL_8C_50S_2400_1 $UM_8C_50S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/50S_2400_1.csv --out $RESULTS_DIR/50S_2400_1

python $SCRIPT_DIR/collect_stats.py       \
        -o $RESULTS_DIR/0S_2400_1.csv     \
        $BL_1C_2400_1 $UM_1C_2400_1       \
        $BL_2C_0S_2400_1 $UM_2C_0S_2400_1 \
        $BL_4C_0S_2400_1 $UM_4C_0S_2400_1 \
        $BL_8C_0S_2400_1 $UM_8C_0S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/0S_2400_1.csv --out $RESULTS_DIR/0S_2400_1

# Process the workloads at each of the other bandwidth settings, only for 100% sensitive mixes
python $SCRIPT_DIR/collect_stats.py           \
        -o $RESULTS_DIR/100S_1866_1.csv       \
        $BL_1C_1866_1 $UM_1C_1866_1           \
        $BL_2C_100S_1866_1 $UM_2C_100S_1866_1 \
        $BL_4C_100S_1866_1 $UM_4C_100S_1866_1 \
        $BL_8C_100S_1866_1 $UM_8C_100S_1866_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_1866_1.csv --out $RESULTS_DIR/100S_1866_1

python $SCRIPT_DIR/collect_stats.py           \
        -o $RESULTS_DIR/100S_1866_2.csv       \
        $BL_1C_1866_2 $UM_1C_1866_2           \
        $BL_2C_100S_1866_2 $UM_2C_100S_1866_2 \
        $BL_4C_100S_1866_2 $UM_4C_100S_1866_2 \
        $BL_8C_100S_1866_2 $UM_8C_100S_1866_2
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_1866_2.csv --out $RESULTS_DIR/100S_1866_2

python $SCRIPT_DIR/collect_stats.py           \
        -o $RESULTS_DIR/100S_2400_2.csv       \
        $BL_1C_2400_2 $UM_1C_2400_2           \
        $BL_2C_100S_2400_2 $UM_2C_100S_2400_2 \
        $BL_4C_100S_2400_2 $UM_4C_100S_2400_2 \
        $BL_8C_100S_2400_2 $UM_8C_100S_2400_2
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/100S_2400_2.csv --out $RESULTS_DIR/100S_2400_2

# Process the throttling data
# TODO
python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/throttling.csv  \
        -x scooby_throttle              \
        -F $BL_4C_THROTTLE throttle     \
        -F $BL_8C_THROTTLE throttle     \
        $BL_1C_2400_1 $UM_1C_2400_1     \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/throttling.csv --out $RESULTS_DIR/throttling \
        --plot-all --dont-plot-no -v

# Process the JAV cache scan
python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/jav_scan.csv    \
        $BL_1C_2400_1                   \
        $UM_4C_JAV_SCAN
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/jav_scan.csv --out $RESULTS_DIR/jav_scan --full-config

# Process the ablation data
python $SCRIPT_DIR/collect_stats.py      \
        -o $RESULTS_DIR/ablation.csv     \
        -F $UM_8C_ABLATION_NO_GRW no_grw \
        -F $UM_8C_ABLATION_NO_JAV no_jav \
        $UM_8C_100S_2400_1               \
        $BL_1C_2400_1                    \
        $BL_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/ablation.csv --out $RESULTS_DIR/ablation \
        --plot-all --dont-plot-no

# Process the fairness data
python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/fairness.csv    \
        -F $UM_2C_FAIRNESS fair         \
        -F $UM_4C_FAIRNESS fair         \
        -F $UM_8C_FAIRNESS fair         \
        $BL_1C_2400_1                   \
        $BL_2C_100S_2400_1              \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_2C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness.csv --out $RESULTS_DIR/fairness \
        --plot-all --dont-plot-no -v

python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/fairness_base.csv    \
        -F $UM_2C_FAIRNESS_BASE fair_base         \
        -F $UM_4C_FAIRNESS_BASE fair_base         \
        -F $UM_8C_FAIRNESS_BASE fair_base         \
        $BL_1C_2400_1                   \
        $BL_2C_100S_2400_1              \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_2C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_base.csv --out $RESULTS_DIR/fairness_base \
        --plot-all --dont-plot-no -v

python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/fairness_extragrw.csv    \
        -F $UM_2C_FAIRNESS_EXTRAGRW fair_exgrw         \
        -F $UM_4C_FAIRNESS_EXTRAGRW fair_exgrw         \
        -F $UM_8C_FAIRNESS_EXTRAGRW fair_exgrw         \
        $BL_1C_2400_1                   \
        $BL_2C_100S_2400_1              \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_2C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_extragrw.csv --out $RESULTS_DIR/fairness_extragrw \
        --plot-all --dont-plot-no -v

python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/fairness_nogrw.csv    \
        -F $UM_2C_FAIRNESS_NOGRW fair_nogrw         \
        -F $UM_4C_FAIRNESS_NOGRW fair_nogrw         \
        -F $UM_8C_FAIRNESS_NOGRW fair_nogrw         \
        $BL_1C_2400_1                   \
        $BL_2C_100S_2400_1              \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_2C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/fairness_nogrw.csv --out $RESULTS_DIR/fairness_nogrw \
        --plot-all --dont-plot-no -v

# Process the perfect-heuristic data
python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/perfect.csv     \
        -F $UM_4C_PERFECT perfect       \
        -F $UM_8C_PERFECT perfect       \
        $BL_1C_2400_1                   \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/perfect.csv --out $RESULTS_DIR/perfect \
        --plot-all --dont-plot-no -v

python $SCRIPT_DIR/collect_stats.py     \
        -o $RESULTS_DIR/perfect_betterweight.csv     \
        -F $UM_4C_PERFECT perfect_betterweight       \
        -F $UM_8C_PERFECT perfect_betterweight       \
        $BL_1C_2400_1                   \
        $BL_4C_100S_2400_1              \
        $BL_8C_100S_2400_1              \
        $UM_4C_100S_2400_1              \
        $UM_8C_100S_2400_1
python $SCRIPT_DIR/process_stats.py $RESULTS_DIR/perfect_betterweight.csv --out $RESULTS_DIR/perfect_betterweight \
        --plot-all --dont-plot-no -v

