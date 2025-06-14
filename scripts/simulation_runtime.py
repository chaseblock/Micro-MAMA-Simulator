import re
import sys

def extract_simulation_time_tuple(line):
    """
    Extracts the simulation time from the input line.

    Args:
        line (str): A string containing simulation output.

    Returns:
        tuple[int, int, int] | None: (hours, minutes, seconds), or None if not found.
    """
    pattern = r"Simulation time:\s*(\d+)\s*hr\s*(\d+)\s*min\s*(\d+)\s*sec"
    m = re.search(pattern, line)
    if not m:
        return None
    hours, minutes, seconds = m.groups()
    return int(hours), int(minutes), int(seconds)

def sum_simulation_instructions(filename):
    total_instructions = 0
    pattern = re.compile(r"Simulation complete.*instructions:\s*(\d+)")
    
    with open(filename, 'r') as f:
        for line in f:
            match = pattern.search(line)
            if match:
                total_instructions += int(match.group(1))
    
    return total_instructions

for file in sys.argv[1:]:
    simtime = (0, 0, 0, 0)
    with open(file, "r") as f:
        for line in f:
            if t := extract_simulation_time_tuple(line):
                if t[0] < simtime[1]:
                    simtime = (simtime[0] + 1, t[0], t[1], t[2])
                else:
                    simtime = (simtime[0], t[0], t[1], t[2])

    instructions = sum_simulation_instructions(file)

    print(f"{simtime[0]:02}:{simtime[1]:02}:{simtime[2]:02}:{simtime[3]:02} {instructions} {file}")

