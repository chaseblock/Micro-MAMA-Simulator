# Generate stats on the workloads, including the number of times each trace occurs,
# the number of workloads with only traces from one benchmark set, etc.

import argparse

parser = argparse.ArgumentParser(description="Generate stats on the workloads.")
parser.add_argument("cores", type=int, help="Number of cores in the system.")
parser.add_argument("wlist", type=str, help="Path to the workload list file. Either a wlist or a csv file with workloads under 'name'.")
parser.add_argument("tlist", type=str, help="Path to the trace list file.")
parser.add_argument("--ordered-breakdown", action="store_true", help="If set, the output will list the traces in the order they appear in the wlist.")
args = parser.parse_args()

# Read the workload list
if args.wlist.endswith(".csv"):
    import pandas as pd
    df = pd.read_csv(args.wlist)
    if "name" in df.columns:
        wlist = df["name"].tolist()
    else:
        raise ValueError("CSV file must contain a 'name' column.")
else:
    with open(args.wlist, "r") as f:
        wlist = eval(f.read())[args.cores]

# Read the trace list
workloads = {}
with open(args.tlist, "r") as f:
    for line in f:
        line = line.strip()
        if not line or line.startswith("#"):
            continue
        if line.startswith("NAME="):
            name = line.split("=")[1].strip()
        elif line.startswith("TRACE="):
            traces = line.split("=")[1].strip().split()
            if name in wlist:
                workloads[name] = traces

# Count the number of times each trace occurs
trace_count = {}
for traces in workloads.values():
    for trace in traces:
        if trace not in trace_count:
            trace_count[trace] = 0
        trace_count[trace] += 1
# Print the trace count
print("Trace Count:")
for trace, count in sorted(trace_count.items(), key=lambda x: x[1], reverse=True):
    print(f"{trace}: {count}")

# Benchmark set prefixes
benchmark_sets = {
    "SPEC06": "4",
    "SPEC17": "6",
    "PARSEC": "parsec_2.1",
    "LIGRA": "ligra",
}
combinations = [
    0 for f in range(1 << len(benchmark_sets))
]
# Count the number of workloads with traces from each benchmark set
for traces in workloads.values():
    found = 0
    for i, (name, prefix) in enumerate(benchmark_sets.items()):
        if any(trace.startswith(prefix) for trace in traces):
            found |= (1 << i)
    if found != 0:
        combinations[found] += 1

# Print the counts, including combinations
print("\nBenchmark Set Counts:")
for i, count in enumerate(combinations):
    if i == 0:
        continue
    if count > 0:
        print(f"{count} occurances of:")
        for j, (name, prefix) in enumerate(benchmark_sets.items()):
            if (i & (1 << j)) != 0:
                print(f"  - {name}")

if args.ordered_breakdown:
    # Print the ordered breakdown of traces in the wlist
    print("\nOrdered Breakdown of Traces:")
    for name in wlist:
        if name in workloads:
            print(f"{name}: {', '.join([name.removesuffix('.champsimtrace.xz') for name in workloads[name]])}")
