# Get some quick stats on a set of simulations
# Intended for sensitivity studies, etc.

import argparse
import re
import os

import matplotlib
import matplotlib.pyplot as plt
import matplotlib.ticker as mtick


def get_args():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "folder", nargs="+", help="Folder containing simulation results"
    )

    parser.add_argument(
        "--match-workloads",
        "-M",
        action="store_true",
        help="Only report stats for workloads that everyone has finished",
    )

    parser.add_argument(
        "--match-length",
        "-L",
        action="store_true",
        help="Ensure IPC is reported for common trace segments",
    )

    parser.add_argument(
        "--normalize-to-exact",
        type=str,
        help="Experiment name to normalize to",
    )

    parser.add_argument(
        "--by-workload",
        action="store_true",
        help="Output stats per workload, rather than aggregating",
    )

    parser.add_argument(
        "--sort-by-var",
        action="store_true",
        help="Sort by the variance, rather than the mean",
    )

    parser.add_argument(
        "--sort-by-hmean",
        action="store_true",
        help="Sort by the hmean, rather than the geomean",
    )

    parser.add_argument(
        "--sort-by-avg",
        action="store_true",
        help="Sort by the average, rather than the geomean",
    )

    parser.add_argument(
        "--normalize-var",
        action="store_true",
        help="Normalize the variance/standard deviation",
    )

    parser.add_argument(
        "--plot-footprint",
        type=str,
        help="Sort the output (and plotted curve) by memory footprint. Expects a file containing a description of the footprint of each trace.",
    )

    parser.add_argument(
        "--quiet", action="store_true", help="Don't print warning messages"
    )

    parser.add_argument(
        "--plot-dev", action="store_true", help="Plot the standard deviation"
    )

    parser.add_argument("--log-scale", action="store_true", help="Plot in log scale")

    parser.add_argument("--plot-s-curve", type=str, help="Plot the speedup curve")

    return parser.parse_args()


trace_footprints = None


def get_trace_footprint(tracename):
    global trace_footprints
    if trace_footprints is None:
        trace_footprints = {}

        with open(args.plot_footprint, "r") as f:
            for line in f:
                line = line.split(" ")
                if len(line) != 2:
                    continue

                trace_footprints[line[0]] = int(line[1])

    if tracename in trace_footprints:
        return trace_footprints[tracename]
    else:
        print(
            f"!!!WARNING!!! trace {tracename} does not have an entry in the footprints file!"
        )
        return 0


