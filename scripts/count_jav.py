# Counts the amount of time spent using joint actions from the JAV cache

import re
import sys

config_regex = re.compile(r"(?P<time>[0-9]+),(?P<config>[0-9]+)(;\s\[.*\]\s(?P<ipc>[0-9\.e-]+))?(\s(?P<global_phase>[0-9])\s\{)?")

num_files = 0
acc_global_phase_portion = 0

for file in sys.argv[1:]:
    with open(file, 'r') as f:

        global_phase_count = 0
        total_count = 0

        found_actions = False

        for line in f:
            if match := config_regex.match(line):
                found_actions = True
                
                time = int(match.group("time"))
                config = int(match.group("config"))
                ipc = float(match.group("ipc")) if match.group("ipc") else None
                global_phase = int(match.group("global_phase")) if match.group("global_phase") else None

                if global_phase is None:
                    print(line)
                assert(global_phase is not None)

                if global_phase == 1:
                    global_phase_count += 1
                
                total_count += 1

            elif found_actions:
                break

        if total_count == 0:
            print(f"File {file} has no actions")
            continue
        # assert(total_count > 0)

        num_files += 1
        acc_global_phase_portion += global_phase_count / total_count

print(f"Average global phase portion: {acc_global_phase_portion / num_files}")
print(f"Number of files: {num_files}")
        