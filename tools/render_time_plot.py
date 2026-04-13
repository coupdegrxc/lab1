from pathlib import Path
import csv
import sys

import matplotlib.pyplot as plt


def main() -> int:
    root_dir = Path(__file__).resolve().parent.parent
    data_dir = root_dir / "benchmark_data"
    report_path = data_dir / "performance_report.csv"
    time_plot_path = data_dir / "time_vs_size.png"
    efficiency_plot_path = data_dir / "time_per_million_ops.png"

    if not report_path.exists():
        print("File benchmark_data/performance_report.csv not found")
        return 1

    sizes = []
    times = []
    task_volumes = []

    with report_path.open("r", encoding="utf-8", newline="") as report_file:
        reader = csv.DictReader(report_file)
        for row in reader:
            sizes.append(int(row["n"]))
            times.append(int(row["time_ms"]))
            task_volumes.append(int(row["task_volume"]))

    if not sizes:
        print("No rows found in performance_report.csv")
        return 1

    plt.figure(figsize=(9, 5))
    plt.plot(sizes, times, marker="o", linewidth=2, color="#1f77b4")
    plt.title("Matrix Multiplication Time vs Matrix Size")
    plt.xlabel("Matrix size n")
    plt.ylabel("Time, ms")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.tight_layout()
    plt.savefig(time_plot_path, dpi=150)
    plt.close()

    time_per_million_ops = []
    for time_ms, task_volume in zip(times, task_volumes):
        million_ops = task_volume / 1_000_000
        time_per_million_ops.append(time_ms / million_ops if million_ops else 0.0)

    plt.figure(figsize=(9, 5))
    plt.plot(sizes, time_per_million_ops, marker="s", linewidth=2, color="#d62728")
    plt.title("Time Per Million Operations vs Matrix Size")
    plt.xlabel("Matrix size n")
    plt.ylabel("ms per 10^6 operations")
    plt.grid(True, linestyle="--", alpha=0.6)
    plt.tight_layout()
    plt.savefig(efficiency_plot_path, dpi=150)
    plt.close()

    print(f"Plot saved to {time_plot_path}")
    print(f"Plot saved to {efficiency_plot_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