def get_workload_stats():

    # Simulation finished CPU 1 instructions: 400000001 cycles: 213429048 cumulative IPC: 1.874 (Simulation time: 03 hr 55 min 47 sec)

    stats_at_completion_regex = re.compile(
        r"Simulation finished "
        r"CPU (?P<cpu>[0-9]+) "
        r"instructions: (?P<intrs>[0-9]+) "
        r"cycles: (?P<cycles>[0-9]+) "
        r"cumulative IPC: (?P<ipc>[0-9\.]+) "
        r"\(Simulation time: (?P<hr>[0-9]+) hr (?P<min>[0-9]+) min (?P<sec>[0-9]+) sec\)"
    )

    running_stats_regex = re.compile(
        r"Heartbeat "
        r"CPU (?P<cpu>[0-9]+) "
        r"instructions: (?P<intrs>[0-9]+) "
        r"cycles: (?P<cycles>[0-9]+) "
        r"heartbeat IPC: (?P<hipc>[0-9\.]+) "
        r"cumulative IPC: (?P<ipc>[0-9\.]+) "
        r"\(Simulation time: (?P<hr>[0-9]+) hr (?P<min>[0-9]+) min (?P<sec>[0-9]+) sec\)"
    )

    config_regex = re.compile(
        r"(?P<time>[0-9]+),(?P<config>[0-9]+);\s\[.*\]\s(?P<ipc>[0-9\.]+)"
    )

    load_stats1 = re.compile(
        r"cpu[0-9]+_L1D \(cpu(?P<cpu>[0-9]+)\) TOTAL\s+"
        r"ACCESS:\s+(?P<total>[0-9]+)\s+"
        r"HIT:\s+(?P<hit>[0-9]+)\s+"
        r"MISS:\s+(?P<miss>[0-9]+)"
    )

    load_stats2 = re.compile(
        r"cpu[0-9]+_L2C \(cpu(?P<cpu>[0-9]+)\) TOTAL\s+"
        r"ACCESS:\s+(?P<total>[0-9]+)\s+"
        r"HIT:\s+(?P<hit>[0-9]+)\s+"
        r"MISS:\s+(?P<miss>[0-9]+)"
    )

    load_stats3 = re.compile(
        r"LLC \(cpu(?P<cpu>[0-9]+)\) TOTAL\s+"
        r"ACCESS:\s+(?P<total>[0-9]+)\s+"
        r"HIT:\s+(?P<hit>[0-9]+)\s+"
        r"MISS:\s+(?P<miss>[0-9]+)"
    )

    trace_name_regex = re.compile(
        r"thread (?P<cpu>[0-9]+) <- .*/(?P<name>.*)\.champsimtrace\.xz"
    )

    found_workloads = set()
    config_core_ipcs = {}
    config_geomean_ipcs = {}
    config_amean_ipcs = {}
    config_hmean_ipcs = {}
    variances = {}
    loads = {}
    footprints = {}
    set_compositions = {}

    num_instructions = None
    if args.match_length:
        num_instructions = 999999999999999999999
        for folder in args.folder:
            for filename in [x for x in os.listdir(folder) if x.endswith(".out")]:

                print(f"{folder}/{filename}")

                found_finished_line = False
                with open(f"{folder}/{filename}") as f:
                    for line in f:
                        if m := stats_at_completion_regex.match(line):
                            found_finished_line = True
                            num_instructions = min(num_instructions, int(m["intrs"]))
                            break

                # We assume all files in the same output folder have the same simulation length
                if found_finished_line:
                    break

        multiple_of = 100000
        num_instructions = (num_instructions // multiple_of) * multiple_of

    print(f"num_instructions = {num_instructions}")

    for folder in args.folder:

        for filename in [x for x in os.listdir(folder) if x.endswith(".out")]:

            split_filename = filename.split(":")
            config_string = split_filename[0]
            workload = split_filename[1].removesuffix(".out")

            found_workloads.add(workload)

            if config_string not in config_geomean_ipcs:
                config_core_ipcs[config_string] = {}
                config_geomean_ipcs[config_string] = {}
                config_amean_ipcs[config_string] = {}
                config_hmean_ipcs[config_string] = {}
                variances[config_string] = {}
                loads[config_string] = {}
                footprints[config_string] = {}
                set_compositions[config_string] = {}

            config_core_ipcs[config_string][workload] = {}
            config_geomean_ipcs[config_string][workload] = 1
            config_amean_ipcs[config_string][workload] = 0
            config_hmean_ipcs[config_string][workload] = 0
            workload_cores = 0

            running_ipcs = {}
            running_ipc_idx = None

            loads[config_string][workload] = {}
            footprints[config_string][workload] = {}

            set_compositions[config_string][workload] = []

            with open(f"{folder}/{filename}") as f:

                for line in f:
                    if (num_instructions is None) and (
                        m := stats_at_completion_regex.match(line)
                    ):
                        m = m.groupdict()

                        config_core_ipcs[config_string][workload][int(m["cpu"])] = (
                            float(m["ipc"])
                        )
                        config_geomean_ipcs[config_string][workload] *= float(m["ipc"])
                        config_amean_ipcs[config_string][workload] += float(m["ipc"])
                        config_hmean_ipcs[config_string][workload] += 1 / float(
                            m["ipc"]
                        )
                        workload_cores += 1

                    if (num_instructions is not None) and (
                        m := running_stats_regex.match(line)
                    ):
                        m = m.groupdict()

                        instrs = (int(m["intrs"]) // multiple_of) * multiple_of

                        if instrs == num_instructions:
                            config_core_ipcs[config_string][workload][int(m["cpu"])] = (
                                float(m["ipc"])
                            )
                            config_geomean_ipcs[config_string][workload] *= float(
                                m["ipc"]
                            )
                            config_amean_ipcs[config_string][workload] += float(
                                m["ipc"]
                            )
                            config_hmean_ipcs[config_string][workload] += 1 / float(
                                m["ipc"]
                            )
                            workload_cores += 1

                    if m := load_stats1.match(line):
                        m = m.groupdict()
                        cpu = int(m["cpu"])

                        if cpu not in loads[config_string][workload]:
                            loads[config_string][workload][cpu] = {}

                        loads[config_string][workload][cpu]["l1_total"] = int(
                            m["total"]
                        )
                        loads[config_string][workload][cpu]["l1_hit"] = int(m["hit"])
                        loads[config_string][workload][cpu]["l1_miss"] = int(m["miss"])

                    if m := load_stats2.match(line):
                        m = m.groupdict()
                        cpu = int(m["cpu"])

                        if cpu not in loads[config_string][workload]:
                            loads[config_string][workload][cpu] = {}

                        loads[config_string][workload][cpu]["l2_total"] = int(
                            m["total"]
                        )
                        loads[config_string][workload][cpu]["l2_hit"] = int(m["hit"])
                        loads[config_string][workload][cpu]["l2_miss"] = int(m["miss"])

                    if m := load_stats3.match(line):
                        m = m.groupdict()
                        cpu = int(m["cpu"])

                        if cpu not in loads[config_string][workload]:
                            loads[config_string][workload][cpu] = {}

                        loads[config_string][workload][cpu]["llc_total"] = int(
                            m["total"]
                        )
                        loads[config_string][workload][cpu]["llc_hit"] = int(m["hit"])
                        loads[config_string][workload][cpu]["llc_miss"] = int(m["miss"])

                    if m := trace_name_regex.match(line):
                        m = m.groupdict()

                        set_compositions[config_string][workload].append(m["name"])

                        if args.plot_footprint:
                            footprints[config_string][workload][int(m["cpu"])] = (
                                get_trace_footprint(m["name"])
                            )

                    if m := config_regex.match(line):
                        m = m.groupdict()

                        if running_ipc_idx is None:
                            running_ipc_idx = len(running_ipcs)
                            running_ipcs[running_ipc_idx] = []

                        running_ipcs[running_ipc_idx].append(float(m["ipc"]))

                    else:
                        running_ipc_idx = None

            if workload_cores > 0 and (
                workload_cores == len(set_compositions[config_string][workload])
            ):
                config_geomean_ipcs[config_string][workload] = config_geomean_ipcs[
                    config_string
                ][workload] ** (1 / workload_cores)
                config_amean_ipcs[config_string][workload] = (
                    config_amean_ipcs[config_string][workload] / workload_cores
                )
                config_hmean_ipcs[config_string][workload] = (
                    workload_cores / config_hmean_ipcs[config_string][workload]
                )

                if len(running_ipcs) > 0:
                    corewise_avgs = {
                        idx: sum(running_ipcs[idx]) / len(running_ipcs[idx])
                        for idx in running_ipcs
                    }
                    corewise_vars = [
                        sum([(x - corewise_avgs[idx]) ** 2 for x in running_ipcs[idx]])
                        / len(running_ipcs[idx])
                        for idx in running_ipcs
                    ]

                    if args.normalize_var:
                        corewise_vars = [
                            corewise_vars[idx] / (corewise_avgs[idx] ** 2)
                            for idx in running_ipcs
                        ]

                    avg_variance = sum(corewise_vars) / len(corewise_vars)

                    variances[config_string][workload] = avg_variance

                else:
                    variances[config_string][workload] = 0

                if args.plot_footprint:
                    footprints[config_string][workload]["range"] = max(
                        footprints[config_string][workload].values()
                    ) - min(footprints[config_string][workload].values())

                    footprints[config_string][workload]["sum"] = sum(
                        footprints[config_string][workload].values()
                    )

                try:
                    loads[config_string][workload]["sum"] = {
                        k: sum(
                            [
                                loads[config_string][workload][c][k]
                                for c in loads[config_string][workload]
                            ]
                        )
                        for k in loads[config_string][workload][
                            next(iter(loads[config_string][workload]))
                        ]
                    }
                except:
                    pass  # TODO

            else:
                del config_geomean_ipcs[config_string][workload]
                del config_amean_ipcs[config_string][workload]
                del config_hmean_ipcs[config_string][workload]
                if not args.quiet:
                    print(f"!WARNING! empty results file at {filename}")

    # Throw out any empty configurations
    empty_configs = []
    for config in config_geomean_ipcs:
        if len(config_geomean_ipcs[config]) == 0:
            empty_configs.append(config)

    for config in empty_configs:
        del config_geomean_ipcs[config]
        del config_amean_ipcs[config]
        del config_hmean_ipcs[config]

    # Determine which workloads to include
    if args.match_workloads:
        common_workloads = {
            w
            for w in config_geomean_ipcs[next(iter(config_geomean_ipcs))]
            if all(w in config_geomean_ipcs[config] for config in config_geomean_ipcs)
        }
        found_workloads = common_workloads

        print(f"{len(found_workloads)} Common workloads: {list(sorted(found_workloads))}")
        print()

    return (
        found_workloads,
        config_core_ipcs,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
        loads,
        footprints,
        set_compositions,
    )


def print_s_curves(stats):

    (
        found_workloads,
        config_core_ipcs,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
        loads,
        footprints,
        set_compositions,
    ) = stats

    # ipcs_to_use = config_geomean_ipcs
    # ipcs_to_use = config_amean_ipcs
    ipcs_to_use = config_hmean_ipcs

    normalized_ipcs = []
    devs = []
    sorted_stats = []
    workload_traces = {}
    for workload in ipcs_to_use[args.plot_s_curve]:
        if workload in ipcs_to_use[args.normalize_to_exact]:
            normalized_ipcs.append(
                ipcs_to_use[args.plot_s_curve][workload]
                / ipcs_to_use[args.normalize_to_exact][workload]
                - 1
            )

            # Normalize variance to IPC
            devs.append(variances[args.plot_s_curve][workload] ** (1 / 2))

            workload_traces[workload] = [
                name.replace("parsec_2.1.", "")
                .replace(".length_250M", "")
                .replace("ligra_", "")
                .replace(".gcc_6.3.0_O3", "")
                .replace("-lj.ungraph", "")
                for name in set_compositions[args.plot_s_curve][workload]
            ]

            if args.plot_footprint:
                # sorted_stats.append(
                #     sum(
                #         footprints[args.plot_s_curve][workload][c]
                #         for c in footprints[args.plot_s_curve][workload]
                #         if c != "sum"
                #     )
                # )

                try:
                    # sorted_stats.append(
                    #     sum(
                    #         loads[args.plot_s_curve][workload][c]['l2_miss']
                    #         for c in loads[args.plot_s_curve][workload]
                    #         if c != "sum"
                    #     )
                    # )

                    # Seems to work reasonably well
                    # stat = max(
                    #             loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload][c]['l2_miss']
                    #             for c in loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload]
                    #             if c != "sum"
                    #         ) / (100000000 / 1000)

                    # if stat < 40:
                    #     raise Exception

                    stat = sum(
                                loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload][c]['l2_miss']
                                for c in loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload]
                                if c != "sum"
                            ) / (4 * 100000000 / 1000)
                    # if stat < 12:
                    #     raise Exception

                    # stat = (1 / sum(
                    #             1 / loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload][c]['l2_miss']
                    #             for c in loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload]
                    #             if c != "sum"
                    #         )) / (4 * 100000000 / 1000)

                    # if stat <= 0.001:
                    #     raise Exception

                    # stat = min(
                    #             loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload][c]['l2_miss']
                    #             for c in loads["het.4-64-8-16-1024-12-40-3-3-8192-10-12-12-120-32-32-32-100-2400-1-4-no"][workload]
                    #             if c != "sum"
                    #         ) / (100000000 / 1000)

                    # if stat <= 0:
                    #     raise Exception

                    sorted_stats.append(stat)
                except:
                    normalized_ipcs.pop(-1)
                    devs.pop(-1)
                    workload_traces.pop(workload)
            else:
                sorted_stats.append(0)

    normalized_ipcs, devs, sorted_stats = list(
        zip(*sorted(zip(normalized_ipcs, devs, sorted_stats)))
    )

    cap_negatives = False

    if args.log_scale:
        normalized_ipcs = [ipc + 1 for ipc in normalized_ipcs]

    # Take the means of the speedups
    gmean = 1
    amean = 0
    for ipc in normalized_ipcs:
        if cap_negatives and ipc < 0:
            ipc = 0

        gmean *= ipc + 1
        amean += ipc
    gmean = gmean ** (1 / len(normalized_ipcs)) - 1
    amean = amean / len(normalized_ipcs)

    plt.axhline(y=0, color="k")
    plt.axhline(y=amean, color="r", linestyle="dashed", label="amean")
    plt.stem(
        [", ".join(workload_traces[k]) for k in workload_traces],
        normalized_ipcs,
        "ko",
        basefmt="k",
        bottom=1 if args.log_scale else 0,
    )
    plt.xticks(rotation=60, fontsize=4, ha="right")

    text_location = (
        (
            1,
            amean + (max(normalized_ipcs) - min(normalized_ipcs)) / 100,
            "left",
            "baseline",
        )
        if (args.log_scale and amean >= 1) or (not args.log_scale and amean >= 0)
        else (
            len(normalized_ipcs) - 1,
            amean - (max(normalized_ipcs) - min(normalized_ipcs)) / 100,
            "right",
            "top",
        )
    )
    if args.log_scale:
        plt.gca().set_yscale("log")
    else:
        plt.gca().yaxis.set_major_formatter(mtick.PercentFormatter(1.0))
    plt.grid(True)
    plt.ylabel("Speedup (%)")
    plt.xlabel("Workload Index")
    # plt.tight_layout()
    plt.gcf().set_size_inches(18.5, 10.5)
    plt.gcf().subplots_adjust(bottom=0.4)

    plt.text(
        text_location[0],
        text_location[1],
        f"average={amean:5.4}" if args.log_scale else f"average={amean*100:4.2f}%",
        rotation=0,
        horizontalalignment=text_location[2],
        verticalalignment=text_location[3],
    )

    # Plot the stats
    if args.plot_footprint:
        ax2 = plt.twinx()
        ax2.plot(sorted_stats)
        ax2.set_yscale("log")
        ax2.set_ylabel("Stat of Choice")
    elif args.plot_dev:
        ax2 = plt.twinx()
        ax2.plot(devs)
        ax2.set_ylabel("Standard Deviation")

    shortnames = [
        name.split("-")[-1] for name in [args.plot_s_curve, args.normalize_to_exact]
    ]
    shortnames = [name if name != "naive_ducb2" else "μMama" for name in shortnames]

    # plt.title(f"Speedups of {shortnames[0]} over {shortnames[1]}")
    plt.savefig("s_curve.pdf")


