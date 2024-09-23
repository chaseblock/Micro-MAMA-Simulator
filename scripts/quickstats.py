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

    return parser.parse_args()


if __name__ == "__main__":

    args = get_args()

    stats_at_completion_regex = re.compile(
        r"Simulation complete "
        r"CPU (?P<cpu>[0-9]+) "
        r"instructions: (?P<intrs>[0-9]+) "
        r"cycles: (?P<cycles>[0-9]+) "
        r"cumulative IPC: (?P<ipc>[0-9\.]+) "
        r"\(Simulation time: (?P<hr>[0-9]+) hr (?P<min>[0-9]+) min (?P<sec>[0-9]+) sec\)"
    )

    found_workloads = set()
    config_geomean_ipcs = {}

    for folder in args.folder:

        for filename in [x for x in os.listdir(folder) if x.endswith(".out")]:

            split_filename = filename.split(":")
            config_string = split_filename[0]
            workload = split_filename[1].removesuffix(".out")

            found_workloads.add(workload)

            if config_string not in config_geomean_ipcs:
                config_geomean_ipcs[config_string] = {}

            config_geomean_ipcs[config_string][workload] = 1
            workload_cores = 0

            with open(f"{folder}/{filename}") as f:

                for line in f:
                    if m := stats_at_completion_regex.match(line):
                        m = m.groupdict()

                        config_geomean_ipcs[config_string][workload] *= float(m["ipc"])
                        workload_cores += 1

            if workload_cores > 0:
                config_geomean_ipcs[config_string][workload] = config_geomean_ipcs[
                    config_string
                ][workload] ** (1 / workload_cores)
            else:
                del config_geomean_ipcs[config_string][workload]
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

    final_geomeans = {}
    # Compute the average for each configuration across workloads
    for config in config_geomean_ipcs:
        final_geomeans[config] = 1

        num_workloads = 0
        for workload in found_workloads:
            if workload in config_geomean_ipcs[config]:
                final_geomeans[config] *= config_geomean_ipcs[config][workload]
                num_workloads += 1

        final_geomeans[config] = final_geomeans[config] ** (1 / num_workloads)

    config_name_len = max([len(c) for c in final_geomeans])

    print("Config".ljust(config_name_len + 1), "IPC")
    for config in reversed(sorted(final_geomeans, key=lambda k: final_geomeans[k])):
        print(f"{config:<{config_name_len}}  {final_geomeans[config]:>5.4f}")
