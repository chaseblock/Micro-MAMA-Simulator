# Takes a .csv file produced by collect_stats.py
# and processes it.

import argparse
import re
import os
import pandas as pd
from multiprocessing import Pool
import sys
import subprocess
import math
import numpy as np

import matplotlib

matplotlib.use("agg")  # Non-interactive backend prevents multiprocessing hangs
import matplotlib.pyplot as plt
import matplotlib.ticker as mtick

# plt.rcParams["font.family"] = "Times New Roman"
plt.rcParams["font.family"] = "serif"
plt.rcParams["font.size"] = 22

core_list = [1, 2, 4, 8, 16, 32]


def setup_logging(logfile):
    """
    Duplicate stdout to tee so that we can log everything going on during the build/simulation process.
    """

    tee = subprocess.Popen(["tee", logfile], stdin=subprocess.PIPE)
    # Cause tee's stdin to get a copy of our stdin/stdout (as well as that
    # of any child processes we spawn)
    os.dup2(tee.stdin.fileno(), sys.stdout.fileno())
    os.dup2(tee.stdin.fileno(), sys.stderr.fileno())


def get_args():
    parser = argparse.ArgumentParser()

    parser.add_argument("input", help="The csv file containing the simulation stats")
    parser.add_argument(
        "--out",
        "-o",
        type=str,
        help="The output location",
        required=True,
    )

    parser.add_argument(
        "--verbose-graphs",
        "-v",
        action="store_true",
        help="More verbose graphs",
    )

    parser.add_argument(
        "--full-config",
        action="store_true",
        help="Use the full config name instead of just the prefetcher name",
    )

    parser.add_argument(
        "--plot-all",
        action="store_true",
        help="Plot all prefetchers in the comparison graph",
    )

    parser.add_argument(
        "--coreconfig-to-plot",
        type=int,
        nargs="+",
        help="Plot only configs using a particular number of cores in the comparison plots",
    )

    parser.add_argument("-b", "--dont-plot-no", action="store_true")

    parser.add_argument(
        "--log-scale", action="store_true", help="Plot bars in log scale"
    )

    parser.add_argument(
        "-s", "--overlay-stat", action="append", help="Overlay a stat on the stem plots"
    )

    parser.add_argument(
        "--partition-by", nargs=2, help="Report statistics only for the portion of the set that has the highest value for a given stat. A negative percent will report the lowest values. Example: --partition-by L2C_load_miss 0.1 will report the top 10% of workloads with the highest L2C load misses.",
        metavar=("STAT", "PERCENT"),
    )

    parser.add_argument(
        "--threshold-by", nargs=2, action="append", help="Report statistics only for the portion of the set that has a value for a given stat above a threshold. A negative threshold will invert the comparison. Example: --threshold-by L2C_load_miss 1000 will report workloads with more than 1000 L2C load misses.",
        metavar=("STAT", "THRESHOLD"),
    )

    parser.add_argument(
        "--highlight-by", nargs=2, help="Highlight the top X% of workloads by a given stat. A negative percent will highlight the lowest values. Example: --highlight-by L2C_load_miss 0.1 will highlight the top 10% of workloads with the highest L2C load misses.",
        metavar=("STAT", "PERCENT"),
    )

    parser.add_argument(
        "--zero-by", nargs=2, help="Zero out the top X% of workloads by a given stat. A negative percent will zero out the lowest values. Example: --zero-by L2C_load_miss 0.1 will zero out the top 10% of workloads with the highest L2C load misses.",
        metavar=("STAT", "PERCENT"),
    )

    parser.add_argument(
        "--lots-of-stats",
        action="store_true",
        help="Compute a lot of stats, including per-core speedups and L2C hit ratios",
    )

    return parser.parse_args()


def compute_core_speedups(df):
    """
    Compute the per-core speedups over individual runs.

    Speedups are computed relative to both the no-prefetcher
    configuration and the same-prefetcher configuration.
    """

    trace_columns = [col for col in df.columns if "_trace" in col]
    num_cpus = len(trace_columns)

    for c in range(num_cpus):
        df[f"cpu{c}_speedup_over_no"] = df.apply(
            lambda r: (
                r[f"cpu{c}_ipc"]
                / (
                    df[
                        (df["cores"] == 1)
                        & (df["prefetcher"] == "no")
                        & (df[f"cpu0_trace"] == r[f"cpu{c}_trace"])
                    ]["cpu0_ipc"].iloc[0]
                )
                if not r.isna()[f"cpu{c}_ipc"]
                else None
            ),
            axis=1,
        )

        df[f"cpu{c}_L2C_hit_ratio"] = df.apply(
            lambda r: (
                r[f"cpu{c}_L2C_TOTAL_hit"] / r[f"cpu{c}_L2C_TOTAL_access"]
                if not r.isna()[f"cpu{c}_L2C_TOTAL_access"]
                and r[f"cpu{c}_L2C_TOTAL_access"] > 0
                else None
            ),
            axis=1,
        )

        df[f"cpu{c}_L1D_hit_ratio"] = df.apply(
            lambda r: (
                r[f"cpu{c}_L1D_TOTAL_hit"] / r[f"cpu{c}_L1D_TOTAL_access"]
                if not r.isna()[f"cpu{c}_L1D_TOTAL_access"]
                and r[f"cpu{c}_L1D_TOTAL_access"] > 0
                else None
            ),
            axis=1,
        )

        if not args.full_config:
            try:
                df[f"cpu{c}_speedup_over_self"] = df.apply(
                    lambda r: (
                        r[f"cpu{c}_ipc"]
                        / (
                            df[
                                (df["cores"] == 1)
                                & (df["prefetcher"] == r["prefetcher"])
                                & (df[f"cpu0_trace"] == r[f"cpu{c}_trace"])
                            ]["cpu0_ipc"].iloc[0]
                        )
                        if not r.isna()[f"cpu{c}_ipc"]
                        else None
                    ),
                    axis=1,
                )
            except:
                pass

            df[f"cpu{c}_L2C_prefetch_access_over_bandit"] = df.apply(
                lambda r: (
                    r[f"cpu{c}_L2C_PREFETCH_access"] / (x.iloc[0])
                    if not r.isna()[f"cpu{c}_L2C_PREFETCH_access"]
                    and len(
                        x := df[
                            (df["cores"] == r["cores"])
                            & (df["prefetcher"] == "bandit")
                            & (df[f"name"] == r[f"name"])
                        ][f"cpu{c}_L2C_PREFETCH_access"]
                    )
                    > 0
                    and x.iloc[0] > 0
                    else None
                ),
                axis=1,
            )

            df[f"cpu{c}_L2C_prefetch_access_over_bandit_1c"] = df.apply(
                lambda r: (
                    r[f"cpu{c}_L2C_PREFETCH_access"] / (x.iloc[0])
                    if not r.isna()[f"cpu{c}_L2C_PREFETCH_access"]
                    and len(
                        x := df[
                            (df["cores"] == 1)
                            & (df["prefetcher"] == "bandit")
                            & (df[f"cpu0_trace"] == r[f"cpu{c}_trace"])
                        ][f"cpu{c}_L2C_PREFETCH_access"]
                    )
                    > 0
                    and x.iloc[0] > 0
                    else None
                ),
                axis=1,
            )

    return df


