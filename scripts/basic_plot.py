import matplotlib
import matplotlib.pyplot as plt
import matplotlib.ticker as mtick

import argparse
import pandas as pd

plt.rcParams["font.family"] = "serif"
plt.rcParams["font.size"] = 18

def get_args():
    parser = argparse.ArgumentParser()

    parser.add_argument("input", help="The csv file containing the simulation stats")
    parser.add_argument(
        "--out",
        "-o",
        type=str,
        help="The output location",
        required=True,
    )
    parser.add_argument("-y", type=str, help="The label for the y axis")
    parser.add_argument("-x", type=str, help="The label for the x axis")
    parser.add_argument("-p", action="store_true", help="Use a percentage scale")
    parser.add_argument("-r", action="store_true", help="Input is a ratio")
    parser.add_argument("-c", type=int, help="Number of columns in the legend")
    parser.add_argument("-t", action="store_true", help="Place the legend at the top")
    parser.add_argument("-g", action="store_true", help="Ground y limit")
    parser.add_argument("-z", action="store_true", help="Use a zero x limit")
    parser.add_argument("--xlog", action="store_true", help="Use a log scale for the x axis")
    parser.add_argument("--ylog", action="store_true", help="Use a log scale for the y axis")
    parser.add_argument("--xticks", nargs="+", type=float, help="Custom x ticks")
    parser.add_argument("--yticks", nargs="+", type=float, help="Custom y ticks")

    return parser.parse_args()


line_styles = ["-", "--", "-.", ":"]
markers = ["o", '^', '*', 'x', '+']

if __name__ == "__main__":
    args = get_args()

    data = pd.read_csv(args.input, index_col=0)
    data = data.sort_values(by=data.index[-1], ascending=False, axis=1)

    if args.r:
        data = data - 1

    ax = data.plot(
        style=line_styles, color="k", zorder=3
    )

    for i, line in enumerate(ax.get_lines()):
      line.set_marker(markers[i % len(markers)])

    if args.y:
        plt.ylabel(args.y)
    if args.x:
        plt.xlabel(args.x)

    if args.xlog:
        plt.xscale("log")
        plt.xticks(data.index, data.index)
    if args.ylog:
        plt.yscale("log")

    if args.g:
        plt.ylim(bottom=0, top=max(data.max()) * 1.1)
    if args.z:
        plt.xlim(left=0, right=max(data.index) * 1.1)

    if args.p or args.r:
        plt.gca().yaxis.set_major_formatter(mtick.PercentFormatter(1.0))

        ylim = plt.gca().get_ylim()
        if ylim[0] != 0 and ylim[1] != 0 and (ylim[0] * ylim[1]) < 0:
            plt.axhline(y=0, color="gray", zorder=0)

    if args.c:
        if args.t:
            plt.legend(ncols=args.c, loc="lower center", bbox_to_anchor=(0.5, 1))
        else:
            plt.legend(ncols=args.c)

    if args.xticks:
        plt.xticks(args.xticks)
    if args.yticks:
        plt.yticks(args.yticks)

    plt.grid(True)
    plt.tight_layout()

    plt.savefig(args.out)
    plt.close()
