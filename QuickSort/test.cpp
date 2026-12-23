#include "pch.h"
//#define QUICKSORT_TEST
//#define QUICKSORT_BENCH


namespace quicksort_detail {
    constexpr int kInsertionThreshold = 48;

    template <typename T>
    T&& Move(T& value) {
        return static_cast<T&&>(value);
    }

    template <typename T>
    void Swap(T& a, T& b) {
        if (&a == &b) return;
        T temp = Move(a);
        a = Move(b);
        b = Move(temp);
    }

    template <typename T, typename Compare>
    void InsertionSort(T* first, T* last, Compare comp) {
        if (first == last) return;
        for (T* current = first + 1; current < last; ++current) {
            T value = Move(*current);
            T* hole = current;
            while (hole > first && comp(value, *(hole - 1))) {
                *hole = Move(*(hole - 1));
                --hole;
            }
            *hole = Move(value);
        }
    }

    template <typename T, typename Compare>
    T* Partition(T* first, T* last, Compare comp) {
        T* middle = first + (last - first) / 2;
        T* pivot = last - 1;
        if (comp(*middle, *first)) Swap(*middle, *first);
        if (comp(*pivot, *first)) Swap(*pivot, *first);
        if (comp(*pivot, *middle)) Swap(*pivot, *middle);
        Swap(*middle, *pivot);  
        T* left = first;
        T* right = pivot;
        while (left < right) {
            while (left < right && comp(*left, *pivot)) ++left;
            while (left < right && comp(*pivot, *(right - 1))) --right;
            if (left < right) {
                --right;
                if (left == right) break;  
                Swap(*left, *right);
                ++left;
            }
        }
        Swap(*left, *pivot);
        return left;
    }

    template <typename T, typename Compare>
    void QuickSort(T* first, T* last, Compare comp, int threshold) {
        if (first == last) return;
        while (last - first > threshold) {
            T* pivot = Partition(first, last, comp);
            if (pivot - first < last - (pivot + 1)) {
                QuickSort(first, pivot, comp, threshold);
                first = pivot + 1;
            }
            else {
                QuickSort(pivot + 1, last, comp, threshold);
                last = pivot;
            }
        }
        if (last - first > 1) InsertionSort(first, last, comp);
    }

}  // namespace quicksort

template <typename T, typename Compare>
void sort(T* first, T* last, Compare comp) {
    quicksort_detail::QuickSort(first, last, comp,
        quicksort_detail::kInsertionThreshold);
}

#if defined(QUICKSORT_TEST)

#include <functional>
#include <numeric>
#include <random>
#include <string>
#include <vector>

namespace {

    TEST(QuickSortTest, EmptyRange) {
        int value = 42;
        ::sort(&value, &value, std::less<int>());
        EXPECT_EQ(value, 42);
        int* empty = nullptr;
        ::sort(empty, empty, std::less<int>());
    }

    TEST(QuickSortTest, SingleElement) {
        int value = 42;
        ::sort(&value, &value + 1, std::less<int>());
        EXPECT_EQ(value, 42);
    }

    TEST(QuickSortTest, Numbers) {
        int a[] = { 7, -3, 0, 7, -12, 4 };
        ::sort(a, a + 6, std::less<int>());
        const std::vector<int> expected = { -12, -3, 0, 4, 7, 7 };
        EXPECT_EQ(std::vector<int>(a, a + 6), expected);
    }

    TEST(QuickSortTest, Strings) {
        std::vector<std::string> words;
        std::vector<std::string> expected;
        for (int i = 0; i < 80; ++i) {
            words.push_back("pear");
            words.push_back("");
            words.push_back("apple");
        }
        expected.insert(expected.end(), 80, "");
        expected.insert(expected.end(), 80, "apple");
        expected.insert(expected.end(), 80, "pear");
        ::sort(words.data(), words.data() + words.size(), std::less<std::string>());
        EXPECT_EQ(words, expected);
    }

    TEST(QuickSortTest, AlreadySorted) {
        std::vector<int> a(512);
        std::iota(a.begin(), a.end(), -256);
        const auto expected = a;
        ::sort(a.data(), a.data() + a.size(), std::less<int>());
        EXPECT_EQ(a, expected);
    }

    TEST(QuickSortTest, ReverseOrder) {
        std::vector<int> a(512);
        std::iota(a.rbegin(), a.rend(), 0);
        ::sort(a.data(), a.data() + a.size(), std::less<int>());
        for (int i = 0; i < 512; ++i) EXPECT_EQ(a[i], i);
    }

    TEST(QuickSortTest, AllEqual) {
        std::vector<int> a(4096, 8);
        const auto expected = a;
        ::sort(a.data(), a.data() + a.size(), std::less<int>());
        EXPECT_EQ(a, expected);
    }

    TEST(QuickSortTest, DescendingWithDuplicates) {
        std::vector<int> a(300);
        for (int i = 0; i < 300; ++i) a[i] = i % 5;
        ::sort(a.data(), a.data() + a.size(),
            [](const int& x, const int& y) { return x > y; });
        for (int i = 0; i < 300; ++i) EXPECT_EQ(a[i], 4 - i / 60);
    }