def print_agg_results(stats):

    (
        found_workloads,
        config_core_ipcs,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
        loads,
        footprints,
        set_compositions,
    ) = stats

    if args.normalize_to_exact and not args.match_workloads:
        print("Cannot normalize when not matching workloads!")
        exit(1)

    # Define the averaging function
    avg_method = (0, lambda x, y: x + y, lambda x, n: x / n)  # amean
    # avg_method = (1, lambda x, y: x * y, lambda x, n: x ** (1 / n)) # gmean

    final_geomeans = {}
    final_ameans = {}
    final_hmeans = {}
    standard_devs = {}
    # Compute the average for each configuration across workloads
    for config in config_geomean_ipcs:
        final_geomeans[config] = avg_method[0]
        final_ameans[config] = avg_method[0]
        final_hmeans[config] = avg_method[0]
        standard_devs[config] = avg_method[0]

        exp_name = args.normalize_to_exact

        num_workloads = 0
        for workload in found_workloads:
            if workload in config_geomean_ipcs[config]:

                if args.normalize_to_exact:
                    final_geomeans[config] = avg_method[1](
                        final_geomeans[config],
                        config_geomean_ipcs[config][workload]
                        / config_geomean_ipcs[args.normalize_to_exact][workload],
                    )
                    final_ameans[config] = avg_method[1](
                        final_ameans[config],
                        config_amean_ipcs[config][workload]
                        / config_amean_ipcs[args.normalize_to_exact][workload],
                    )
                    final_hmeans[config] = avg_method[1](
                        final_hmeans[config],
                        config_hmean_ipcs[config][workload]
                        / config_hmean_ipcs[args.normalize_to_exact][workload],
                    )
                else:
                    final_geomeans[config] = avg_method[1](
                        final_geomeans[config], config_geomean_ipcs[config][workload]
                    )
                    final_ameans[config] = avg_method[1](
                        final_ameans[config], config_amean_ipcs[config][workload]
                    )
                    final_hmeans[config] = avg_method[1](
                        final_hmeans[config], config_hmean_ipcs[config][workload]
                    )

                standard_devs[config] = avg_method[1](
                    standard_devs[config], variances[config][workload] ** (1 / 2)
                )
                num_workloads += 1

        if num_workloads == 0:
            del final_geomeans[config]
            del final_ameans[config]
            del final_hmeans[config]
            del standard_devs[config]
            continue

        final_geomeans[config] = avg_method[2](final_geomeans[config], num_workloads)
        final_ameans[config] = avg_method[2](final_ameans[config], num_workloads)
        final_hmeans[config] = avg_method[2](final_hmeans[config], num_workloads)
        standard_devs[config] = avg_method[2](standard_devs[config], num_workloads)

    config_name_len = max([len(c) for c in final_geomeans])

    print(
        "Config".ljust(config_name_len + 1),
        "IPC Geo. Mean",
        "  IPC Arith. Mean",
        "  IPC Harm. Mean",
        "  Std. Deviation",
    )

    if args.sort_by_var:
        key = lambda k: standard_devs[k]
    elif args.sort_by_hmean:
        key = lambda k: final_hmeans[k]
    elif args.sort_by_avg:
        key = lambda k: final_ameans[k]
    else:
        key = lambda k: final_geomeans[k]

    for config in reversed(sorted(final_geomeans, key=key)):
        print(
            f"{config:<{config_name_len}}  {final_geomeans[config]:>13.4f}  {final_ameans[config]:>16.4f}  {final_hmeans[config]:>15.4f}  {standard_devs[config]:>15.4f}"
        )


