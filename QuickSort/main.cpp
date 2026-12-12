#include "pch.h"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "quickSort.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

    using Clock = std::chrono::steady_clock;

    // Для удобства генерации данных
    enum class DataPattern {
        kRandom,
        kSorted,
        kReversed,
        kManyDuplicates,
    };

    std::string PatternToString(DataPattern pattern) {
        switch (pattern) {
            case DataPattern::kRandom:
                return "random";
            case DataPattern::kSorted:
                return "sorted";
            case DataPattern::kReversed:
                return "reversed";
            case DataPattern::kManyDuplicates:
                return "duplicates";
            }
        return "unknown";
    }

    std::vector<int> GenerateData(std::size_t size, DataPattern pattern, std::uint32_t seed) {
        std::vector<int> data(size);
        std::mt19937 rng(seed);

        switch (pattern) {
            case DataPattern::kRandom: {
                std::uniform_int_distribution<int> dist(-1000000, 1000000);
                for (int& value : data) value = dist(rng);
                break;
            }
            case DataPattern::kSorted:
                for (std::size_t i = 0; i < size; ++i) data[i] = static_cast<int>(i);
                break;
            case DataPattern::kReversed:
                for (std::size_t i = 0; i < size; ++i) {
                    data[i] = static_cast<int>(size - i);
                }
                break;
            case DataPattern::kManyDuplicates: {
                std::uniform_int_distribution<int> dist(0, 15);
                for (int& value : data) value = dist(rng);
                break;
            }
        }
        return data;
    }

    template <typename SortFn>
    double MeasureMedianUs(const std::vector<int>& source, int runs,
        SortFn sort_fn) {
        std::vector<int> buffer = source;
        sort_fn(buffer.data(), buffer.data() + buffer.size());

        std::vector<double> timings;
        timings.reserve(runs);
        volatile int sink = 0;

        for (int i = 0; i < runs; ++i) {
            buffer = source;
            const auto start = Clock::now();
            sort_fn(buffer.data(), buffer.data() + buffer.size());
            const auto end = Clock::now();

            if (!buffer.empty()) {
                sink ^= buffer[0] ^ buffer.back();
            }
            const double us =
                std::chrono::duration<double, std::micro>(end - start).count();
            timings.push_back(us);
        }
        (void)sink;

        std::sort(timings.begin(), timings.end());
        return timings[timings.size() / 2];
    }

    void RunThresholdExperiment(const std::string& filename) {
        std::ofstream out(filename);
        out << "threshold,time_us\n";

        constexpr std::size_t kArraySize = 100000;
        constexpr int kRuns = 15;
        const auto data = GenerateData(kArraySize, DataPattern::kRandom, 42);
        const std::vector<std::ptrdiff_t> thresholds = {
            0, 4, 8, 12, 16, 20, 24, 32, 48, 64, 96, 128 };

        for (std::ptrdiff_t threshold : thresholds) {
            QuickSorter sorter(threshold);
            const double median_us = MeasureMedianUs(data, kRuns, [&](int* f, int* l) {
                sorter.Sort(f, l, [](int a, int b) { return a < b; });
                });
            out << threshold << "," << median_us << "\n";
        }
    }

    void RunCrossoverExperiment(const std::string& filename, DataPattern pattern) {
        std::ofstream out(filename);
        out << "size,insertion_ns,quicksort_pure_ns\n";

        constexpr int kBatchCount = 500;
        constexpr int kRepeats = 15;
        QuickSorter pure_qsort(0);

        // Начинаем с N = 4, при N <= 3 оба алгоритма сводятся к InsertionSort
        for (std::size_t size = 4; size <= 80; size += 2) {
            // Формируем одинаковый набор массивов для обеих сортировок.
            std::vector<std::vector<int>> datasets;
            datasets.reserve(kBatchCount);
            for (int b = 0; b < kBatchCount; ++b) {
                datasets.push_back(GenerateData(size, pattern, 1000u + b));
            }

            auto measure_batch_ns = [&](auto sort_fn) {
                // Прогрев прогон до замеров
                auto warmup = datasets;
                for (auto& arr : warmup) {
                    sort_fn(arr.data(), arr.data() + arr.size());
                }

                std::vector<double> samples;
                samples.reserve(kRepeats);
                volatile int sink = 0;

                for (int r = 0; r < kRepeats; ++r) {
                    auto work = datasets;  
                    const auto start = Clock::now();
                    for (auto& arr : work) {
                        sort_fn(arr.data(), arr.data() + arr.size());
                    }
                    const auto end = Clock::now();
                    sink ^= work[0][0];

                    const double total_ns = std::chrono::duration<double, std::nano>(end - start).count();
                    samples.push_back(total_ns / kBatchCount);
                }
                (void)sink;

                std::sort(samples.begin(), samples.end());
                return samples[samples.size() / 2];
                };

            const double ins_ns = measure_batch_ns([](int* f, int* l) {
                QuickSorter::InsertionSort(f, l, [](int a, int b) { return a < b; });
                });
            const double qs_ns = measure_batch_ns([&](int* f, int* l) {
                pure_qsort.Sort(f, l, [](int a, int b) { return a < b; });
                });

            out << size << "," << ins_ns << "," << qs_ns << "\n";
        }
    }

    void RunScalingExperiment(const std::string& filename, std::ptrdiff_t best_threshold) {
        std::ofstream out(filename);
        out << "pattern,size,quicksort_opt_us,quicksort_pure_us,std_sort_us\n";

        const std::vector<DataPattern> patterns = {
            DataPattern::kRandom, DataPattern::kSorted, DataPattern::kReversed,
            DataPattern::kManyDuplicates };
        const std::vector<std::size_t> sizes = { 1000, 10000, 50000, 100000, 500000 };
        constexpr int kRuns = 9;

        QuickSorter opt_sorter(best_threshold);
        QuickSorter pure_sorter(0);

        for (DataPattern pattern : patterns) {
            for (std::size_t size : sizes) {
                const auto data = GenerateData(size, pattern, 777);

                const double opt_us = MeasureMedianUs(data, kRuns, [&](int* f, int* l) {
                    opt_sorter.Sort(f, l, [](int a, int b) { return a < b; });
                    });
                const double pure_us = MeasureMedianUs(data, kRuns, [&](int* f, int* l) {
                    pure_sorter.Sort(f, l, [](int a, int b) { return a < b; });
                    });
                const double std_us = MeasureMedianUs(data, kRuns, [](int* f, int* l) {
                    std::sort(f, l, [](int a, int b) { return a < b; });
                    });

                out << PatternToString(pattern) << "," << size << "," << opt_us << ","
                    << pure_us << "," << std_us << "\n";
            }
        }
    }

}  // namespace