    TEST(QuickSortTest, SubrangeAndThresholdBoundaries) {
        const int limit = quicksort_detail::kInsertionThreshold;
        for (int n = limit - 1; n <= limit + 1; ++n) {
            std::vector<int> a(n + 2, -999);
            for (int i = 1; i <= n; ++i) a[i] = n + 1 - i;
            ::sort(a.data() + 1, a.data() + n + 1, std::less<int>());
            EXPECT_EQ(a.front(), -999);
            EXPECT_EQ(a.back(), -999);
            for (int i = 1; i <= n; ++i) EXPECT_EQ(a[i], i);
        }
    }

    struct MoveOnly {
        explicit MoveOnly(int value) : key(value) {}
        MoveOnly(const MoveOnly&) = delete;
        MoveOnly& operator=(const MoveOnly&) = delete;
        MoveOnly(MoveOnly&& other) noexcept : key(other.key) { other.key = -1; }
        MoveOnly& operator=(MoveOnly&& other) noexcept {
            key = other.key;
            other.key = -1;
            return *this;
        }
        int key;
    };

    TEST(QuickSortTest, MoveOnlyElements) {
        std::vector<MoveOnly> a;
        for (int i = 255; i >= 0; --i) a.emplace_back(i);
        ::sort(a.data(), a.data() + a.size(),
            [](const MoveOnly& x, const MoveOnly& y) { return x.key < y.key; });
        for (int i = 0; i < 256; ++i) EXPECT_EQ(a[i].key, i);
    }

    TEST(QuickSortTest, LargeRandomArray) {
        constexpr int kSize = 100000;
        constexpr int kKeys = 1000;
        std::vector<int> a(kSize);
        std::vector<int> counts(kKeys);
        std::mt19937 generator(42);
        for (int& x : a) {
            x = generator() % kKeys;
            ++counts[x];
        }
        ::sort(a.data(), a.data() + a.size(), std::less<int>());
        int index = 0;
        for (int key = 0; key < kKeys; ++key) {
            for (int i = 0; i < counts[key]; ++i) ASSERT_EQ(a[index++], key);
        }
    }

}  // namespace

#elif defined(QUICKSORT_BENCH)

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

namespace {

    constexpr int kRounds = 9;

