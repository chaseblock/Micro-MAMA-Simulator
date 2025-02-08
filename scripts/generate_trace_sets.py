# Generate trace sets for our experiments

import re
import os
import random

##### Begin Options #####

# Core configurations to generate lists for
core_counts = [1, 2, 4, 8, 16, 32]

# Portion of each heterogeneous trace that should come from the "sensitive" list
sensitivity_ratios = [0, 0.25, 0.5, 0.75, 1]

# List of traces to use
sensitive_trace_file = "sensitive_traces_again"
unsensitive_trace_file = "unsensitive_uniq"

with open(sensitive_trace_file, "r") as f:
    sensitive_traces = [line.rstrip() for line in f]

with open(unsensitive_trace_file, "r") as f:
    unsensitive_traces = [line.rstrip() for line in f]


# Number of heterogeneous trace lists to generate for each core configuration
num_het_lists = min(len(sensitive_traces), len(unsensitive_traces))

# Number of homogeneous traces to use. If set to None, it will use all the traces in the above list.
num_homo_lists = len(sensitive_traces)
# num_homo_lists = 40

##### End Options #####

##### Begin Script #####

# Reduce the number of traces
homo_traces_to_include = sensitive_traces + unsensitive_traces


# Gather a list of available traces
available_traces = [
    t.removesuffix(".champsimtrace.xz")
    for t in os.listdir("traces")
    if ".champsimtrace.xz" in t
]

# Exlude the excepted traces
available_homo_traces = [trace for trace in available_traces if trace in homo_traces_to_include]
available_sensitive_traces = [trace for trace in available_traces if trace in sensitive_traces]
available_unsensitive_traces = [trace for trace in available_traces if trace in unsensitive_traces]

# Generate the homogeneous lists
for core_count in core_counts:
    tlist = "\n".join(
        f"NAME={trace}\n"
        f"TRACE={' '.join([f'{trace}.champsimtrace.xz'] * core_count)}\n"
        for trace in available_homo_traces
    )

    with open(f"tlists/homogeneous_{core_count}C.tlist", "w+") as f:
        f.write(tlist)

# Generate the heterogeneous lists
for core_count in core_counts:
    for r in sensitivity_ratios:
        tlist = []

        trace_sets = []

        for i in range(num_het_lists):

            while True:

                # Generate a set of traces
                num_sensitive_traces = int(r * core_count)
                num_unsensitive_traces = core_count - num_sensitive_traces

                traces = [
                    f"{trace}.champsimtrace.xz"
                    for trace in sorted(random.sample(available_sensitive_traces, num_sensitive_traces))
                ] + [
                    f"{trace}.champsimtrace.xz"
                    for trace in sorted(random.sample(available_unsensitive_traces, num_unsensitive_traces))
                ]

                # Once we find a new set of traces, exit
                # We want to make sure that all of the heterogeneous
                # trace sets are unique.
                if traces not in trace_sets:
                    trace_sets.append(traces)
                    break

            tlist.append(f"NAME=hetmix_{i}\n" f"TRACE={' '.join(traces)}\n")

        tlist = "\n".join(tlist)

        with open(f"tlists/hetmix_{r}S_{core_count}C.tlist", "w+") as f:
            f.write(tlist)


##### End Script #####
