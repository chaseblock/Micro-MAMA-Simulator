# The quickstats script has gotten kind of hacky,
# so this is a more measured approach to summarizing
# the results of various experiments. It gathers information
# from all of the provided experiment paths and outputs
# a .csv file containing all of that info in a more
# machine-parsable format.
#
# This will only include information commonly used by all
# prefetcher configurations. In particular, it will not
# include the learning processes of the bandit prefetchers.

import argparse
import re
import os
import pandas as pd
from random import sample
import gzip
import sys

trace_name_regex = re.compile(
    r"thread (?P<cpu>[0-9]+) <- .*/(?P<name>.*)\.champsimtrace\.xz"
)

finished_stats_regex = re.compile(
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

cache_stats_regex = re.compile(
    r"(?P<cache>\S+) "
    r"\(cpu(?P<cpu>[0-9]+)\) "
    r"(?P<type>\S+)\s+"
    r"ACCESS:\s+(?P<accesses>[0-9]+) "
    r"HIT:\s+(?P<hit>[0-9]+) "
    r"MISS:\s+(?P<miss>[0-9]+)"
)

cache_lat_regex = re.compile(
    r"(?P<cache>\S+) "
    r"\(cpu(?P<cpu>[0-9]+)\) "
    r"AVERAGE MISS LATENCY: (?P<lat>[0-9\.]+) cycles"
)

prefetch_stats_regex = re.compile(
    r"(?P<cache>\S+) "
    r"\(cpu(?P<cpu>[0-9]+)\) "
    r"PREFETCH "
    r"REQUESTED:\s+(?P<reqs>[0-9]+) "
    r"ISSUED:\s+(?P<iss>[0-9]+) "
    r"USEFUL:\s+(?P<useful>[0-9]+) "
    r"USELESS:\s+(?P<useless>[0-9]+) "
    r"LATE:\s+(?P<late>[0-9]+) "
    r"TIMELY:\s+(?P<timely>[0-9]+)"
)


def get_args():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "folder",
        nargs="+",
        help="Folder(s) containing simulation results",
    )

    parser.add_argument(
        "-F",
        "--named-folder",
        nargs=2,
        action="append",
        help="Append suffixes to all experiments within the folder",
        metavar=("folder", "name")
    )

    parser.add_argument(
        "--rename-all",
        nargs=2,
        action="append",
        help="Rename all prefetchers found in the folder to something else",
        metavar=("folder", "name")
    )

    parser.add_argument(
        "-x",
        "--exclude",
        nargs=1,
        action="append",
        help="Exclude a specific prefetcher (after renaming by --named-folder)",
        metavar="prefetcher",
    )

    parser.add_argument("--out", "-o", type=str, help="Output file", required=True)

    parser.add_argument(
        "--gen-wlist",
        action="store_true",
        help="Generate a list of common workloads to use in evaluation",
    )

    parser.add_argument(
        "--use-wlist", type=str, help="Use a workload list to select the mixes"
    )

    parser.add_argument(
        "--separate-configs",
        action="store_true",
        help="Treat different configs as separate prefetchers",
    )

    parser.add_argument(
        "--restrict-single-core",
        type=str,
        metavar="listfile",
        help="Restrict the single-core workloads to a specific list",
    )

    parser.add_argument(
        "--max-insts",
        type=int,
        metavar="N",
        help="Only report IPC for the first N instructions in each workload",
    )

    parser.add_argument(
        "--match-insts",
        action="store_true",
        help="Match the number of instructions in each workload. WARNING: this requires reading each file twice!",
    )

    args = parser.parse_args()

    # assert not (args.gen_wlist and args.use_wlist)

    return args

def open_file(filename: str):
    if filename.endswith(".gz"):
        return gzip.open(filename, "rt")
    else:
        return open(filename, "r")

def first_pass(filename: str, sc_restrict_list: list, _max_insts = None) -> dict:
    """
    Read the file to determine the number of cores and the number of instructions that each core executed.

    This is only used for the --match-insts option.
    """

    instruction_counts = {}
    num_cpus = 0
    cpus_completed = 0

    split_filename = filename.split("/")[-1].split(":")
    workload = split_filename[1].removesuffix(".gz").removesuffix(".out")

    with open_file(filename) as f:
        for line in f:
            if m := trace_name_regex.match(line):
                num_cpus += 1
                instruction_counts[int(m["cpu"])] = 0
            elif m := finished_stats_regex.match(line):
                instruction_counts[int(m["cpu"])] = int(m["intrs"])
                cpus_completed += 1
                if cpus_completed == num_cpus:
                    break

    if sc_restrict_list is not None and num_cpus == 1:
        if workload not in sc_restrict_list:
            print(f"Skipping single-core workload {workload}: not in list")
            raise Exception

    return {
        "name": workload,
        "cores": num_cpus,
        "instructions": instruction_counts,
    }


