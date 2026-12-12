#ifndef QUICKSORT_H_
#define QUICKSORT_H_

#include <cstddef>
#include <utility>

class QuickSorter {
public:
    static constexpr std::ptrdiff_t kDefaultInsertionThreshold = 16;

    explicit QuickSorter(std::ptrdiff_t insertion_threshold = kDefaultInsertionThreshold) : insertion_threshold_(insertion_threshold) {}

    template <typename T, typename Compare>
    void Sort(T* first, T* last, Compare comp) const {
        if (first == nullptr || last == nullptr || last - first <= 1) {
            return;
        }
        SortRange(first, last, comp);
    }

    template <typename T, typename Compare>
    static void InsertionSort(T* first, T* last, Compare comp) {
        if (first == nullptr || last == nullptr || last - first <= 1) {
            return;
        }
        for (T* it = first + 1; it < last; ++it) {
            if (comp(*it, *(it - 1))) {
                T value = std::move(*it);
                T* hole = it;
                do {
                    *hole = std::move(*(hole - 1));
                    --hole;
                } while (hole > first && comp(value, *(hole - 1)));
                *hole = std::move(value);
            }
        }
    }

private:
    std::ptrdiff_t insertion_threshold_;

    template <typename T>
    static void MoveSwap(T& a, T& b) {
        if (&a == &b) {
            return;
        }
        T temp = std::move(a);
        a = std::move(b);
        b = std::move(temp);
    }

    // Хоар с медианой из трех
    template <typename T, typename Compare>
    static T* Partition(T* first, T* last, Compare comp) {
        T* last_elem = last - 1;
        T* mid = first + (last - first) / 2;

        if (comp(*mid, *first)) {
            MoveSwap(*first, *mid);
        }
        if (comp(*last_elem, *first)) {
            MoveSwap(*first, *last_elem);
        }
        if (comp(*last_elem, *mid)) {
            MoveSwap(*mid, *last_elem);
        }

        T* pivot = last - 2;
        MoveSwap(*mid, *pivot);

        T* left = first;
        T* right = pivot;
        while (true) {
            while (comp(*(++left), *pivot)) {
            }
            while (comp(*pivot, *(--right))) {
            }
            if (left >= right) {
                break;
            }
            MoveSwap(*left, *right);
        }

        MoveSwap(*left, *pivot);
        return left;
    }

    template <typename T, typename Compare>
    void SortRange(T* first, T* last, Compare comp) const {
        while (last - first > insertion_threshold_) {
            if (last - first <= 3) {
                InsertionSort(first, last, comp);
                return;
            }
            T* pivot = Partition(first, last, comp);
            const std::ptrdiff_t left_size = pivot - first;
            const std::ptrdiff_t right_size = last - (pivot + 1);

            if (left_size < right_size) {
                SortRange(first, pivot, comp);
                first = pivot + 1;
            }
            else {
                SortRange(pivot + 1, last, comp);
                last = pivot;
            }
        }
        InsertionSort(first, last, comp);
    }
};

// Для вызова sort напрямую
template <typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
    QuickSorter sorter;
    sorter.Sort(first, last, comp);
}

#endif  // QUICKSORT_H_