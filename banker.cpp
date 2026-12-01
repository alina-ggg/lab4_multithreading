#include "banker.h"
#include "common.h"
#include <vector>

namespace {
using Resources = std::vector<int>;
using Matrix = std::vector<Resources>;

// перечисление возможных результатов запроса ресурсов
enum class RequestResult {
    Granted, ExceedsNeed, NotAvailable, Unsafe
};

// класс для распределения ресурсов по алгоритму банкира
class Banker {
    // доступные ресурсы, максимальные потребности и текущие выделения
    Resources available;
    Matrix maximum;
    Matrix allocation;
public:
    // создаёт банк ресурсов и проверяет корректность исходных данных
    Banker(const Resources& free, const Matrix& max, const Matrix& allocated)
        : available(free), maximum(max), allocation(allocated) {
        if (maximum.empty() || available.empty() || maximum.size() != allocation.size())
            throw std::runtime_error("Некорректные размеры матриц.");
        for (int value : available)
            if (value < 0) throw std::runtime_error("Отрицательное число ресурсов.");
        // проверяем размеры строк и допустимость выделенных ресурсов
        for (std::size_t i = 0; i < maximum.size(); ++i) {
            if (maximum[i].size() != available.size() || allocation[i].size() != available.size())
                throw std::runtime_error("Некорректное число ресурсов.");
            for (std::size_t j = 0; j < available.size(); ++j)
                if (allocation[i][j] < 0 || maximum[i][j] < allocation[i][j])
                    throw std::runtime_error("Allocation не может превышать Max.");
        }
    }

    // вычисляет оставшиеся потребности процессов
    Matrix need() const {
        Matrix result = maximum;
        for (std::size_t i = 0; i < result.size(); ++i)
            for (std::size_t j = 0; j < available.size(); ++j)
                result[i][j] -= allocation[i][j];
        return result;
    }

    // проверяет безопасность состояния и формирует последовательность завершения процессов
    bool safe(Resources& sequence) const {
        sequence.clear();
        Resources work = available;
        Matrix required = need();
        std::vector<bool> finish(maximum.size(), false);
        bool progress;
        // ищем процессы, которым хватает доступных ресурсов
        do {
            progress = false;
            for (std::size_t i = 0; i < maximum.size(); ++i) {
                if (finish[i]) continue;
                bool possible = true;
                for (std::size_t j = 0; j < work.size(); ++j)
                    if (required[i][j] > work[j]) possible = false;
                if (!possible) continue;
                // имитируем завершение процесса и возврат его ресурсов
                for (std::size_t j = 0; j < work.size(); ++j)
                    work[j] += allocation[i][j];
                finish[i] = true;
                sequence.push_back(static_cast<int>(i));
                progress = true;
            }
        } while (progress && sequence.size() < maximum.size());
        return sequence.size() == maximum.size();
    }

    // обрабатывает запрос процесса на дополнительные ресурсы
    RequestResult request(int process, const Resources& requested) {
        if (process < 0 || static_cast<std::size_t>(process) >= maximum.size() ||
            requested.size() != available.size())
            throw std::runtime_error("Некорректный запрос.");
        // проверяем запрос на превышение потребности и доступных ресурсов
        for (std::size_t j = 0; j < requested.size(); ++j) {
            if (requested[j] < 0) throw std::runtime_error("Отрицательный запрос.");
            if (requested[j] > maximum[process][j] - allocation[process][j])
                return RequestResult::ExceedsNeed;
        }
        for (std::size_t j = 0; j < requested.size(); ++j)
            if (requested[j] > available[j]) return RequestResult::NotAvailable;
        // пробно выдаём ресурсы на копии состояния, чтобы при отказе сохранить исходные данные
        Banker trial = *this;
        for (std::size_t j = 0; j < requested.size(); ++j) {
            trial.available[j] -= requested[j];
            trial.allocation[process][j] += requested[j];
        }
        // сохраняем изменения только при безопасном состоянии
        Resources sequence;
        if (!trial.safe(sequence)) return RequestResult::Unsafe;
        available.swap(trial.available);
        allocation.swap(trial.allocation);
        return RequestResult::Granted;
    }

