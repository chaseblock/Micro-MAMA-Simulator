# Generate trace sets for our experiments

import re
import os
import random

##### Begin Options #####

# Core configurations to generate lists for
core_counts = [1, 2, 4, 8, 16, 32]

# List of traces to use
traces_to_include = [
    "603.bwaves_s-891B",
    "625.x264_s-20B",
    "605.mcf_s-1644B",
    "450.soplex-247B",
    "471.omnetpp-188B",
    "parsec_2.1.facesim.simlarge.prebuilt.drop_1500M.length_250M",
    "parsec_2.1.canneal.simlarge.prebuilt.drop_0M.length_250M",
    "621.wrf_s-6673B",
    "654.roms_s-1007B",
    "450.soplex-92B",
    "ligra_CF.com-lj.ungraph.gcc_6.3.0_O3.drop_154750M.length_250M",
    "ligra_CF.com-lj.ungraph.gcc_6.3.0_O3.drop_2500M.length_250M",
    "654.roms_s-1613B",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_22250M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_500M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_500M.length_250M",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_500M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_500M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_22000M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_33750M.length_250M",
    "459.GemsFDTD-1491B",
    "429.mcf-22B",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_23000M.length_250M",
    "654.roms_s-1390B",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_750M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_750M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_750M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_750M.length_250M",
    "654.roms_s-523B",
    "605.mcf_s-484B",
    "644.nab_s-7928B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_1250M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_26750M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_60750M.length_250M",
    "621.wrf_s-8065B",
    "644.nab_s-9322B",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_1750M.length_250M",
    "435.gromacs-226B",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_22000M.length_250M",
    "parsec_2.1.canneal.simlarge.prebuilt.drop_4750M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_20250M.length_250M",
    "435.gromacs-228B",
    "parsec_2.1.canneal.simlarge.prebuilt.drop_5000M.length_15M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_22750M.length_250M",
    "482.sphinx3-417B",
    "644.nab_s-12521B",
    "459.GemsFDTD-1169B",
    "parsec_2.1.facesim.simlarge.prebuilt.drop_21500M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_6750M.length_250M",
    "482.sphinx3-1297B",
    "605.mcf_s-665B",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_12500M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_11500M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_11500M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_11500M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_24500M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_11750M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_10750M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_11000M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_21500M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_11250M.length_250M",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_9750M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_14000M.length_250M",
    "459.GemsFDTD-1211B",
    "482.sphinx3-1395B",
    "429.mcf-217B",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_23750M.length_250M",
    "605.mcf_s-472B",
    "481.wrf-1281B",
    "607.cactuBSSN_s-4004B",
    "ligra_CF.com-lj.ungraph.gcc_6.3.0_O3.drop_10750M.length_250M",
    "649.fotonik3d_s-7084B",
    "607.cactuBSSN_s-3477B",
    "649.fotonik3d_s-8225B",
    "649.fotonik3d_s-1176B",
    "623.xalancbmk_s-10B",
    "654.roms_s-293B",
    "607.cactuBSSN_s-2421B",
    "654.roms_s-1070B",
    "607.cactuBSSN_s-4248B",
    "429.mcf-184B",
    "459.GemsFDTD-1320B",
    "605.mcf_s-1152B",
    "462.libquantum-1343B",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_79500M.length_250M",
    "434.zeusmp-10B",
    "605.mcf_s-782B",
    "482.sphinx3-1522B",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "602.gcc_s-734B",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_15750M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_52000M.length_250M",
    "437.leslie3d-149B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_35250M.length_250M",
    "ligra_BFS-Bitvector.com-lj.ungraph.gcc_6.3.0_O3.drop_2500M.length_250M",
    "429.mcf-192B",
    "603.bwaves_s-2931B",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_3500M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_21000M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_7500M.length_250M",
    "436.cactusADM-1804B",
    "482.sphinx3-1100B",
    "481.wrf-1254B",
    "603.bwaves_s-1740B",
    "603.bwaves_s-2609B",
    "605.mcf_s-1554B",
    "482.sphinx3-234B",
    "410.bwaves-1963B",
    "410.bwaves-2097B",
    "623.xalancbmk_s-165B",
    "623.xalancbmk_s-202B",
    "parsec_2.1.streamcluster.simlarge.prebuilt.drop_0M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_21750M.length_250M",
    "437.leslie3d-265B",
    "ligra_Components.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_BFS.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_Components-Shortcut.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "481.wrf-816B",
    "ligra_BC.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_PageRank.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_MIS.com-lj.ungraph.gcc_6.3.0_O3.drop_5000M.length_250M",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_5500M.length_250M",
    "437.leslie3d-232B",
    "459.GemsFDTD-1418B",
    "parsec_2.1.raytrace.simlarge.prebuilt.drop_23750M.length_250M",
    "437.leslie3d-273B",
    "437.leslie3d-134B",
    "ligra_PageRankDelta.com-lj.ungraph.gcc_6.3.0_O3.drop_6000M.length_250M",
    "437.leslie3d-271B",
    "481.wrf-196B",
    "ligra_BellmanFord.com-lj.ungraph.gcc_6.3.0_O3.drop_4000M.length_250M",
    "481.wrf-455B",
    "654.roms_s-294B",
    "ligra_BFSCC.com-lj.ungraph.gcc_6.3.0_O3.drop_18750M.length_250M",
    "602.gcc_s-1850B",
]

# Number of heterogeneous trace lists to generate for each core configuration
num_het_lists = 40

# Number of homogeneous traces to use. If set to None, it will use all the traces in the above list.
num_homo_lists = None
num_homo_lists = 40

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
available_traces = [
    trace
    for trace in available_traces
    if trace in traces_to_include
]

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
