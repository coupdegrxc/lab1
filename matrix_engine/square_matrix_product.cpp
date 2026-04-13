#include <Windows.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

struct Matrix {
    int size = 0;
    std::vector<long long> values;

    Matrix() = default;

    explicit Matrix(int n) : size(n), values(static_cast<size_t>(n) * n, 0) {}

    long long& at(int row, int col) {
        return values[static_cast<size_t>(row) * size + col];
    }

    const long long& at(int row, int col) const {
        return values[static_cast<size_t>(row) * size + col];
    }
};

struct RunResult {
    int size = 0;
    long long elapsedMs = 0;
    long long taskVolume = 0;
    std::string resultPath;
};

bool parseSizeFromAFileName(const std::string& filename, int& size) {
    if (filename.size() < 7) {
        return false;
    }
    if (filename[0] != 'A' || filename[1] != '_') {
        return false;
    }
    if (filename.substr(filename.size() - 4) != ".txt") {
        return false;
    }

    const std::string digits = filename.substr(2, filename.size() - 6);
    if (digits.empty()) {
        return false;
    }

    for (char ch : digits) {
        if (ch < '0' || ch > '9') {
            return false;
        }
    }

    size = std::stoi(digits);
    return true;
}

bool fileExists(const std::string& path) {
    std::ifstream input(path);
    return input.is_open();
}

std::vector<int> collectSizes(const std::string& dataDir) {
    std::vector<int> sizes;

    WIN32_FIND_DATAA findData;
    HANDLE handle = FindFirstFileA((dataDir + "A_*.txt").c_str(), &findData);
    if (handle == INVALID_HANDLE_VALUE) {
        return sizes;
    }

    do {
        int size = 0;
        if (parseSizeFromAFileName(findData.cFileName, size)) {
            sizes.push_back(size);
        }
    } while (FindNextFileA(handle, &findData));

    FindClose(handle);

    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    return sizes;
}

std::string findDataDirectory() {
    const std::string candidates[] = {
        "benchmark_data\\",
        "..\\benchmark_data\\",
        "..\\..\\benchmark_data\\",
        "..\\..\\..\\benchmark_data\\"
    };

    for (const std::string& candidate : candidates) {
        if (!collectSizes(candidate).empty()) {
            return candidate;
        }
    }

    return "";
}

Matrix readMatrix(const std::string& path, int size) {
    std::ifstream input(path);
    if (!input.is_open()) {
        throw std::runtime_error("Cannot open file: " + path);
    }

    Matrix matrix(size);
    for (int row = 0; row < size; ++row) {
        for (int col = 0; col < size; ++col) {
            if (!(input >> matrix.at(row, col))) {
                throw std::runtime_error("Not enough values in file: " + path);
            }
        }
    }

    long long extraValue = 0;
    if (input >> extraValue) {
        throw std::runtime_error("Too many values in file: " + path);
    }

    return matrix;
}

Matrix multiplyMatrices(const Matrix& left, const Matrix& right) {
    if (left.size != right.size) {
        throw std::runtime_error("Matrix sizes do not match");
    }

    const int size = left.size;
    Matrix result(size);

    for (int row = 0; row < size; ++row) {
        for (int pivot = 0; pivot < size; ++pivot) {
            const long long leftValue = left.at(row, pivot);
            for (int col = 0; col < size; ++col) {
                result.at(row, col) += leftValue * right.at(pivot, col);
            }
        }
    }

    return result;
}

void saveMatrix(const std::string& path, const Matrix& matrix) {
    std::ofstream output(path);
    if (!output.is_open()) {
        throw std::runtime_error("Cannot write file: " + path);
    }

    for (int row = 0; row < matrix.size; ++row) {
        for (int col = 0; col < matrix.size; ++col) {
            output << matrix.at(row, col);
            if (col + 1 < matrix.size) {
                output << ' ';
            }
        }
        output << '\n';
    }
}

void saveReport(const std::string& path, const std::vector<RunResult>& results) {
    std::ofstream output(path);
    if (!output.is_open()) {
        throw std::runtime_error("Cannot write report: " + path);
    }

    output << "n,time_ms,task_volume,result_file\n";
    for (const RunResult& result : results) {
        output << result.size << ','
               << result.elapsedMs << ','
               << result.taskVolume << ','
               << result.resultPath << '\n';
    }
}

int main() {
    try {
        const std::string dataDir = findDataDirectory();
        if (dataDir.empty()) {
            std::cerr << "Cannot find data directory with A_*.txt files\n";
            return 1;
        }

        const std::vector<int> sizes = collectSizes(dataDir);
        if (sizes.empty()) {
            std::cerr << "No input matrices were found in " << dataDir << '\n';
            return 1;
        }

        std::cout << "Data directory: " << dataDir << '\n';

        std::vector<RunResult> results;
        for (int size : sizes) {
            const std::string aPath = dataDir + "A_" + std::to_string(size) + ".txt";
            const std::string bPath = dataDir + "B_" + std::to_string(size) + ".txt";
            const std::string cPath = dataDir + "C_" + std::to_string(size) + ".txt";

            if (!fileExists(aPath) || !fileExists(bPath)) {
                std::cout << "Skip n=" << size << " because one of the input files is missing\n";
                continue;
            }

            const Matrix left = readMatrix(aPath, size);
            const Matrix right = readMatrix(bPath, size);

            const auto startedAt = std::chrono::high_resolution_clock::now();
            const Matrix result = multiplyMatrices(left, right);
            const auto finishedAt = std::chrono::high_resolution_clock::now();

            saveMatrix(cPath, result);

            const long long elapsedMs =
                std::chrono::duration_cast<std::chrono::milliseconds>(finishedAt - startedAt).count();
            const long long taskVolume = 2LL * size * size * size;

            results.push_back({size, elapsedMs, taskVolume, cPath});

            std::cout << "n=" << size
                      << " | time=" << elapsedMs << " ms"
                      << " | task volume=" << taskVolume << " operations"
                      << " | saved=" << cPath << '\n';
        }

        if (results.empty()) {
            std::cerr << "No matrix pairs were processed\n";
            return 1;
        }

        const std::string reportPath = dataDir + "performance_report.csv";
        saveReport(reportPath, results);
        std::cout << "Report saved to " << reportPath << '\n';
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