    // выводит состояние ресурсов и результат проверки безопасности
    void display() const {
        auto required = need();
        std::cout << "Available: ";
        for (int value : available) std::cout << value << ' ';
        std::cout << "\nAllocation | Max | Need\n";
        for (std::size_t i = 0; i < maximum.size(); ++i) {
            std::cout << "P" << i << ": ";
            for (int value : allocation[i]) std::cout << value << ' ';
            std::cout << "| ";
            for (int value : maximum[i]) std::cout << value << ' ';
            std::cout << "| ";
            for (int value : required[i]) std::cout << value << ' ';
            std::cout << '\n';
        }
        Resources sequence;
        if (safe(sequence)) {
            std::cout << "Состояние безопасное. Последовательность: ";
            for (int id : sequence) std::cout << 'P' << id << ' ';
            std::cout << '\n';
        } else {
            std::cout << "Состояние небезопасное: полной последовательности нет.\n";
        }
    }
};

// считывает заданное количество ресурсов
Resources inputResources(int count) {
    Resources values(count);
    for (int& value : values) value = readInt("", 0, 100000);
    return values;
}

// создаёт готовый пример для алгоритма банкира
Banker example() {
    return Banker({3, 3, 2},
                  {{7, 5, 3}, {3, 2, 2}, {9, 0, 2}, {2, 2, 2}, {4, 3, 3}},
                  {{0, 1, 0}, {2, 0, 0}, {3, 0, 2}, {2, 1, 1}, {0, 0, 2}});
}
}

// запускает интерактивную работу с алгоритмом банкира
void runBanker() {
    int mode = readInt("1 — ручной ввод, 2 — готовый пример: ", 1, 2);
    int n = 5, m = 3;
    Banker banker = example();
    // при ручном вводе заменяем готовый пример данными пользователя
    if (mode == 1) {
        n = readInt("Число процессов (1-100): ", 1, 100);
        m = readInt("Число типов ресурсов (1-20): ", 1, 20);
        std::cout << "Введите Available (" << m << " чисел): ";
        Resources available = inputResources(m);
        Matrix max(n), allocated(n);
        for (int i = 0; i < n; ++i) {
            std::cout << "Max процесса P" << i << ": ";
            max[i] = inputResources(m);
            std::cout << "Allocation процесса P" << i << ": ";
            allocated[i] = inputResources(m);
        }
        banker = Banker(available, max, allocated);
    }
    banker.display();
    // обрабатываем запросы до выхода пользователя
    while (true) {
        if (readInt("1 — запрос ресурсов, 0 — выход: ", 0, 1) == 0) return;
        int id = readInt("Номер процесса: ", 0, n - 1);
        std::cout << "Введите Request (" << m << " чисел): ";
        auto request = inputResources(m);
        switch (banker.request(id, request)) {
            case RequestResult::Granted: std::cout << "Запрос удовлетворён.\n"; break;
            case RequestResult::ExceedsNeed: std::cout << "Отказ: запрос превышает Need.\n"; break;
            case RequestResult::NotAvailable: std::cout << "Ожидание: недостаточно Available.\n"; break;
            case RequestResult::Unsafe: std::cout << "Отказ: состояние стало бы небезопасным.\n"; break;
        }
        banker.display();
    }
}

// проверяет алгоритм на безопасных и небезопасных состояниях
void testBanker() {
    Banker banker = example();
    Resources sequence;
    if (!banker.safe(sequence) || sequence.size() != 5)
        throw std::runtime_error("Ошибка безопасного состояния.");
    // проверяем разные причины отказа и сохранение состояния после отказа
    auto oldNeed = banker.need();
    if (banker.request(4, {3, 3, 0}) != RequestResult::Unsafe ||
        banker.need() != oldNeed ||
        banker.request(1, {2, 0, 0}) != RequestResult::ExceedsNeed ||
        banker.request(0, {0, 4, 0}) != RequestResult::NotAvailable ||
        banker.request(1, {1, 0, 2}) != RequestResult::Granted ||
        !banker.safe(sequence))
        throw std::runtime_error("Ошибка обработки запроса.");
    Banker unsafe({0}, {{2}, {2}}, {{1}, {1}});
    if (unsafe.safe(sequence)) throw std::runtime_error("Ошибка небезопасного состояния.");
}