def print_workload_results(stats):

    (
        found_workloads,
        config_core_ipcs,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
        loads,
        footprints,
        set_compositions,
    ) = stats

    raw_geomeans = config_geomean_ipcs
    raw_ameans = config_amean_ipcs
    raw_hmeans = config_hmean_ipcs

    if args.normalize_to_exact:
        normed_geomeans = {}
        normed_ameans = {}
        normed_hmeans = {}

        for c in config_geomean_ipcs:
            normed_geomeans[c] = {}
            normed_ameans[c] = {}
            normed_hmeans[c] = {}

            for w in config_geomean_ipcs[c]:
                if w not in found_workloads:
                    continue

                exp_name = args.normalize_to_exact

                if w not in config_geomean_ipcs[exp_name]:
                    continue

                normed_geomeans[c][w] = (
                    config_geomean_ipcs[c][w] / config_geomean_ipcs[exp_name][w]
                )
                normed_ameans[c][w] = (
                    config_amean_ipcs[c][w] / config_amean_ipcs[exp_name][w]
                )
                normed_hmeans[c][w] = (
                    config_hmean_ipcs[c][w] / config_hmean_ipcs[exp_name][w]
                )

        config_geomean_ipcs = normed_geomeans
        config_amean_ipcs = normed_ameans
        config_hmean_ipcs = normed_hmeans

    # Re-combine the config and workload names
    geomean_ipcs = {}
    amean_ipcs = {}
    hmean_ipcs = {}
    standard_devs = {}
    for c in config_geomean_ipcs:
        for w in config_geomean_ipcs[c]:
            geomean_ipcs[f"{c}:{w}"] = config_geomean_ipcs[c][w]
            amean_ipcs[f"{c}:{w}"] = config_amean_ipcs[c][w]
            hmean_ipcs[f"{c}:{w}"] = config_hmean_ipcs[c][w]
            standard_devs[f"{c}:{w}"] = variances[c][w] ** (1 / 2)

    config_name_len = max([len(w) for w in geomean_ipcs])
    print(
        "Config/Workload".ljust(config_name_len + 1),
        "IPC Geo. Mean",
        "  IPC Arith. Mean",
        "  IPC Harm. Mean",
        "  Std. Deviation",
    )

    if args.sort_by_var:
        key = lambda k: standard_devs[k]
    elif args.sort_by_hmean:
        key = lambda k: hmean_ipcs[k]
    elif args.sort_by_avg:
        key = lambda k: amean_ipcs[k]
    else:
        key = lambda k: geomean_ipcs[k]

    for config in reversed(sorted(geomean_ipcs, key=key)):
        print(
            f"{config:<{config_name_len}}  {geomean_ipcs[config]:>13.4f}  {amean_ipcs[config]:>16.4f}  {hmean_ipcs[config]:>15.4f}  {standard_devs[config]:>15.4f}"
        )


if __name__ == "__main__":

    args = get_args()

    stats = get_workload_stats()

    if args.by_workload:
        print_workload_results(stats)
    else:
        print_agg_results(stats)

    if args.plot_s_curve:
        print_s_curves(stats)
