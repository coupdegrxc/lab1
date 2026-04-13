from pathlib import Path
import re
import sys

import numpy as np


def main() -> int:
    data_dir = Path(__file__).resolve().parent.parent / "benchmark_data"
    c_files = sorted(data_dir.glob("C_*.txt"))

    if not c_files:
        print("No result files C_*.txt found in benchmark_data/")
        return 1

    all_ok = True
    for c_file in c_files:
        match = re.fullmatch(r"C_(\d+)\.txt", c_file.name)
        if match is None:
            continue

        size = int(match.group(1))
        a_path = data_dir / f"A_{size}.txt"
        b_path = data_dir / f"B_{size}.txt"

        if not a_path.exists() or not b_path.exists():
            print(f"n={size}: skipped, missing input matrix")
            all_ok = False
            continue

        matrix_a = np.loadtxt(a_path, dtype=np.int64)
        matrix_b = np.loadtxt(b_path, dtype=np.int64)
        matrix_c = np.loadtxt(c_file, dtype=np.int64)

        expected = matrix_a @ matrix_b
        ok = np.array_equal(expected, matrix_c)
        print(f"n={size}: {ok}")
        all_ok = all_ok and ok

    return 0 if all_ok else 1


if __name__ == "__main__":
    sys.exit(main())
