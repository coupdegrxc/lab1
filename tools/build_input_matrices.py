from pathlib import Path
import numpy as np


SIZES = [10, 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000]
RNG = np.random.default_rng(seed=42)


def save_matrix(path: Path, matrix: np.ndarray) -> None:
    np.savetxt(path, matrix, fmt="%d")


def main() -> None:
    data_dir = Path(__file__).resolve().parent.parent / "benchmark_data"
    data_dir.mkdir(exist_ok=True)

    for size in SIZES:
        matrix_a = RNG.integers(0, 100, size=(size, size), dtype=np.int64)
        matrix_b = RNG.integers(0, 100, size=(size, size), dtype=np.int64)

        save_matrix(data_dir / f"A_{size}.txt", matrix_a)
        save_matrix(data_dir / f"B_{size}.txt", matrix_b)

        print(f"Generated A_{size}.txt and B_{size}.txt")


if __name__ == "__main__":
    main()
