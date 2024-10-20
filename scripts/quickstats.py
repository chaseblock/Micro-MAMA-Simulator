# Get some quick stats on a set of simulations
# Intended for sensitivity studies, etc.

import argparse
import re
import os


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
        "--normalize-to-exp",
        type=str,
        help="Suffix of the config to normalize to",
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
        "--normalize-var",
        action="store_true",
        help="Normalize the variance/standard deviation"
    )

    return parser.parse_args()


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

    config_regex = re.compile(
        r"(?P<time>[0-9]+),(?P<config>[0-9]+);\s\[.*\]\s(?P<ipc>[0-9\.]+)"
    )

    found_workloads = set()
    config_geomean_ipcs = {}
    config_amean_ipcs = {}
    config_hmean_ipcs = {}
    variances = {}

    for folder in args.folder:

        for filename in [x for x in os.listdir(folder) if x.endswith(".out")]:

            split_filename = filename.split(":")
            config_string = split_filename[0]
            workload = split_filename[1].removesuffix(".out")

            found_workloads.add(workload)

            if config_string not in config_geomean_ipcs:
                config_geomean_ipcs[config_string] = {}
                config_amean_ipcs[config_string] = {}
                config_hmean_ipcs[config_string] = {}
                variances[config_string] = {}

            config_geomean_ipcs[config_string][workload] = 1
            config_amean_ipcs[config_string][workload] = 0
            config_hmean_ipcs[config_string][workload] = 0
            workload_cores = 0

            running_ipcs = {}
            running_ipc_idx = None

            with open(f"{folder}/{filename}") as f:

                for line in f:
                    if m := stats_at_completion_regex.match(line):
                        m = m.groupdict()

                        config_geomean_ipcs[config_string][workload] *= float(m["ipc"])
                        config_amean_ipcs[config_string][workload] += float(m["ipc"])
                        config_hmean_ipcs[config_string][workload] += 1 / float(
                            m["ipc"]
                        )
                        workload_cores += 1

                    if m := config_regex.match(line):
                        m = m.groupdict()

                        if running_ipc_idx is None:
                            running_ipc_idx = len(running_ipcs)
                            running_ipcs[running_ipc_idx] = []

                        running_ipcs[running_ipc_idx].append(float(m["ipc"]))

                    else:
                        running_ipc_idx = None

            if workload_cores > 0:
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

                    avg_variance = sum(corewise_vars) / len(corewise_vars)

                    variances[config_string][workload] = avg_variance

                    if args.normalize_var:
                        variances[config_string][workload] /= config_amean_ipcs[config_string][workload]

                else:
                    variances[config_string][workload] = 0

            else:
                del config_geomean_ipcs[config_string][workload]
                del config_amean_ipcs[config_string][workload]
                del config_hmean_ipcs[config_string][workload]
                print(f"!WARNING! empty results file at {filename}")

    # Determine which workloads to include
    if args.match_workloads:
        common_workloads = {
            w
            for w in config_geomean_ipcs[next(iter(config_geomean_ipcs))]
            if all(w in config_geomean_ipcs[config] for config in config_geomean_ipcs)
        }
        found_workloads = common_workloads

        print(f"{len(found_workloads)} Common workloads: {found_workloads}")
        print()

    return (
        found_workloads,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
    )


def print_agg_results():

    (
        found_workloads,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
    ) = get_workload_stats()

    final_geomeans = {}
    final_ameans = {}
    final_hmeans = {}
    standard_devs = {}
    # Compute the average for each configuration across workloads
    for config in config_geomean_ipcs:
        final_geomeans[config] = 1
        final_ameans[config] = 0
        final_hmeans[config] = 0
        standard_devs[config] = 0

        num_workloads = 0
        for workload in found_workloads:
            if workload in config_geomean_ipcs[config]:
                final_geomeans[config] *= config_geomean_ipcs[config][workload]
                final_ameans[config] += config_amean_ipcs[config][workload]
                final_hmeans[config] += 1 / config_hmean_ipcs[config][workload]
                standard_devs[config] += variances[config][workload] ** (1 / 2)
                num_workloads += 1

        final_geomeans[config] = final_geomeans[config] ** (1 / num_workloads)
        final_ameans[config] = final_ameans[config] / num_workloads
        final_hmeans[config] = num_workloads / final_hmeans[config]
        standard_devs[config] = standard_devs[config] / num_workloads

    if args.normalize_to_exp:
        normalized_geomeans = {}
        normalized_ameans = {}
        normalized_hmeans = {}
        for config in final_geomeans:
            num_hyphens_in_norm = args.normalize_to_exp.count("-")
            exp_name = "-".join(
                config.split("-")[: -(num_hyphens_in_norm + 1)]
                + [args.normalize_to_exp]
            )
            normalized_geomeans[config] = (
                final_geomeans[config] / final_geomeans[exp_name]
            )
            normalized_ameans[config] = final_ameans[config] / final_ameans[exp_name]
            normalized_hmeans[config] = final_hmeans[config] / final_hmeans[exp_name]

        final_geomeans = normalized_geomeans
        final_ameans = normalized_ameans
        final_hmeans = normalized_hmeans

    config_name_len = max([len(c) for c in final_geomeans])

    print(
        "Config".ljust(config_name_len + 1),
        "IPC Geo. Mean",
        "  IPC Arith. Mean",
        "  IPC Harm. Mean",
        "  Std. Deviation",
    )
    for config in reversed(sorted(final_geomeans, key=lambda k: standard_devs[k] if args.sort_by_var else final_geomeans[k])):
        print(
            f"{config:<{config_name_len}}  {final_geomeans[config]:>13.4f}  {final_ameans[config]:>16.4f}  {final_hmeans[config]:>15.4f}  {standard_devs[config]:>15.4f}"
        )


def print_workload_results():

    (
        found_workloads,
        config_geomean_ipcs,
        config_amean_ipcs,
        config_hmean_ipcs,
        variances,
    ) = get_workload_stats()

    if args.normalize_to_exp:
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

                num_hyphens_in_norm = args.normalize_to_exp.count("-")
                exp_name = "-".join(
                    c.split("-")[: -(num_hyphens_in_norm + 1)] + [args.normalize_to_exp]
                )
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
    for config in reversed(sorted(geomean_ipcs, key=lambda k: standard_devs[k] if args.sort_by_var else geomean_ipcs[k])):
        print(
            f"{config:<{config_name_len}}  {geomean_ipcs[config]:>13.4f}  {amean_ipcs[config]:>16.4f}  {hmean_ipcs[config]:>15.4f}  {standard_devs[config]:>15.4f}"
        )


if __name__ == "__main__":

    args = get_args()

    if args.by_workload:
        print_workload_results()
    else:
        print_agg_results()
