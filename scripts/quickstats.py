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

    config_geomean_ipcs = {}
    config_counts = {}

    for folder in args.folder:

        for filename in [x for x in os.listdir(folder) if x.endswith(".out")]:

            split_filename = filename.split(":")
            config_string = split_filename[0]

            if config_string not in config_geomean_ipcs:
                config_geomean_ipcs[config_string] = 1
                config_counts[config_string] = 0

            with open(f"{folder}/{filename}") as f:

                for line in f:
                    if m := stats_at_completion_regex.match(line):
                        m = m.groupdict()

                        config_geomean_ipcs[config_string] *= float(m["ipc"])
                        config_counts[config_string] += 1

    # Convert product into geomean
    for config_string in config_geomean_ipcs:
        config_geomean_ipcs[config_string] = config_geomean_ipcs[config_string] ** (
            1 / config_counts[config_string]
        )
    
    config_name_len = max([len(c) for c in config_geomean_ipcs])

    print('Config'.ljust(config_name_len+1), 'IPC')
    for config in reversed(sorted(config_geomean_ipcs, key=lambda k: config_geomean_ipcs[k])):
        print(f'{config:<{config_name_len}}  {config_geomean_ipcs[config]:>5.4f}')
