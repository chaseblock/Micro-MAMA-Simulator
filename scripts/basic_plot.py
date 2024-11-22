import matplotlib
import matplotlib.pyplot as plt
import matplotlib.ticker as mtick

import argparse
import pandas as pd

plt.rcParams["font.family"] = "Times New Roman"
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

    return parser.parse_args()


line_styles = ["-", "--", "-.", ".."]
marker = "o"

if __name__ == "__main__":
    args = get_args()

    pd.read_csv(args.input, index_col=0).plot(
        style=line_styles, color="k", marker=marker
    )

    if args.y:
        plt.ylabel(args.y)
    if args.x:
        plt.xlabel(args.x)

    if args.p:
        plt.gca().yaxis.set_major_formatter(mtick.PercentFormatter(1.0))

    plt.grid(True)
    plt.tight_layout()

    plt.savefig(args.out)
    plt.close()
