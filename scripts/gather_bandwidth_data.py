import pandas
import argparse

def get_args():
    parser = argparse.ArgumentParser()

    parser.add_argument(
        "csv_file",
        nargs="+",
        help="CSV files containing simulation results",
    )

    parser.add_argument(
        "-o",
        "--out",
        type=str,
        help="Output file",
        required=True,
    )

    return parser.parse_args()

if __name__ == "__main__":
    args = get_args()

    # Read the CSV files into a list of DataFrames
    dataframes = []
    for csv_file in args.csv_file:
        df = pandas.read_csv(csv_file)
        dataframes.append(df)

    
