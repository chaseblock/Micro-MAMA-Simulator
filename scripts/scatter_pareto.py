import matplotlib.pyplot as plt

plt.rcParams["font.family"] = "serif"
plt.rcParams["font.size"] = 28

# (weighted speedup, unfairness)
datapoints = {
    "µmama-WS": [2.927265, 3.706861, "b", (0, 0)],
    "µmama-HS": [2.795707, 2.589530, "b", (0, 0)],
    "µmama-25": [2.896119, 3.216002, "b", (0, -.05)],
    "µmama-50": [2.880977, 3.200716, "b", (-.055, 0)],
    "µmama-75": [2.873000, 2.993598, "b", (0, 0)],
    "µmama-GM": [2.889281, 3.185880, "b", (0, 0)],
    "pythia":   [2.857016, 2.758723, "r", (0, 0)],
    "bingo":    [2.769561, 3.680592, "g", (0, 0)],
    "bandit":   [2.868076, 3.438425, "k", (0, 0)],
}

# Convert the data points to fairness, rather than unfairness
for dp in datapoints:
    datapoints[dp][1] = 1 - datapoints[dp][1]

# Plot the points
fig, ax = plt.subplots(figsize=(11, 7))
ax.grid(True, zorder=1)

ax.scatter(
    [datapoints[dp][0] for dp in datapoints],
    [datapoints[dp][1] for dp in datapoints],
    c=[datapoints[dp][2] for dp in datapoints],
    zorder=3,
)

# Label the points
for dp in datapoints:
    ax.annotate(
        dp,
        (
            datapoints[dp][0] + datapoints[dp][3][0],
            datapoints[dp][1] + datapoints[dp][3][1],
        ),
        zorder=4,
    )

ax.set_ylabel("1-Unfairness (Higher is better)")
ax.set_xlabel("Weighted Speedup (Higher is better)")

# Find the frontier
sorted_points = reversed(sorted(datapoints, key=lambda k: datapoints[k][0]))
min_ws = None
max_hs = None
xs = []
ys = []
for dp in sorted_points:
    if min_ws is None or (min_ws > datapoints[dp][0] and max_hs < datapoints[dp][1]):
        xs.append(datapoints[dp][0])
        ys.append(datapoints[dp][1])
        min_ws = datapoints[dp][0]
        max_hs = datapoints[dp][1]

# Add the origin, y-intercept, and x-intercept
xlim, ylim = ax.get_xlim(), ax.get_ylim()
xs.append(xlim[0])
ys.append(ys[-1])
xs.append(xlim[0])
ys.append(ylim[0])
xs.append(xs[0])
ys.append(ylim[0])

plt.fill(xs, ys, "darkgray")
ax.set_ylim(ylim)
ax.set_xlim(xlim)

plt.tight_layout()
plt.savefig(f"pareto.pdf")
plt.close()
