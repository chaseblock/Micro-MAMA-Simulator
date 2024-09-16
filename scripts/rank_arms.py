#!/usr/bin/python3

# Rank the choice of arms used by bandit
# so that we can choose to use only the most
# useful arms in our later experiments.

import argparse
import re

parser = argparse.ArgumentParser()
parser.add_argument("file", nargs="+", type=str, help="File to rank")
args = parser.parse_args()

arm_report_regex = re.compile(r'[0-9]+,(?P<arm>[0-9]+); \[ ([0-9]+:[0-9\.]+\s)+\]')

arm_counts = {}
for file in args.file:

    with open(file, 'r') as f:

        for line in f:

            if m := arm_report_regex.match(line):
                arm = int(m.groupdict()['arm'])

                if arm not in arm_counts:
                    arm_counts[arm] = 1
                else:
                    arm_counts[arm] += 1

sorted_arms = sorted(arm_counts, key=lambda k: arm_counts[k])

for arm in sorted_arms:
    print(f'Arm {arm:>2} : {arm_counts[arm]:>8}')