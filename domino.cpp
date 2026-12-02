#include "domino.h"
#include "common.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace {

// структура для хранения двух сторон кости домино
struct Domino {
    int first;
    int second;

    // сравнивает две кости по значениям обеих сторон
    bool operator==(const Domino& other) const {
        return first == other.first && second == other.second;
    }
};

// таблица отметок о наличии костей
using Marks = std::array<std::array<bool, 7>, 7>;

// отмечает имеющиеся кости на заданном участке массива
void mark(const std::vector<Domino>& data, std::size_t begin,
          std::size_t end, Marks& marks) {
    for (std::size_t i = begin; i < end; ++i) {
        // упорядочиваем стороны, чтобы перевёрнутые кости считались одинаковыми
        int a = std::min(data[i].first, data[i].second);
        int b = std::max(data[i].first, data[i].second);
        marks[a][b] = true;
    }
}

// формирует список отсутствующих костей
std::vector<Domino> missing(const Marks& marks) {
    std::vector<Domino> result;

    // перебираем только уникальные сочетания сторон полного набора
    for (int a = 0; a <= 6; ++a) {
        for (int b = a; b <= 6; ++b) {
            if (!marks[a][b]) {
                result.push_back({a, b});
            }
        }
    }

    return result;
}

// ищет отсутствующие кости без использования потоков
std::vector<Domino> sequential(const std::vector<Domino>& data) {
    Marks marks{};
    mark(data, 0, data.size(), marks);

    return missing(marks);
}

// ищет отсутствующие кости с помощью нескольких потоков
std::vector<Domino> parallel(const std::vector<Domino>& data, int count) {
    // каждый поток использует собственную таблицу отметок
    std::vector<Marks> local(count);
    std::vector<std::jthread> threads;
    threads.reserve(count);

    // делим массив на участки и распределяем остаток между первыми потоками
    std::size_t block = data.size() / count;
    std::size_t remainder = data.size() % count;
    std::size_t begin = 0;

    for (int i = 0; i < count; ++i) {
        std::size_t end = begin + block +
                          (static_cast<std::size_t>(i) < remainder);

        threads.emplace_back([&, i, begin, end] {
            mark(data, begin, end, local[i]);
        });

        begin = end;
    }

    // ожидаем завершения всех потоков
    for (auto& thread : threads) {
        thread.join();
    }

    // объединяем таблицы отметок всех потоков
    Marks total{};

    for (const auto& marks : local) {
        for (int a = 0; a <= 6; ++a) {
            for (int b = a; b <= 6; ++b) {
                total[a][b] = total[a][b] || marks[a][b];
            }
        }
    }

    return missing(total);
}

}

// запускает поиск отсутствующих костей и сравнение времени работы
void runDomino() {
    int n = readInt("Количество костей (0-2000000): ", 0, 2000000);
    int count = readInt("Количество потоков (1-64): ", 1, 64);
    int mode = readInt("1 — ручной ввод, 2 — случайное заполнение: ", 1, 2);

    std::vector<Domino> data(n);

    std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> distribution(0, 6);

    // заполняем набор вручную или случайными значениями
    for (int i = 0; i < n; ++i) {
        if (mode == 1) {
            std::cout << "Кость " << i + 1 << ":\n";

            data[i] = {
                readInt("Первая сторона: ", 0, 6),
                readInt("Вторая сторона: ", 0, 6)
            };
        } else {
            data[i] = {
                distribution(generator),
                distribution(generator)
            };
        }
    }

    // измеряем время последовательного и параллельного алгоритмов
    using Clock = std::chrono::steady_clock;

    auto start = Clock::now();
    auto first = sequential(data);
    auto middle = Clock::now();
    auto second = parallel(data, count);
    auto end = Clock::now();

    double t1 =
        std::chrono::duration<double, std::milli>(middle - start).count();

    double t2 =
        std::chrono::duration<double, std::milli>(end - middle).count();

    // проверяем совпадение результатов обоих алгоритмов
    if (first != second) {
        throw std::runtime_error("Результаты не совпали.");
    }

    std::cout << "Без многопоточности: " << t1 << " мс\n"
              << "С многопоточностью: " << t2 << " мс\n"
              << "Не хватает костей: " << second.size() << '\n';

    if (second.empty()) {
        std::cout << "Набор полный.\n";
    }

    // выводим отсутствующие кости
    for (const auto& bone : second) {
        std::cout << '[' << bone.first << '|' << bone.second << "] ";
    }

    std::cout << "\nРезультаты обоих алгоритмов совпадают.\n";
}

// проверяет поиск костей на полном, неполном и пустом наборах
void testDomino() {
    std::vector<Domino> full;

    // формируем полный набор домино
    for (int a = 0; a <= 6; ++a) {
        for (int b = a; b <= 6; ++b) {
            full.push_back({a, b});
        }
    }

    if (!parallel(full, 4).empty() || !sequential(full).empty()) {
        throw std::runtime_error("Ошибка полного набора.");
    }

    // удаляем одну кость и добавляем перевёрнутую уже имеющуюся кость
    full.pop_back();
    full.push_back({6, 0});

    std::vector<Domino> expected{{6, 6}};

    // проверяем неполный и пустой наборы
    if (parallel(full, 5) != expected ||
        sequential(full) != expected ||
        parallel({}, 4).size() != 28 ||
        sequential({}).size() != 28) {
        throw std::runtime_error("Ошибка поиска отсутствующих костей.");
    }
}