def gmean(l, ignore_nulls=False):
    if len(l) == 0:
        return None

    prod = 1
    num_terms = 0
    for x in l:
        if ignore_nulls and (pd.isnull(x) or x is None):
            continue

        prod *= x
        num_terms += 1

    if num_terms == 0:
        return None

    return prod ** (1 / num_terms)


def amean(l, ignore_nulls=False):
    if len(l) == 0:
        return None

    l = l if not ignore_nulls else [x for x in l if not pd.isnull(x) and x is not None]

    if len(l) == 0:
        return None

    return sum(l) / len(l)


def ws_sum(l, ignore_nulls=False):
    if len(l) == 0:
        return None

    l = l if not ignore_nulls else [x for x in l if not pd.isnull(x) and x is not None]

    if len(l) == 0:
        return None

    return sum(l)


def hmean(l, ignore_nulls=False):
    if len(l) == 0:
        return None

    inverses = [
        1 / x
        for x in l
        if (
            ignore_nulls == False
            or ((x != 0) and (not pd.isnull(x)) and (x is not None))
        )
    ]

    if len(inverses) == 0:
        return None

    return len(inverses) / sum(inverses)


def unfairness(l):
    """
    Assumes l contains speedups
    """
    try:
        return max(l) / min(l)
    except:
        return 1


