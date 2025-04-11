# Find the smallest average step size from a bunch of output files

import sys
import re
import gzip

config_regex = re.compile(
    r"(?P<time>[0-9]+),(?P<config>[0-9]+)(;\s\[.*\]\s(?P<ipc>[0-9\.]+))?"
)

def open_file(f):
    if f.endswith(".gz"):
        return gzip.open(f, 'rt')
    else:
        return open(f, 'r')

avg_step = 0
n = 0
smallest_step = None
smallest_step_filename = None

for filename in sys.argv[1:]:

    first_timestep = None
    last_timestep = None
    found_steps = False
    num_steps = 0

    with open_file(filename) as f:
        for line in f:
            if m := config_regex.match(line):
                found_steps = True

                if first_timestep is None:
                    first_timestep = int(m["time"])

                last_timestep = int(m["time"])
                num_steps += 1

            elif found_steps:
                break

        if not found_steps:
            print(f"!!!WARNING!!! Didn't find any timesteps in file {filename}!")
            continue

    if (
        smallest_step is None
        or ((last_timestep - first_timestep) / num_steps) < smallest_step
    ):
        smallest_step = (last_timestep - first_timestep) / num_steps
        smallest_step_filename = filename

    avg_step += (last_timestep - first_timestep) / num_steps
    n += 1

avg_step /= n

print(f"Smallest average step size was {smallest_step} cycles (from {smallest_step_filename})")
print(f"Average step size was {avg_step} cycles")
