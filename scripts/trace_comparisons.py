# Compare the performance of several experiments, trace-by-trace


import os
import argparse
import re
import pandas as pd

parser = argparse.ArgumentParser()
parser.add_argument("path", type=str, help="Path to the folder containing the results")
args = parser.parse_args()

result_files = [trace for trace in os.listdir(args.path) if trace.endswith(".out")]

stats_at_completion_regex = re.compile(
    r"Simulation complete "
    r"CPU (?P<cpu>[0-9]+) "
    r"instructions: (?P<intrs>[0-9]+) "
    r"cycles: (?P<cycles>[0-9]+) "
    r"cumulative IPC: (?P<ipc>[0-9\.]+) "
    r"\(Simulation time: (?P<hr>[0-9]+) hr (?P<min>[0-9]+) min (?P<sec>[0-9]+) sec\)"
)

trace_ipcs = {}

for filename in result_files:

    with open(f"{args.path}/{filename}", "r") as f:

        trace_name = filename.split(":")[1].removesuffix(".out")

        for line in f:
            if m := stats_at_completion_regex.match(line):
                if trace_name not in trace_ipcs:
                    trace_ipcs[trace_name] = []

                trace_ipcs[trace_name].append(float(m.groupdict()["ipc"]))

trace_spreads = {}
for trace in trace_ipcs:
    trace_spreads[trace] = (max(trace_ipcs[trace]) - min(trace_ipcs[trace])) / (
        min(trace_ipcs[trace])
    )

df = pd.DataFrame.from_dict(
    trace_spreads, orient="index", columns=["spread"]
).sort_values(by=["spread"])

print(df.to_csv())