def read_file(filename: str, sc_restrict_list: list, max_insts = None) -> dict:
    """
    Read from the provided file and return a dictionary of statistics
    """

    trace_names = []
    cpu_stats = {}
    cache_stats = {}
    num_cpus = 0

    split_filename = filename.split("/")[-1].split(":")
    config_string = split_filename[0]
    workload = split_filename[1].removesuffix(".gz").removesuffix(".out")

    with open_file(filename) as f:

        roi = False

        for line in f:

            if "Region of Interest Statistics" in line:
                roi = True
            elif "PREFETCHER STATS" in line:
                # Past this point is prefetcher-specific information
                break

            if m := trace_name_regex.match(line):
                trace_names.append(m["name"])
                num_cpus += 1
            elif (max_insts is None) and (m := finished_stats_regex.match(line)):
                cpu_stats[int(m["cpu"])] = {
                    "instructions": m["intrs"],
                    "cycles": m["cycles"],
                    "ipc": m["ipc"],
                }
            elif (max_insts is not None) and (m := running_stats_regex.match(line)):
                if isinstance(max_insts, dict):
                    if int(m["intrs"]) <= max_insts[num_cpus][workload][int(m["cpu"])]:
                        cpu_stats[int(m["cpu"])] = {
                            "instructions": m["intrs"],
                            "cycles": m["cycles"],
                            "ipc": m["ipc"],
                        }
                elif isinstance(max_insts, int):
                    if (int(m["intrs"]) // 100000) * 100000 == max_insts:
                        cpu_stats[int(m["cpu"])] = {
                            "instructions": m["intrs"],
                            "cycles": m["cycles"],
                            "ipc": m["ipc"],
                        }
            elif m := cache_stats_regex.match(line):
                cache_name = m["cache"].split("_")[-1]
                cache_stats[
                    "cpu" + m["cpu"] + "_" + cache_name + "_" + m["type"] + "_access"
                ] = int(m["accesses"])
                cache_stats[
                    "cpu" + m["cpu"] + "_" + cache_name + "_" + m["type"] + "_hit"
                ] = int(m["hit"])
                cache_stats[
                    "cpu" + m["cpu"] + "_" + cache_name + "_" + m["type"] + "_miss"
                ] = int(m["miss"])
            elif m := cache_lat_regex.match(line):
                cache_name = m["cache"].split("_")[-1]
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_lat"] = float(
                    m["lat"]
                )
            elif m := prefetch_stats_regex.match(line):
                cache_name = m["cache"].split("_")[-1]
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_prequest"] = int(
                    m["reqs"]
                )
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_pissue"] = int(
                    m["iss"]
                )
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_puseful"] = int(
                    m["useful"]
                )
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_puseless"] = int(
                    m["useless"]
                )
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_plate"] = int(
                    m["late"]
                )
                cache_stats["cpu" + m["cpu"] + "_" + cache_name + "_ptimely"] = int(
                    m["timely"]
                )

    if num_cpus == 0 or num_cpus != len(cpu_stats):
        print(f"!!!WARNING!!! Incomplete file @ {filename}")
        raise Exception

    if sc_restrict_list is not None and num_cpus == 1:
        if workload not in sc_restrict_list:
            print(f"Skipping single-core workload {workload}: not in list")
            raise Exception

    prefetcher_name = config_string.split("-")[-1]
    if args.separate_configs:
        if prefetcher_name != "no" and prefetcher_name != "bandit":
            prefetcher_name = config_string

    rc = {
        "config": "-".join(config_string.split("-")[:-1]),
        "prefetcher": prefetcher_name,
        "name": workload,
        "cores": num_cpus,
    }

    rc.update({f"cpu{i}_trace": trace_names[i] for i in range(len(trace_names))})
    rc.update({f"cpu{i}_{k}": cpu_stats[i][k] for i in cpu_stats for k in cpu_stats[i]})
    rc.update(cache_stats)

    return rc