    // threshold = 0: только вставки. threshold = 1: только QuickSort.
    // При threshold >= 2 работает та же гибридная функция, что и в основном режиме.
    double Measure(const std::vector<int>& input, int n, int threshold) {
        std::vector<int> work = input;
        const int count = static_cast<int>(work.size()) / n;
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < count; ++i) {
            int* first = work.data() + i * n;
            if (threshold == 0) {
                quicksort_detail::InsertionSort(first, first + n, std::less<int>());
            }
            else {
                quicksort_detail::QuickSort(first, first + n, std::less<int>(), threshold);
            }
        }
        const auto stop = std::chrono::steady_clock::now();
        for (int i = 0; i < count; ++i) {
            const int* first = work.data() + i * n;
            if (!std::is_sorted(first, first + n)) std::abort();
        }
        const std::chrono::duration<double, std::nano> elapsed = stop - start;
        return elapsed.count() / count;
    }

    // Один раунд использует одни и те же массивы для всех вариантов.
    // Порядок запуска вариантов меняется от раунда к раунду.
    std::vector<double> MeasureSeries(const char* series, int n, int batch_size,
        const std::vector<int>& thresholds) {
        std::vector<double> medians;
        std::mt19937 generator(2026 + n);
        std::vector<int> input(n * batch_size);
        std::vector<std::vector<double>> times(thresholds.size());
        for (int round = 0; round < kRounds; ++round) {
            for (int& value : input) value = generator() % 1000000;
            for (int j = 0; j < static_cast<int>(thresholds.size()); ++j) {
                const int i = (j + round) % thresholds.size();
                times[i].push_back(Measure(input, n, thresholds[i]));
            }
        }
        for (unsigned i = 0; i < thresholds.size(); ++i) {
            auto& samples = times[i];
            auto median = samples.begin() + kRounds / 2;
            std::nth_element(samples.begin(), median, samples.end());
            std::cout << series << ',' << n << ',' << thresholds[i] << ','
                << *median << '\n';
            medians.push_back(*median / 1000.0);  // Перевод в микросекунды.
        }
        return medians;
    }

    void DrawChart(std::ostream& out, const std::vector<int>& x,
        const std::vector<double>& first, const std::vector<double>& second) {
        const bool hybrid = second.empty();
        double low = 0;
        double high = *std::max_element(first.begin(), first.end());
        if (hybrid) {
            low = *std::min_element(first.begin(), first.end()) * 0.97;
        }
        else {
            high = std::max(high, *std::max_element(second.begin(), second.end()));
        }
        high *= 1.05;
        auto px = [&](double value) { return 100 + 840 * value / x.back(); };
        auto py = [&](double value) { return 350 - 250 * (value - low) / (high - low); };

        out << "<text x='38' y='34' font-size='23' font-weight='bold'>"
            << (hybrid ? "Порог перехода на вставки, 8192 обратно отсортированных int"
                : "Время сортировки случайных массивов int")
            << "</text><text x='38' y='70'>Время, мкс</text>";
        if (!hybrid) {
            out << "<text x='340' y='70' fill='#0867a3'>QuickSort без вставок</text>"
                << "<text x='640' y='70' fill='#bb471a'>Сортировка вставками</text>";
        }
        for (int i = 0; i <= 5; ++i) {
            double value = low + (high - low) * i / 5;
            out << "<path stroke='#d7e1e7' d='M100 " << py(value) << " h840'/>"
                << "<text x='88' y='" << py(value) + 5 << "' text-anchor='end'>"
                << value << "</text>";
        }
        for (int tick = 0; tick <= x.back(); tick += 64) {
            out << "<text x='" << px(tick) << "' y='375' text-anchor='middle'>"
                << tick << "</text>";
        }
        out << "<text x='520' y='405' text-anchor='middle'>"
            << (hybrid ? "Порог, элементов" : "Размер массива, элементов")
            << "</text>";

        //const int limit = quicksort_detail::kInsertionThreshold;
        //out << "<path stroke='#637481' stroke-dasharray='5 4' d='M" << px(limit)
        //    << " 100 v250'/><text x='" << px(limit) + 6
        //    << "' y='116'>Порог " << limit << "</text>";
        auto draw_line = [&](const std::vector<double>& times, const char* color) {
            out << "<polyline fill='none' stroke='" << color << "' stroke-width='3' points='";
            for (unsigned i = 0; i < x.size(); ++i) {
                out << px(x[i]) << ',' << py(times[i]) << ' ';
            }
            out << "'/>";
            for (unsigned i = 0; i < x.size(); ++i) {
                out << "<circle r='3.5' fill='" << color << "' cx='" << px(x[i])
                    << "' cy='" << py(times[i]) << "'/>";
            }
            };
        draw_line(first, "#0867a3");
        if (hybrid) {
            auto best = std::min_element(first.begin(), first.end());
            int index = static_cast<int>(best - first.begin());
            out << "<text x='370' y='70'>Минимум в этом запуске при пороге "
                << x[index] << " (" << *best << " мкс)</text>";
            return;
        }
        draw_line(second, "#bb471a");
        // Оцениваем первое пересечение отрезков между соседними замерами.
        for (unsigned i = 1; i < x.size(); ++i) {
            double before = first[i - 1] - second[i - 1];
            double after = first[i] - second[i];
            if (before > 0 && after <= 0) {
                double fraction = before / (before - after);
                double n = x[i - 1] + fraction * (x[i] - x[i - 1]);
                double time = first[i - 1] + fraction * (first[i] - first[i - 1]);
                out << "<circle r='6' fill='white' stroke='#172f46' stroke-width='3' cx='"
                    << px(n) << "' cy='" << py(time) << "'/>"
                    << "<text x='100' y='438'>Первое пересечение при n ≈ " << n << " </text>";
                return;
            }
        }
        out << "<text x='100' y='438'>В этом диапазоне переход лидерства к QuickSort не обнаружен.</text>";
    }

    bool CompareTimes() {
        const std::vector<int> sizes = { 4, 8, 16, 24, 32, 48, 64, 80, 96, 128, 160,
                                        192, 224, 256, 288, 320, 384, 448, 512 };
        const std::vector<int> thresholds = { 8, 16, 24, 32, 40, 48, 64, 80, 96,
                                             128, 160, 192, 256, 288, 320, 384 };
        std::vector<double> insertion;
        std::vector<double> quick;
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "series,n,threshold,median_ns_per_array\n";
        for (int n : sizes) {
            auto times = MeasureSeries("standalone", n, 65536 / n, { 0, 1 });
            insertion.push_back(times[0]);
            quick.push_back(times[1]);
        }
        auto hybrid = MeasureSeries("hybrid", 8192, 32, thresholds);

        std::ofstream out("quicksort.svg");
        out << std::fixed << std::setprecision(2);
        out << "<svg xmlns='http://www.w3.org/2000/svg' width='1000' height='920' "
            "viewBox='0 0 1000 920' font-family='DejaVu Sans, sans-serif' "
            "font-size='16' fill='#172f46'><rect width='100%' height='100%' fill='white'/>";
        DrawChart(out, sizes, quick, insertion);
        out << "<g transform='translate(0 470)'>";
        DrawChart(out, thresholds, hybrid, {});
        out << "</g></svg>\n";
        out.close();
        return out.good();
    }

}  // namespace

int main() {
    if (!CompareTimes()) {
        std::cerr << "Failed to save the graph\n";
        return 1;
    }
    std::cout << "Graph saved as quicksort.svg\n";
}

#else  // Демонстрация без тестового фреймворка.

#include <iostream>

int main() {
    int values[] = { 7, -3, 2, 7, 0, -9, 4 };
    for (int value : values) std::cout << value << ' ';
    std::cout << '\n';
    ::sort(values, values + 7, [](int a, int b) { return a < b; });
    for (int value : values) std::cout << value << ' ';
    std::cout << '\n';
}

#endif