int main(int argc, char** argv) {

    #ifdef _WIN32
        SetConsoleOutputCP(CP_UTF8);
    #endif

    // Сохраняем ДО InitGoogleTest, тк Google Test удаляет свои флаги из argc
    // проверка ток тесты ли запускаем или нет
    const bool run_benchmarks = (argc == 1);

    testing::InitGoogleTest(&argc, argv);
    const int result = RUN_ALL_TESTS();

    if (run_benchmarks) {
        int sample[100];
        for (int i = 0; i < 100; ++i)
        {
            sample[i] = 100 - i;
        }
            
        sort(sample, sample + 100, [](int a, int b) { return a < b; });

        std::cout << "\nSample[100] sorted: "
            << (std::is_sorted(sample, sample + 100) ? "OK" : "FAIL") << "\n";

#ifdef NDEBUG
        std::cout << "Running benchmarks...\n";
        RunThresholdExperiment("threshold_bench.csv");
        RunCrossoverExperiment("crossover_reversed.csv", DataPattern::kReversed);
        RunCrossoverExperiment("crossover_random.csv", DataPattern::kRandom);
        RunScalingExperiment("scaling_bench.csv", QuickSorter::kDefaultInsertionThreshold);
        std::cout << "Done. CSV files generated.\n";
#else
        std::cout << "ПОМЕНЯЙ НА Release x64. В debug время будет с погрешностями\n";
#endif
    }

    return result;
}