def gather_results(dirs: list[str], named_dirs: list[tuple[str,str]], rename_list: list[tuple[str,str]], pass1: bool = False, max_insts = None) -> pd.DataFrame:
    """
    Gather information from all workloads in the provided folders,
    then put them all into a dataframe object.

    max_insts is either an int or a dictionary mapping specific workloads/cores to instruction counts.
    """

    if args.restrict_single_core is not None:
        with open(args.restrict_single_core, "r") as f:
            sc_restrict_list = []
            for line in f:
                sc_restrict_list.append(line.strip())
    else:
        sc_restrict_list = None

    workload_stats = []

    read_function = first_pass if pass1 else read_file

    for folder in dirs:
        for filename in [x for x in os.listdir(folder) if (x.endswith(".out") or x.endswith(".out.gz"))]:
            try:
                workload_stats.append(read_function(folder + "/" + filename, sc_restrict_list, max_insts))
            except Exception as e:
                print(f"Skipping file {filename}. Error below:")
                print(e)
                pass

    for folder, name in named_dirs:
        for filename in [x for x in os.listdir(folder) if (x.endswith(".out") or x.endswith(".out.gz"))]:
            try:
                rc = read_function(folder + "/" + filename, sc_restrict_list, max_insts)
                if not pass1:
                    rc["prefetcher"] += "_" + name
                workload_stats.append(rc)
            except Exception as e:
                print(f"Skipping file {filename}. Error below:")
                print(e)
                pass

    for folder, name in rename_list:
        for filename in [x for x in os.listdir(folder) if (x.endswith(".out") or x.endswith(".out.gz"))]:
            try:
                rc = read_function(folder + "/" + filename, sc_restrict_list, max_insts)
                if not pass1:
                    rc["prefetcher"] = name
                workload_stats.append(rc)
            except Exception as e:
                print(f"Skipping file {filename}. Error below:")
                print(e)
                pass

    # Remove excluded prefetchers
    if args.exclude is not None:
        args.exclude = [x for i in range(len(args.exclude)) for x in args.exclude[i]]
        print("Excluded args:", args.exclude)
        workload_stats = [
            x for x in workload_stats if x["prefetcher"] not in args.exclude
        ]

    if not pass1:
        return pd.DataFrame(workload_stats)

    # First pass needs to process the files to figure out what the instruction counts are
    workload_instruction_counts = {}
    for stats in workload_stats:
        cores = stats["cores"]
        name = stats["name"]
        if cores not in workload_instruction_counts:
            workload_instruction_counts[cores] = {}
        
        if name not in workload_instruction_counts[cores]:
            workload_instruction_counts[cores][name] = stats["instructions"]
        else:
            # Take the minimum
            for cpu in stats["instructions"]:
                workload_instruction_counts[cores][name][cpu] = min(
                    workload_instruction_counts[cores][name][cpu],
                    stats["instructions"][cpu],
                )
    
    return workload_instruction_counts


if __name__ == "__main__":
    print("Command:", " ".join(sys.argv))

    args = get_args()

    if args.folder is None:
        args.folder = []
    if args.named_folder is None:
        args.named_folder = []
    if args.rename_all is None:
        args.rename_all = []

    max_insts = args.max_insts

    if args.match_insts:
        # First pass to gather instruction counts
        print("First pass to gather instruction counts...")
        max_insts = gather_results(
            args.folder,
            args.named_folder,
            args.rename_all,
            pass1=True
        )
        print("First pass complete.")

    df = gather_results(args.folder, args.named_folder, args.rename_all, max_insts=max_insts)

    if args.use_wlist:
        with open(args.use_wlist, "r") as f:
            wlist = eval(f.read())

        pruned_df = pd.DataFrame()
        for c in wlist:
            pruned_df = pd.concat(
                [pruned_df, df[(df["cores"] == c) & (df["name"].isin(wlist[c]))]],
                ignore_index=True,
            )

        df = pruned_df

    common_mixes = {}

    core_counts = set(df["cores"])
    for c in core_counts:
        c_df = df[df["cores"] == c]
        common_workloads = set(c_df["name"])

        for conf in set(c_df["config"]):
            conf_df = c_df[c_df["config"] == conf]

            for p in set(conf_df["prefetcher"]):
                common_workloads = common_workloads.intersection(
                    set(conf_df[conf_df["prefetcher"] == p]["name"])
                )

        print(f"{c}-core workloads: {len(common_workloads)} unique workloads")
        common_mixes[c] = list(sorted(common_workloads))

    df.to_csv(args.out)
    print(df)

    if args.gen_wlist:
        try:
            num_multicore_workloads = min(
                len(common_mixes[c]) for c in common_mixes if c > 1
            )

            for c in common_mixes:
                if c > 1:
                    common_mixes[c] = sample(common_mixes[c], num_multicore_workloads)

            with open("wlist", "w+") as f:
                f.write(str(common_mixes))

        except ValueError:
            pass

    # print(common_mixes)
