# Generate trace sets for our experiments

import re
import os
import random

##### Begin Options #####

# Core configurations to generate lists for
core_counts = [1, 2, 4, 8, 16, 32]

# List of traces to use
traces_to_include = [
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_17000M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_17000M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_17000M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_17000M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_24750M.length_250M",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_18000M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_18000M.length_250M",
    "parsec_2.1.canneal.simlarge.prebuilt.drop_4500M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_24500M.length_250M",
    "605.mcf_s-472B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_6000M.length_250M",
    "654.roms_s-293B",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_7500M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "654.roms_s-523B",
    "605.mcf_s-484B",
    "ligra_CF.com-lj.ungraph.gcc_6.3.0_O3.drop_184750M.length_250M",
    "654.roms_s-1070B",
    "605.mcf_s-665B",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_21750M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_51000M.length_250M",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_23000M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_56500M.length_208M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_22750M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_22000M.length_250M",
    "649.fotonik3d_s-8225B",
    "649.fotonik3d_s-1176B",
    "654.roms_s-1390B",
    "654.roms_s-294B",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_21500M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_60750M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_18500M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_35250M.length_250M",
    "603.bwaves_s-2931B",
    "602.gcc_s-2226B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_52000M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_79500M.length_250M",
    "649.fotonik3d_s-7084B",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_33750M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_26750M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_22000M.length_250M",
    "649.fotonik3d_s-10881B",
    "ligra_CF.com-lj.ungraph.gcc_6.3.0_O3.drop_154750M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_21250M.length_250M",
    "603.bwaves_s-891B",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_20250M.length_250M",
    "619.lbm_s-2676B",
    "619.lbm_s-3766B",
    "602.gcc_s-1850B",
    "603.bwaves_s-2609B",
    "603.bwaves_s-1740B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_24000M.length_250M",
    "605.mcf_s-1152B",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_21000M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_23750M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_18750M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_22250M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_15500M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_15500M.length_250M",
    "619.lbm_s-2677B",
    "619.lbm_s-4268B",
    "605.mcf_s-1536B",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_6250M.length_250M",
    "605.mcf_s-782B",
    "605.mcf_s-1644B",
]

# Number of heterogeneous trace lists to generate for each core configuration
num_het_lists = len(traces_to_include)

# Number of homogeneous traces to use. If set to None, it will use all the traces in the above list.
num_homo_lists = len(traces_to_include)
# num_homo_lists = 40

##### End Options #####

##### Begin Script #####

# Reduce the number of traces
traces_to_include = traces_to_include[-num_homo_lists:]

# Gather a list of available traces
available_traces = [
    t.removesuffix(".champsimtrace.xz")
    for t in os.listdir("traces")
    if ".champsimtrace.xz" in t
]

# Exlude the excepted traces
available_traces = [trace for trace in available_traces if trace in traces_to_include]

# Generate the homogeneous lists
for core_count in core_counts:
    tlist = "\n".join(
        f"NAME={trace}\n"
        f"TRACE={' '.join([f'{trace}.champsimtrace.xz'] * core_count)}\n"
        for trace in available_traces
    )

    with open(f"tlists/homogeneous_{core_count}C.tlist", "w+") as f:
        f.write(tlist)

# Generate the heterogeneous lists
for core_count in core_counts:
    tlist = []

    trace_sets = []

    for i in range(num_het_lists):

        while True:
            traces = [
                f"{trace}.champsimtrace.xz"
                for trace in sorted(random.sample(available_traces, core_count))
            ]

            # Once we find a new set of traces, exit
            # We want to make sure that all of the heterogeneous
            # trace sets are unique.
            if traces not in trace_sets:
                trace_sets.append(traces)
                break

        tlist.append(f"NAME=hetmix_{i}\n" f"TRACE={' '.join(traces)}\n")

    tlist = "\n".join(tlist)

    with open(f"tlists/sensitive_hetmix_{core_count}C.tlist", "w+") as f:
        f.write(tlist)


##### End Script #####
