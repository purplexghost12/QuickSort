#include "pch.h"

#include <algorithm>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "quickSort.h"

namespace {

    struct Record {
        int priority;
        std::string name;
    };

    void LogInfo(const std::string& message) {
        std::cout << "[   INFO   ] " << message << "\n";
    }

    // Проверка пустого диапазона и нулевых указателей 
    TEST(QuickSortTest, HandlesEmptyAndNull) {
        LogInfo("Проверка безопасности вызова для nullptr и пустого вектора ");
        int* null_ptr = nullptr;
        sort(null_ptr, null_ptr, [](int a, int b) { return a < b; });

        std::vector<int> empty;
        sort(empty.data(), empty.data(), [](int a, int b) { return a < b; });
        EXPECT_TRUE(empty.empty());
        LogInfo("Пустой диапазон и nullptr обработаны без ошибок");
    }

    // Проверка массива из одного элемента
    TEST(QuickSortTest, HandlesSingleElement) {
        LogInfo("Проверка сортировки массива из 1 элемента: {42}");
        int single[1] = { 42 };
        sort(single, single + 1, [](int a, int b) { return a < b; });
        EXPECT_EQ(single[0], 42);
        LogInfo("Одиночный элемент остался без изменений.");
    }

    // Проверка всех малых размеров (включая переход через порог InsertionSort)
    TEST(QuickSortTest, HandlesSmallSizes) {
        LogInfo("Проверка обратно отсортированных массивов размером от 1 до 20");
        for (int n = 1; n <= 20; ++n) {
            std::vector<int> data(n);
            std::iota(data.rbegin(), data.rend(), 0);
            sort(data.data(), data.data() + data.size(),
                [](int a, int b) { return a < b; });
            EXPECT_TRUE(std::is_sorted(data.begin(), data.end()))
                << "Ошибка сортировки при размере n=" << n;
        }
        LogInfo("Все 20 малых размеров отсортированы корректно.");
    }

    // Проверка уже отсортированного, обратного и полностью одинакового массивов
    TEST(QuickSortTest, HandlesSortedReversedAndDuplicates) {
        LogInfo("Проверка уже отсортированного массива (200 элементов)");
        std::vector<int> sorted(200);
        std::iota(sorted.begin(), sorted.end(), 0);
        sort(sorted.data(), sorted.data() + sorted.size(),
            [](int a, int b) { return a < b; });
        EXPECT_TRUE(std::is_sorted(sorted.begin(), sorted.end()));

        LogInfo("Проверка обратно отсортированного массива (200 элементов)");
        std::vector<int> reversed(200);
        std::iota(reversed.rbegin(), reversed.rend(), 0);
        sort(reversed.data(), reversed.data() + reversed.size(),
            [](int a, int b) { return a < b; });
        EXPECT_TRUE(std::is_sorted(reversed.begin(), reversed.end()));

        LogInfo("Проверка массива из 200 одинаковых элементов (значение 42)");
        std::vector<int> all_equal(200, 42);
        sort(all_equal.data(), all_equal.data() + all_equal.size(),
            [](int a, int b) { return a < b; });
        EXPECT_TRUE(std::is_sorted(all_equal.begin(), all_equal.end()));
        LogInfo("Граничные распределения пройдены успешно.");
    }

    // Проверка пользовательского компаратора (сортировка по убыванию)
    TEST(QuickSortTest, SortsDescendingWithCustomComparator) {
        LogInfo("Проверка пользовательского компаратора (по убыванию, a > b)");
        std::vector<int> data = { 3, 1, 4, 1, 5, 9, 2, 6, 5, 3 };
        auto greater = [](int a, int b) { return a > b; };
        sort(data.data(), data.data() + data.size(), greater);
        EXPECT_TRUE(std::is_sorted(data.begin(), data.end(), greater));
        LogInfo("Массив отсортирован по убыванию корректно.");
    }

    // Проверка большого массива с множеством повторяющихся значений
    TEST(QuickSortTest, HandlesLargeArrayWithManyDuplicates) {
        LogInfo("Проверка массива из 20 000 элементов с дубликатами (значения 0..5)");
        std::vector<int> data(20000);
        std::mt19937 rng(99);
        std::uniform_int_distribution<int> dist(0, 5);
        for (int& x : data) x = dist(rng);

        std::vector<int> expected = data;
        std::sort(expected.begin(), expected.end());

        sort(data.data(), data.data() + data.size(),
            [](int a, int b) { return a < b; });
        EXPECT_EQ(data, expected);
        LogInfo("Результат полностью совпадает с std::sort.");
    }

    // Проверка большого случайного массива
    TEST(QuickSortTest, SortsLargeRandomArray) {
        LogInfo("Проверка случайного массива из 50 000 элементов (диапазон -100000..100000)");
        std::vector<int> data(50000);
        std::mt19937 rng(42);
        std::uniform_int_distribution<int> dist(-100000, 100000);
        for (int& x : data) x = dist(rng);

        std::vector<int> expected = data;
        std::sort(expected.begin(), expected.end());

        sort(data.data(), data.data() + data.size(),
            [](int a, int b) { return a < b; });
        EXPECT_EQ(data, expected);

        LogInfo("Результат на 50 000 случайных элементах совпадает с std::sort");
    }

    // Проверка нетривиальных типов: std::string и пользовательской структуры
    TEST(QuickSortTest, SortsStringsAndStructs) {
        LogInfo("Проверка сортировки строк std::string (включая пустую строку)");

        std::vector<std::string> words = { "delta", "alpha", "charlie", "bravo", "" };
        sort(words.data(), words.data() + words.size(),
            [](const std::string& a, const std::string& b) { return a < b; });

        EXPECT_TRUE(std::is_sorted(words.begin(), words.end()));

        LogInfo("Проверка сортировки пользовательских структур Record по полю priority");

        std::vector<Record> records = { { 3, "c" },{ 1, "a" },{ 2, "b" },{ 1, "aa" } };
        auto cmp = [](const Record& a, const Record& b) { return a.priority < b.priority;};
        sort(records.data(), records.data() + records.size(), cmp);

        EXPECT_TRUE(std::is_sorted(records.begin(), records.end(), cmp));
        LogInfo("Строки и структуры отсортированы корректно.");
    }

    // Проверка move семантики на некопируемом типе std::unique_ptr
    TEST(QuickSortTest, SortsMoveOnlyType) {
        LogInfo("Проверка move-семантики на move-only типе std::unique_ptr<int>");
        std::vector<std::unique_ptr<int>> ptrs;
        for (int v : {5, 1, 4, 2, 3, 9, 7, 6, 8, 0}) {
            ptrs.push_back(std::make_unique<int>(v));
        }
        sort(ptrs.data(), ptrs.data() + ptrs.size(),
            [](const std::unique_ptr<int>& a, const std::unique_ptr<int>& b) {
                return *a < *b;
            });
        for (int i = 0; i < static_cast<int>(ptrs.size()); ++i) {
            EXPECT_EQ(*ptrs[i], i);
        }
        LogInfo("Сортировка без единого копирования (только std::move) прошла успешно");
    }

}  // namespace