def compute_system_metrics(df):
    """
    Compute system-level metrics of interest.
    """

    ipc_columns = [col for col in df.columns if "_ipc" in col]
    speedup_no_columns = [col for col in df.columns if "_speedup_over_no" in col]
    speedup_self_columns = [col for col in df.columns if "_speedup_over_self" in col]

    # Means of the raw IPCs
    # df["gmean_ipc"] = df.apply(
    #     lambda r: gmean(r[ipc_columns].dropna().to_list()), axis=1
    # )
    df["amean_ipc"] = df.apply(
        lambda r: amean(r[ipc_columns].dropna().to_list()), axis=1
    )
    # df["hmean_ipc"] = df.apply(
    #     lambda r: hmean(r[ipc_columns].dropna().to_list()), axis=1
    # )

    df["amean_ipc_no"] = df.apply(
        lambda r: (
            df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                "amean_ipc"
            ].iloc[0]
            if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
            else None
        ),
        axis=1,
    )

    # Means of the speedups over no prefetcher's single core config
    try:
        df["gmean_speedup_over_no"] = df.apply(
            lambda r: gmean(r[speedup_no_columns].dropna().to_list()), axis=1
        )
        df["amean_speedup_over_no"] = df.apply(
            lambda r: amean(r[speedup_no_columns].dropna().to_list()), axis=1
        )
        df["ws_sum_speedup_over_no"] = df.apply(
            lambda r: ws_sum(r[speedup_no_columns].dropna().to_list()), axis=1
        )
        df["hmean_speedup_over_no"] = df.apply(
            lambda r: hmean(r[speedup_no_columns].dropna().to_list()), axis=1
        )
        df["speedup_unfairness_no"] = df.apply(
            lambda r: unfairness(r[speedup_no_columns].dropna().to_list()), axis=1
        )
    except:
        print(df[speedup_no_columns])
        raise

    df["ws_sum_speedup_over_no_bandit"] = df.apply(
        lambda r: (
            df[
                (df["prefetcher"] == "bandit")
                & (df["cores"] == r["cores"])
                & (df["name"] == r["name"])
            ]["ws_sum_speedup_over_no"].iloc[0]
            if len(x := df[
                (df["prefetcher"] == "bandit")
                & (df["cores"] == r["cores"])
                & (df["name"] == r["name"])
            ]) > 0
            else None
        ),
        axis=1,
    )

    # Means of the speedups over this prefetcher's single-core config
    try:
        df["gmean_speedup_over_self"] = df.apply(
            lambda r: gmean(r[speedup_self_columns].dropna().to_list()), axis=1
        )
    except:
        pass
    try:
        df["amean_speedup_over_self"] = df.apply(
            lambda r: amean(r[speedup_self_columns].dropna().to_list()), axis=1
        )
    except:
        pass
    try:
        df["hmean_speedup_over_self"] = df.apply(
            lambda r: hmean(r[speedup_self_columns].dropna().to_list()), axis=1
        )
    except:
        pass
    try:
        df["speedup_unfairness_self"] = df.apply(
            lambda r: unfairness(r[speedup_self_columns].dropna().to_list()), axis=1
        )
    except:
        pass

    # Prefetcher useful / (useful + useless) ratio per core
    for i in range(len(ipc_columns)):
        df[f"cpu{i}_L2C_puseful_pct"] = df.apply(
            lambda r: (
                r[f"cpu{i}_L2C_puseful"]
                / (r[f"cpu{i}_L2C_puseful"] + r[f"cpu{i}_L2C_puseless"])
                if r[f"cpu{i}_L2C_puseful"] + r[f"cpu{i}_L2C_puseless"] > 0
                else None
            ),
            axis=1,
        )

    df["gmean_L2C_puseful_pct"] = df.apply(
        lambda r: gmean(
            r[[f"cpu{i}_L2C_puseful_pct" for i in range(len(ipc_columns))]]
            .dropna()
            .to_list()
        ),
        axis=1,
    )

    try:
        df["amean_L2C_paccess_over_bandit"] = df.apply(
            lambda r: amean(
                r[
                    [
                        f"cpu{i}_L2C_prefetch_access_over_bandit"
                        for i in range(len(ipc_columns))
                    ]
                ]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        df["amean_L2C_paccess_over_bandit_1c"] = df.apply(
            lambda r: amean(
                r[
                    [
                        f"cpu{i}_L2C_prefetch_access_over_bandit_1c"
                        for i in range(len(ipc_columns))
                    ]
                ]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        df["num_agressive_increase"] = df.apply(
            lambda r: sum(
                r[
                    [
                        f"cpu{i}_L2C_prefetch_access_over_bandit"
                        for i in range(len(ipc_columns))
                    ]
                ].dropna()
                > 1
            ),
            axis=1,
        )
    except:
        pass

    try:
        df[f"L2C_total_paccess"] = df.apply(
            lambda r: (
                sum(
                    r[[f"cpu{i}_L2C_PREFETCH_access" for i in range(len(ipc_columns))]]
                    .dropna()
                    .to_list()
                )
            ),
            axis=1,
        )
    except:
        raise

    try:
        df[f"L2C_total_paccess_bandit"] = df.apply(
            lambda r: (
                df[
                    (df["prefetcher"] == "bandit")
                    & (df["cores"] == r["cores"])
                    & (df["name"] == r["name"])
                ][f"L2C_total_paccess"].iloc[0]
                if len(
                    x := df[
                        (df["prefetcher"] == "bandit")
                        & (df["cores"] == r["cores"])
                        & (df["name"] == r["name"])
                    ]
                ) > 0
                else None
            ),
            axis=1,
        )
    except:
        pass

    if args.lots_of_stats:

        try:
            df[f"L1D_total_access"] = df.apply(
                lambda r: (
                    sum(
                        r[[f"cpu{i}_L1D_TOTAL_access" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                ),
                axis=1,
            )
        except:
            raise

        df[f"L2C_total_access"] = df.apply(
            lambda r: (
                sum(
                    r[[f"cpu{i}_L2C_TOTAL_access" for i in range(len(ipc_columns))]]
                    .dropna()
                    .to_list()
                )
            ),
            axis=1,
        )

        df[f"L2C_total_access_no"] = df.apply(
            lambda r: (
                df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                    "L2C_total_access"
                ].iloc[0]
                if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                else None
            ),
            axis=1,
        )

        df[f"L2C_total_access_pkc"] = df.apply(
            lambda r: (
                sum(
                    [
                        x if not np.isnan(x) else 0
                        for x in [
                            1000 * r[f"cpu{i}_L2C_TOTAL_access"] / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                            for i in range(len(ipc_columns))
                        ]
                    ]
                )
            ),
            axis=1,
        )

        df[f"L2C_total_access_pkc_no"] = df.apply(
            lambda r: (
                df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                    "L2C_total_access_pkc"
                ].iloc[0]
                if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                else None
            ),
            axis=1,
        )

        df[f"L2C_total_access_pkc_variance"] = df.apply(
            lambda r: (
                pd.Series(
                    [
                            1000 * r[f"cpu{i}_L2C_TOTAL_access"]
                            / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                            for i in range(len(ipc_columns))
                    ]
                ).dropna().var()
            ),
            axis=1,
        )

        df[f"L2C_total_access_pkc_variance_no"] = df.apply(
            lambda r: (
                df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                    "L2C_total_access_pkc_variance"
                ].iloc[0]
                if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                else None
            ),
            axis=1,
        )


        try:
            df[f"L1D_total_miss"] = df.apply(
                lambda r: (
                    sum(
                        r[[f"cpu{i}_L1D_TOTAL_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                ),
                axis=1,
            )
        except:
            raise

        # Variation of L2C accesses
        try:
            df["L2C_total_access_variance"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_TOTAL_access" for i in range(len(ipc_columns))]]
                    .dropna()
                    .var()
                ),
                axis=1,
            )

            df["L2C_total_access_normed_std"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_TOTAL_access" for i in range(len(ipc_columns))]]
                    .dropna()
                    .std()
                    / (
                        sum(
                            r[[f"cpu{i}_L2C_TOTAL_access" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        if sum(
                            r[[f"cpu{i}_L2C_TOTAL_access" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        > 0
                        else 1
                    )
                ),
                axis=1,
            )

            df["L2C_total_access_normed_std_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_total_access_normed_std"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_variance"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                    .dropna()
                    .var()
                ),
                axis=1,
            )

            df["L2C_load_miss_std"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                    .dropna()
                    .std()
                ),
                axis=1,
            )

            df["L2C_load_miss_normed_std"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                    .dropna()
                    .std()
                    / (
                        sum(
                            r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        if sum(
                            r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        > 0
                        else 1
                    )
                ),
                axis=1,
            )

            df["L2C_load_miss_normed_range"] = df.apply(
                lambda r: ((
                    max(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    - min(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )) / (
                        sum(
                            r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        if sum(
                            r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                            .dropna()
                            .to_list()
                        )
                        > 0
                        else 1
                    )
                ),
                axis=1,
            )

            df["L2C_load_miss_normed_range_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_normed_range"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_total_miss"] = df.apply(
                lambda r: (
                    sum(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                ),
                axis=1,
            )

            df["L2C_load_total_miss_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_total_miss"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_normed_std_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_normed_std"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_hmean"] = df.apply(
                lambda r: (
                    hmean(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list(),
                        ignore_nulls=True,
                    )
                ),
                axis=1,
            )

            df["L2C_load_miss_gmean"] = df.apply(
                lambda r: (
                    gmean(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list(),
                        ignore_nulls=True,
                    )
                ),
                axis=1,
            )

            df["L2C_load_miss_amean"] = df.apply(
                lambda r: (
                    amean(
                        r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list(),
                        ignore_nulls=True,
                    )
                ),
                axis=1,
            )

            df["L2C_load_miss_hmean_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_hmean"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_gmean_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_gmean"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_amean_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_amean"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc"] = df.apply(
                lambda r: (
                    sum(
                        [
                            x if not np.isnan(x) else 0
                            for x in [
                                1000 * r[f"cpu{i}_L2C_LOAD_miss"] / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                                for i in range(len(ipc_columns))
                            ]
                        ]
                    )
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_misses_pkc"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_access_pkc"] = df.apply(
                lambda r: (
                    sum(
                        [
                            x if not np.isnan(x) else 0
                            for x in [
                                1000 * r[f"cpu{i}_L2C_LOAD_access"]
                                / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                                for i in range(len(ipc_columns))
                            ]
                        ]
                    )
                ),
                axis=1,
            )

            df["L2C_load_access_pkc_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_access_pkc"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc_hmean"] = df.apply(
                lambda r: (
                    hmean(
                        [
                            x if not np.isnan(x) else 0
                            for x in [
                                1000 * r[f"cpu{i}_L2C_LOAD_miss"]
                                / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                                for i in range(len(ipc_columns))
                            ]
                        ],
                        ignore_nulls=True,
                    )
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc_gmean"] = df.apply(
                lambda r: (
                    gmean(
                        [
                            x if not np.isnan(x) else 0
                            for x in [
                                1000 * r[f"cpu{i}_L2C_LOAD_miss"]
                                / (r[f"cpu{i}_instructions"] / r[f"cpu{i}_ipc"])
                                for i in range(len(ipc_columns))
                            ]
                        ],
                        ignore_nulls=True,
                    )
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc_hmean_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_misses_pkc_hmean"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_misses_pkc_gmean_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_misses_pkc_gmean"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_mean_hit_ratio"] = df.apply(
                lambda r: (
                    sum(
                        r[[f"cpu{i}_L2C_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    / len(
                        r[[f"cpu{i}_L2C_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    if len(
                        r[[f"cpu{i}_L2C_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_mean_hit_ratio_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_mean_hit_ratio"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_hit_ratio_variance"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L2C_hit_ratio" for i in range(len(ipc_columns))]]
                    .dropna()
                    .var()
                ),
                axis=1,
            )

            df["L2C_hit_ratio_variance_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_hit_ratio_variance"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L1D_mean_hit_ratio"] = df.apply(
                lambda r: (
                    sum(
                        r[[f"cpu{i}_L1D_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    / len(
                        r[[f"cpu{i}_L1D_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    if len(
                        r[[f"cpu{i}_L1D_hit_ratio" for i in range(len(ipc_columns))]]
                        .dropna()
                        .to_list()
                    )
                    > 0
                    else None
                ),
                axis=1,
            )

            df["L1D_mean_hit_ratio_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L1D_mean_hit_ratio"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["L1D_hit_ratio_variance"] = df.apply(
                lambda r: (
                    r[[f"cpu{i}_L1D_hit_ratio" for i in range(len(ipc_columns))]]
                    .dropna()
                    .var()
                ),
                axis=1,
            )

            df["L1D_hit_ratio_variance_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L1D_hit_ratio_variance"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            # df["ws_discriminator"] = df.apply(
            #     lambda r: (
            #         r["L2C_load_miss_amean_no"] * (1 - r["L2C_load_miss_normed_std_no"] * np.sqrt(r["cores"]))
            #         if r["L2C_load_miss_amean_no"] is not None
            #         and r["L2C_load_miss_normed_std_no"] is not None
            #         else None
            #     ),
            #     axis=1,
            # )

            df["ws_discriminator"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] * (1 - r["L2C_load_miss_normed_std_no"] * np.sqrt(r["cores"]))
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_normed_std_no"] is not None
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator3"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] * (1 - r["L2C_load_miss_normed_std_no"] * np.sqrt(r["cores"] - 1))
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_normed_std_no"] is not None
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator4"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] - r["L2C_load_miss_std"]
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_std"] is not None
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator5"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] - r["L2C_load_miss_std"] / 2
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_std"] is not None
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator6"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] - r["L2C_load_miss_std"] * 2
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_std"] is not None
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator7"] = df.apply(
                lambda r: (
                    r["L2C_load_miss_amean_no"] / r["L2C_load_miss_std"]
                    if r["L2C_load_miss_amean_no"] is not None
                    and r["L2C_load_miss_std"] is not None
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_deviation"] = df.apply(
                lambda r: (
                    (r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]] - r["L2C_load_miss_amean"]).abs()
                    .dropna()
                    .sum()
                    if len(r[[f"cpu{i}_L2C_LOAD_miss" for i in range(len(ipc_columns))]].dropna().to_list()) > 0
                    else None
                ),
                axis=1,
            )

            df["L2C_load_miss_deviation_no"] = df.apply(
                lambda r: (
                    df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])][
                        "L2C_load_miss_deviation"
                    ].iloc[0]
                    if len(x := df[(df["prefetcher"] == "no") & (df["cores"] == r["cores"]) & (df["name"] == r["name"])]) > 0
                    else None
                ),
                axis=1,
            )

            df["ws_discriminator2"] = df["L2C_load_miss_amean_no"] - (df["L2C_load_miss_deviation_no"] / df["cores"])

        except:
            print("Error calculating L2C total access variance")
            print(df[[f"cpu{i}_L2C_PREFETCH_access" for i in range(len(ipc_columns))]])
            raise

    try:
        df[f"L2C_total_puseful"] = df.apply(
            lambda r: (
                (
                    sum(r_useful.to_list())
                    / (sum(r_useful.to_list()) + sum(r_useless.to_list()))
                )
                if (
                    len(
                        r_useless := (
                            r[[f"cpu{i}_L2C_puseless" for i in range(len(ipc_columns))]]
                        ).dropna()
                    )
                    >= 0
                    and len(
                        r_useful := (
                            r[[f"cpu{i}_L2C_puseful" for i in range(len(ipc_columns))]]
                        ).dropna()
                    )
                    >= 0
                    and sum(r_useful.to_list()) + sum(r_useless.to_list()) > 0
                )
                else None
            ),
            axis=1,
        )
    except:
        pass

    # A bunch of calculations for assessing the accuracy of our heuristics

    try:
        for i in range(len(ipc_columns)):
            df[f"cpu{i}_nonreuse_loads"] = (
                df[f"cpu{i}_L2C_LOAD_miss"] + df[f"cpu{i}_L2C_ptimely"]
            )
            df[f"cpu{i}_nonreuse_accesses"] = (
                df[f"cpu{i}_L2C_LOAD_miss"]
                + df[f"cpu{i}_L2C_PREFETCH_miss"]
                + df[f"cpu{i}_L2C_ptimely"]
            )

        df[f"total_nonreuse_loads"] = df.apply(
            lambda r: sum(
                r[[f"cpu{i}_nonreuse_loads" for i in range(len(ipc_columns))]]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        df[f"total_nonreuse_accesses"] = df.apply(
            lambda r: sum(
                r[[f"cpu{i}_nonreuse_accesses" for i in range(len(ipc_columns))]]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        df["total_speedup_over_self"] = df.apply(
            lambda r: sum(
                r[[f"cpu{i}_speedup_over_self" for i in range(len(ipc_columns))]]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        for i in range(len(ipc_columns)):
            df[f"cpu{i}_load_nonreuse_weight"] = (
                1 - df[f"cpu{i}_nonreuse_loads"] / df["total_nonreuse_loads"]
            ) / (df["cores"] - 1)
            df[f"cpu{i}_acc_nonreuse_weight"] = (
                1 - df[f"cpu{i}_nonreuse_accesses"] / df["total_nonreuse_accesses"]
            ) / (df["cores"] - 1)

            df[f"cpu{i}_normed_speedup_over_self"] = (
                df[f"cpu{i}_speedup_over_self"] / df["total_speedup_over_self"]
            )

            df[f"cpu{i}_load_weight_diff"] = (
                df[f"cpu{i}_load_nonreuse_weight"]
                - df[f"cpu{i}_normed_speedup_over_self"]
            ).abs()
            df[f"cpu{i}_acc_weight_diff"] = (
                df[f"cpu{i}_acc_nonreuse_weight"]
                - df[f"cpu{i}_normed_speedup_over_self"]
            ).abs()

        df[f"amean_acc_weight_err"] = df.apply(
            lambda r: amean(
                r[[f"cpu{i}_acc_weight_diff" for i in range(len(ipc_columns))]]
                .dropna()
                .to_list()
            ),
            axis=1,
        )

        with open(f"{args.out}/tmp.stats", "w+") as stat_f:
            df[
                [
                    "name",
                    "prefetcher",
                    "cores",
                    "amean_speedup_over_self",
                    "total_speedup_over_self",
                    "total_nonreuse_loads",
                    "total_nonreuse_accesses",
                    "amean_acc_weight_err",
                ]
            ].to_string(stat_f)
    except:
        pass

    return df


def get_core_common_workloads(df, cores):
    """
    Get the rows corresponding to common workloads for a given core configuration.
    """

    # Select the rows with this number of cores
    df = df[df["cores"] == cores]
    if args.full_config:
        df["full_config"] = (
            df["config"].astype(str) + "-" + df["prefetcher"].astype(str)
        )
        df = df[
            df.groupby("name")["full_config"].transform("nunique")
            == df["full_config"].nunique()
        ]
        df = df.drop("full_config", axis=1)
    else:
        df = df[
            df.groupby("name")["prefetcher"].transform("nunique")
            == df["prefetcher"].nunique()
        ]

    # Print the number of common workloads
    print(f"Common workloads for {cores} cores: {len(set(df['name']))}")

    return df


stats_to_plot = [
    "amean_speedup_over_no",
    "ws_sum_speedup_over_no:Weighted Speedup",
    "hmean_speedup_over_no:Harmonic Speedup",
    "speedup_unfairness_no:Unfairness",
    "gmean_L2C_puseful_pct",
    "amean_L2C_paccess_over_bandit:# Prefetches\nNormalized to Bandit:log",
    "amean_L2C_paccess_over_bandit_1c:Normalized Number of\nPrefetches Issued Per-Core:log",
    "amean_acc_weight_err",
    "L2C_total_paccess",
    "L2C_total_puseful",
    "num_agressive_increase",
]

prefetcher_colors = {
    "no": "lightgray",
    "ip_stride": "darkgray",
    "bandit": "whitesmoke",
    # "GRW": "gray",
    "bingo": "lightgray",
    "pythia": "white",
    "GRW": "whitesmoke",
    "JAV": "gray",
    "µmama": "black",
    "µmama-profiled": "darkgray",
    "µmama-fair": "gray",
}

prefetcher_hatches = {
    "no": "",
    "ip_stride": "",
    "bandit": "",
    # "GRW": "",
    "bingo": "//",
    "pythia": "\\",
    "GRW": "x",
    "JAV": "+",
    "µmama": "",
    "µmama-profiled": "*",
    "µmama-fair": "",
}


def plot_config_stats(name, folder, df, sort_stem=False, norm_df=None):
    """
    Plot the system-level stats provided in the dataframe.
    """

    for s in stats_to_plot:
        stat = s.split(":")[0]
        label = s.split(":")[1] if ":" in s else ""
        force_log = len(s.split(":")) > 2 and s.split(":")[2] == "log"

        # Do any sorting, normalizing, etc.
        try:
            stat_df = df.set_index("name")[list(set(
                [stat]
                + (args.overlay_stat if args.overlay_stat else [])
                + ([args.highlight_by[0]] if args.highlight_by else [])
                + ([args.partition_by[0]] if args.partition_by else [])
                + ([args.zero_by[0]] if args.zero_by else [])
                + ([t[0] for t in args.threshold_by] if args.threshold_by else [])
            ))]
        except KeyError:
            continue

        if stat not in stat_df.columns or len(stat_df[stat]) == 0:
            # print(f"Skipping {stat} for {name}!", stat_df.columns)
            continue

        if norm_df is not None:
            stat_df = (
                df.set_index("name")[stat] / norm_df.set_index("name")[stat]
            ).dropna().to_frame(name=stat)

            if args.overlay_stat is not None:
                for overlay_stat in args.overlay_stat:
                    try:
                        stat_df[overlay_stat] = df.set_index("name")[overlay_stat]
                    except KeyError:
                        print(f"Skipping overlay stat {overlay_stat} for {name}-{stat}!")

            if args.highlight_by is not None:
                stat_df[args.highlight_by[0]] = df.set_index("name")[args.highlight_by[0]]

            if args.partition_by is not None:
                stat_df[args.partition_by[0]] = df.set_index("name")[args.partition_by[0]]

            if args.zero_by is not None:
                stat_df[args.zero_by[0]] = df.set_index("name")[args.zero_by[0]]

            if args.threshold_by is not None:
                stat_df[[t[0] for t in args.threshold_by]] = df.set_index("name")[[t[0] for t in args.threshold_by]]

        stat_df = stat_df.dropna()

        if stat not in stat_df.columns or len(stat_df[stat]) == 0:
            # print(f"Skipping {stat} for {name}!")
            continue

        if args.zero_by is not None:
            zero_stat = args.zero_by[0]
            zero_percent = float(args.zero_by[1])
            if zero_stat not in stat_df.columns:
                print(f"Zero stat {zero_stat} not found in dataframe!")
                continue

            # Get the top X% of the data based on the zero stat
            threshold = stat_df[zero_stat].quantile(1 - zero_percent if zero_percent > 0 else -zero_percent)
            stat_df[stat_df[zero_stat] >= threshold if zero_percent > 0 else stat_df[zero_stat] <= threshold] = 1 # TODO: not actually zero

        if args.partition_by is not None:
            partition_stat = args.partition_by[0]
            partition_percent = float(args.partition_by[1])
            if partition_stat not in stat_df.columns:
                print(f"Partition stat {partition_stat} not found in dataframe!")
                continue

            # Get the top X% of the data based on the partition stat
            threshold = stat_df[partition_stat].quantile(1 - partition_percent if partition_percent > 0 else -partition_percent)
            stat_df = stat_df[stat_df[partition_stat] >= threshold if partition_percent > 0 else stat_df[partition_stat] <= threshold]
            
        if args.threshold_by is not None:
            for threshold_stat, threshold in args.threshold_by:
                threshold = float(threshold)
                if threshold_stat not in stat_df.columns:
                    print(f"Threshold stat {threshold_stat} not found in dataframe!")
                    continue

                # Filter the data based on the threshold
                stat_df = stat_df[stat_df[threshold_stat] >= threshold if threshold > 0 else stat_df[threshold_stat] <= -threshold]

        if len(stat_df[stat]) == 0:
            print(f"Skipping {stat} for {name} due to no data after filtering!")
            continue

        if isinstance(stat_df, pd.Series):
            stat_df = stat_df.to_frame(name=stat)

        if sort_stem:
            stat_df = stat_df.sort_values(by=[stat], ascending=True)

        # Dump the stats to a csv file as well
        stat_df.to_csv(f"{folder}/{name}-{stat}.csv")

        non_highlighted = None
        highlighted = stat_df
        if args.highlight_by is not None:
            highlight_stat = args.highlight_by[0]
            highlight_percent = float(args.highlight_by[1])
            if highlight_stat not in stat_df.columns:
                print(f"Highlight stat {highlight_stat} not found in dataframe!")
                continue

            # Get the top X% of the data based on the highlight stat
            threshold = stat_df[highlight_stat].quantile(1 - highlight_percent if highlight_percent > 0 else -highlight_percent)
            
            non_highlighted = stat_df.copy()
            highlighted = stat_df.copy()
            non_highlighted[stat_df[highlight_stat] >= threshold if highlight_percent > 0 else stat_df[highlight_stat] <= threshold] = np.nan
            highlighted[stat_df[highlight_stat] < threshold if highlight_percent > 0 else stat_df[highlight_stat] > threshold] = np.nan

        # Main plot and lines
        plt.gcf().clf()
        if not args.verbose_graphs:
            try:
                ax = plt.stem(
                    list(highlighted[stat]),
                    "ko",
                    basefmt="k",
                    bottom=1 if norm_df is not None else 0,
                )
            except:
                print(highlighted)
                raise
        else:
            plt.stem(
                list(highlighted.index),
                list(highlighted[stat]),
                "ko",
                basefmt="k",
                bottom=1 if norm_df is not None else 0,
            )
            plt.xticks(fontsize=10, rotation=45, ha="right")

        if non_highlighted is not None:
            plt.stem(
                list(non_highlighted[stat]),
                "gray",
                basefmt="k",
                bottom=1 if norm_df is not None else 0,
                label="Non-highlighted",
            )

        plt.axhline(y=1 if norm_df is not None else 0, color="k")
        try:
            # mean = gmean(stat_df)  # geomean
            mean = amean(stat_df[stat])
        except Exception as e:
            raise e
        plt.axhline(y=mean, color="r", linestyle="dashed", label="avg")

        if (0.9 < min(stat_df[stat]) < 0.95) and (1.1 < max(stat_df[stat]) < 1.15):
            plt.ylim(0.9, 1.15)
        elif (0.7 < min(stat_df[stat]) < 1) and (1.2 < max(stat_df[stat]) < 1.75):
            plt.ylim(0.7, 1.65)

        if args.verbose_graphs:
            # Larger graphs if there are labels
            plt.gcf().set_size_inches(18.5, 4)
        else:
            plt.gcf().set_size_inches(8, 3)

        if norm_df is not None:
            if "speedup" in stat:
                plt.ylabel("Speedup\nOver Bandit")
            else:
                plt.ylabel("Normalized to Bandit")
        else:
            plt.ylabel(f"Geomean {label}")

        plt.xlabel("Workload Index")

        # Text for highlighting the average
        if sort_stem:
            text_location = (
                (
                    1,
                    mean + 5*(max(stat_df[stat]) - min(stat_df[stat])) / 100,
                    "left",
                    "baseline",
                )
                if (mean >= 1) or (not ("speedup" in stat) and mean >= 0)
                else (
                    len(stat_df[stat]) - 1,
                    mean - 5*(max(stat_df[stat]) - min(stat_df[stat])) / 100,
                    "right",
                    "top",
                )
            )

            if "speedup" in stat:
                text = (
                    f"+{(mean-1)*100:4.2f}%" if mean >= 1 else f"{(mean-1)*100:4.2f}%"
                )
            else:
                text = f"{mean:5.4f}"

            plt.text(
                text_location[0],
                text_location[1],
                f"average={text}",
                rotation=0,
                horizontalalignment=text_location[2],
                verticalalignment=text_location[3],
            )

        if force_log:
            plt.yscale("log")

        plt.grid(True)

        # Add the overlay stats, if any
        if args.overlay_stat is not None:
            ax = plt.gca()
            colors = ["r-", "g-", "b-", "c-", "m-"]
            for i, overlay_stat in enumerate(args.overlay_stat):
                try:
                    overlay_stat_ser = stat_df[overlay_stat]
                except KeyError:
                    print(f"Skipping overlay stat {overlay_stat} for {name}-{stat}!")
                    continue
                twinx = ax.twinx()
                twinx.spines.right.set_position(("outward", 60 * i))
                p, = twinx.plot(
                    list(overlay_stat_ser),
                    colors[i % len(colors)],
                    label=overlay_stat,
                )
                twinx.set_ylabel(overlay_stat)
                twinx.yaxis.label.set_color(p.get_color())

        plt.tight_layout()
        plt.savefig(f"{folder}/{name}-{stat}.pdf")
        plt.close()


def plot_comparisons(
    name, folder, df, separate_core_counts=False, norm_to_bandit=False
):
    """
    Plot the comparisons between the various prefetchers.
    """

    if args.coreconfig_to_plot is not None:
        df = df[df["cores"].isin(args.coreconfig_to_plot)]

    num_core_configs = df["cores"].nunique()

    df = df.rename(columns={"cores": "Active Cores"})

    stat_names = [sname for s in stats_to_plot if (sname := s.split(":")[0]) in df]

    if norm_to_bandit:
        to_skip = []
        for stat in stat_names:
            if df[stat][df["prefetcher"] == "bandit"].eq(0).any():
                to_skip.append(stat)
                print(f"Skipping {stat} for normalized {name}!")
        stat_names = [s for s in stat_names if s not in to_skip]

        df[stat_names] = df.apply(
            lambda r: (
                r[stat_names].div(
                    df[
                        (df["Active Cores"] == r["Active Cores"])
                        & (df["prefetcher"] == "bandit")
                        & (df["name"] == r["name"])
                    ][stat_names].iloc[0]
                )
            ),
            axis=1,
        )

    stat_names = [s for s in stat_names if s in df]

    for s in stats_to_plot:
        if s.split(":")[0] not in stat_names:
            print(f"Skipping {s} for {name}!")

    prefetchers = df["prefetcher"].unique()

    if args.full_config:
        means = (
            df.groupby(["Active Cores", "prefetcher", "config"])[stat_names]
            .agg(lambda l: gmean(l, ignore_nulls=True))
            .add_suffix("_gmean")
        )

        hmeans = (
            df.groupby(["Active Cores", "prefetcher", "config"])[stat_names]
            .agg(lambda l: hmean(l, ignore_nulls=True))
            .add_suffix("_hmean")
        )

        ameans = (
            df.groupby(["Active Cores", "prefetcher", "config"])[stat_names]
            .agg(lambda l: amean(l, ignore_nulls=True))
            .add_suffix("_amean")
        )
    else:
        means = (
            df.groupby(["Active Cores", "prefetcher"])[stat_names]
            .agg(lambda l: gmean(l, ignore_nulls=True))
            .add_suffix("_gmean")
        )
        hmeans = (
            df.groupby(["Active Cores", "prefetcher"])[stat_names]
            .agg(lambda l: hmean(l, ignore_nulls=True))
            .add_suffix("_hmean")
        )
        ameans = (
            df.groupby(["Active Cores", "prefetcher"])[stat_names]
            .agg(lambda l: amean(l, ignore_nulls=True))
            .add_suffix("_amean")
        )

    means = means.join(hmeans)
    means = means.join(ameans)

    print(f"Means for {name} {folder} {norm_to_bandit}: ")
    with pd.option_context(
        "display.max_rows", 100, "display.max_colwidth", None
    ):  # more options can be specified also
        print(means)
    with open(f"{args.out}/means_{name}_{norm_to_bandit}.stats", "w+") as stat_f:
        means.to_string(stat_f)
        stat_f.write("\n")
        try:
            means[
                ["ws_sum_speedup_over_no_amean", "speedup_unfairness_no_amean"]
            ].to_string(stat_f)
        except:
            pass

    if args.full_config:
        return

    for s in stats_to_plot:
        stat = s.split(":")[0] + "_amean"
        label = s.split(":")[1] if ":" in s else ""

        if stat not in means:
            continue

        # Gather stats for each prefetcher and core
        plt.gcf().clf()

        unstacked = means[stat].unstack()

        if norm_to_bandit:
            # unstacked = unstacked.div(unstacked["bandit"], axis=0) - 1
            unstacked = unstacked - 1
            unstacked = unstacked.drop(columns=["bandit"])

        if not args.plot_all:
            prefetchers_present = [
                k
                for k in prefetcher_colors.keys()
                if k in unstacked
                and (not args.dont_plot_no or k != "no" or not norm_to_bandit)
            ]
            unstacked = unstacked[prefetchers_present]

            unstacked.plot.bar(
                rot=0,
                color=prefetcher_colors,
                edgecolor="k",
                zorder=3,
            )

            hatch_list = [
                prefetcher_hatches[k]
                for k in prefetchers_present
                for _ in range(len(plt.gca().patches) // len(prefetchers_present))
            ]

            for bar, hatch in zip(
                plt.gca().patches,
                hatch_list,
            ):
                bar.set_hatch(hatch)

            for handle, hatch in zip(
                plt.gca().get_legend().legend_handles,
                [prefetcher_hatches[k] for k in prefetchers_present],
            ):
                handle.set_hatch(hatch)
        else:
            if norm_to_bandit and args.dont_plot_no:
                unstacked = unstacked.drop("no", axis=1, errors="ignore")
            unstacked.plot.bar(rot=0, edgecolor="k", zorder=3)

        if args.log_scale:
            plt.yscale("log")

        # Plot a strong horizontal line when the ylim ranges both above and below zero
        ylim = plt.gca().get_ylim()
        if ylim[0] != 0 and ylim[1] != 0 and (ylim[0] * ylim[1]) < 0:
            plt.axhline(y=0, color="k")
            plt.gcf().set_size_inches(max(6.66666, 3.33333 * num_core_configs), 7.5)
        else:
            plt.gcf().set_size_inches(max(5.33333, 2.66666 * num_core_configs), 6)

        plt.grid(True, zorder=0)

        if norm_to_bandit:
            plt.gca().yaxis.set_major_formatter(mtick.PercentFormatter(1.0))
            plt.ylabel(f"{label}\nNormalized to Bandit")
        else:
            plt.ylabel(label)

        # plt.legend(loc="center left", bbox_to_anchor=(1.0, 0.5))
        plt.tight_layout()
        if len(prefetchers) > 3:
            plt.legend(
                loc="lower center",
                ncols=max(2, num_core_configs),
                bbox_to_anchor=(0.5, 1),
            )
        lgd = plt.gca().get_legend()
        plt.savefig(
            f"{folder}/{name}-{stat}.pdf",
            bbox_extra_artists=(lgd,),
            bbox_inches="tight",
        )
        plt.close()

        unstacked.to_csv(f"{folder}/{name}-{stat}.csv")


if __name__ == "__main__":
    args = get_args()

    os.makedirs(args.out, exist_ok=True)
    setup_logging(args.out + "/log.txt")

    print("Command:", " ".join(sys.argv))

    df = pd.read_csv(args.input)
    df["prefetcher"] = df["prefetcher"].replace(
        {
            "naive_ducb2_ws": "µmama",
            "naive_ducb2_ws_fair": "µmama-fair",
            "naive_ducb2_ws_profiled": "µmama-profiled",
            "naive_ducb2_ws_no_jav": "GRW",
            "naive_ducb2_ws_no_grw": "JAV",
            "scooby": "pythia",
        }
    )

    df = compute_core_speedups(df)
    df = compute_system_metrics(df)

    # Compute the correlation between our approximation metric and the actual speedup
    for core_count in core_list:
        try:
            cconf_approx_df = pd.DataFrame(columns=["relative_speedup", "approximation"])
            cconf_df = df[(df["cores"] == core_count) & (df["prefetcher"] == "no")]
            if cconf_df.empty:
                print(f"No data for {core_count} cores, skipping correlation calculation.")
                continue
            
            for i in range(core_count):
                cconf_approx_df = pd.concat([
                        cconf_approx_df,
                        cconf_df.rename(columns={
                            f"cpu{i}_normed_speedup_over_self": "relative_speedup",
                            f"cpu{i}_load_nonreuse_weight": "approximation"
                        })[["relative_speedup", "approximation"]]
                    ],
                    ignore_index=True)

            print(cconf_approx_df)
            
            print("Correlation coefficients:")
            print(cconf_approx_df.corr())
        except Exception as e:
            print(f"Error calculating correlation for {core_count} cores.")

    # Log this processed information
    df.to_csv(args.out + "/processed.csv")

    # Restrict to common workloads for each of the core counts
    df_common = get_core_common_workloads(df, 1)
    for i in core_list[1:]:
        df_common = pd.concat(
            [df_common, get_core_common_workloads(df, i)], ignore_index=True
        )

    # Print information on what was dropped
    if args.full_config:
        df["full_config"] = (
            df["config"].astype(str) + "-" + df["prefetcher"].astype(str)
        )

    for i in core_list:
        if args.full_config:
            config_names = set(df[df["cores"] == i]["full_config"])
        else:
            config_names = set(df[df["cores"] == i]["prefetcher"])

        unique_workloads = set(df[df["cores"] == i]["name"])
        print(f"{i}-core:")
        for w in unique_workloads:
            if w not in set(df_common[df_common["cores"] == i]["name"]):
                if args.full_config:
                    workload_configs = set(df[(df["cores"] == i) & (df["name"] == w)]["full_config"])
                else:
                    workload_configs = set(df[(df["cores"] == i) & (df["name"] == w)]["prefetcher"])

                print(f"  Dropped workload {w} (not found in {config_names.difference(workload_configs)})")

    if args.full_config:
        df = df.drop("full_config", axis=1)

    df = df_common

    def prefetcher_plots(c, p):
        if args.full_config:
            config_df = df[(df["full_config"] == p) & (df["cores"] == c)]
        else:
            config_df = df[(df["prefetcher"] == p) & (df["cores"] == c)]

        plot_config_stats(f"{p}-{c}C", args.out, config_df)
        plot_config_stats(f"{p}-{c}C-sorted", args.out, config_df, True)
        plot_config_stats(
            f"{p}-{c}C-normed-to-bandit",
            args.out,
            config_df,
            True,
            norm_df=df[(df["prefetcher"] == "bandit") & (df["cores"] == c)],
        )

    # Plot the results for each prefetcher/core configuration
    if args.plot_all or not args.full_config:
        if args.full_config:
            df["full_config"] = (
                df["config"].astype(str) + "-" + df["prefetcher"].astype(str)
            )

        with Pool() as pool:
            pool.starmap(
                prefetcher_plots,
                [
                    (c, p) for c in core_list
                    for p in (
                        df["full_config"] 
                        if args.full_config 
                        else df["prefetcher"].unique()
                    )
                ],
            )

    plot_comparisons(f"comparison", args.out, df)
    plot_comparisons(f"comparison-normed", args.out, df, norm_to_bandit=True)
    plot_comparisons(f"bandit-scaling", args.out, df[df["prefetcher"] == "bandit"])
    plot_comparisons(
        f"µmama-bandit-scaling",
        args.out,
        df[(df["prefetcher"] == "bandit") | (df["prefetcher"] == "µmama")],
    )
