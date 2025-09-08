import matplotlib.pyplot as plt

plt.rcParams["font.family"] = "serif"
plt.rcParams["font.size"] = 28

# (weighted speedup, unfairness)
datapoints = {
    "µmama-WS": [2.913479, 3.823848, "b", (0, 0)],
    "µmama-HS": [2.788052, 2.589697, "b", (0, 0)],
    "µmama-25": [2.888561, 3.351193, "b", (0, -.05)],
    "µmama-50": [2.868232, 3.353248, "b", (-.055, 0)],
    "µmama-75": [2.856144, 3.081236, "b", (0, 0)],
    "µmama-GM": [2.880289, 3.348553, "b", (0, 0.05)],
    "pythia":   [2.837717, 2.878991, "r", (0, 0)],
    "bingo":    [2.756200, 3.896647, "g", (0, 0)],
    "bandit":   [2.860203, 3.583454, "k", (0, 0)],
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

ax.set_ylabel("1-Unfairness (Higher is fairer)")
ax.set_xlabel("Weighted Speedup (Higher is faster)")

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
