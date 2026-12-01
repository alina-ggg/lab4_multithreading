#include "race.h"
#include "common.h"
#include <algorithm>
#include <atomic>
#include <barrier>
#include <condition_variable>
#include <mutex>
#include <random>
#include <semaphore>
#include <thread>
#include <vector>

namespace {
// класс блокировки с активным ожиданием освобождения флага
class SpinLock {
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    // захватывает блокировку, ожидая освобождения флага
    void lock() {
        while (flag.test_and_set(std::memory_order_acquire)) {}
    }
    // освобождает блокировку
    void unlock() { flag.clear(std::memory_order_release); }
};

// класс блокировки с периодической передачей управления другим потокам
class SpinWait {
    std::atomic_flag flag = ATOMIC_FLAG_INIT;
public:
    // захватывает блокировку с ограничением непрерывного активного ожидания
    void lock() {
        int attempts = 0;
        while (flag.test_and_set(std::memory_order_acquire)) {
            // после нескольких попыток уступаем процессор другим потокам
            if (++attempts == 16) {
                std::this_thread::yield();
                attempts = 0;
            }
        }
    }
    // освобождает блокировку
    void unlock() { flag.clear(std::memory_order_release); }
};

// класс блокировки на основе двоичного семафора
class Semaphore {
    std::binary_semaphore semaphore{1};
public:
    // захватывает семафор
    void lock() { semaphore.acquire(); }
    // освобождает семафор
    void unlock() { semaphore.release(); }
};

// класс монитора для синхронизации через мьютекс и условную переменную
class Monitor {
    std::mutex mutex;
    std::condition_variable condition;
    bool busy = false;
public:
    // ожидает освобождения монитора и занимает его
    void lock() {
        std::unique_lock<std::mutex> guard(mutex);
        condition.wait(guard, [this] { return !busy; });
        busy = true;
    }
    // освобождает монитор и уведомляет один ожидающий поток
    void unlock() {
        {
            std::lock_guard<std::mutex> guard(mutex);
            busy = false;
        }
        condition.notify_one();
    }
};

// структура для хранения записи одного символа участником гонки
struct Event {
    int id;
    char symbol;
};

// структура для хранения записей и порядка финиша
struct RaceResult {
    std::vector<Event> events;
    std::vector<int> finish;
};

using Strings = std::vector<std::string>;

// запускает потоки и записывает символы участников
template <typename Step>
RaceResult measure(const Strings& strings, Step step) {
    const int count = static_cast<int>(strings.size());
    const int length = static_cast<int>(strings.front().size());
    RaceResult result;
    // заранее выделяем память для всех записей и результатов финиша
    result.events.resize(count * length);
    result.finish.resize(count);
    std::atomic<int> position{0}, finished{0};
    std::atomic<int> start{0}; // 0 — ожидание, 1 — старт, -1 — отмена
    std::vector<std::jthread> threads;
    threads.reserve(count);
    // создаём потоки, которые ожидают общего сигнала старта
    try {
        for (int id = 0; id < count; ++id) {
            threads.emplace_back([&, id] {
                start.wait(0);
                if (start.load() == -1) return;
                // каждый участник записывает символы своей строки по порядку
                for (char symbol : strings[id]) {
                    step([&] {
                        // атомарно резервируем уникальную позицию для записи символа
                        int index = position.fetch_add(1, std::memory_order_relaxed);
                        result.events[index] = {id, symbol};
                    });
                }
                result.finish[finished.fetch_add(1)] = id;
            });
        }
    } catch (...) {
        // при ошибке создания потока отменяем старт и пробуждаем ожидающие потоки
        start.store(-1);
        start.notify_all();
        throw;
    }
    // даём общий сигнал старта и ожидаем завершения всех участников
    start.store(1);
    start.notify_all();
    for (auto& thread : threads) thread.join();
    return result;
}

// проводит гонку с выбранным типом блокировки
template <typename Lock>
RaceResult lockedRace(const Strings& strings) {
    Lock lock;
    return measure(strings, [&](auto write) {
        std::lock_guard<Lock> guard(lock);
        write();
    });
}

// проводит гонку с синхронизацией участников через барьер
RaceResult barrierRace(const Strings& strings) {
    std::barrier<> barrier(static_cast<int>(strings.size()));
    return measure(strings, [&](auto write) {
        // ожидаем готовности всех участников к записи очередного символа
        barrier.arrive_and_wait();
        // барьер не обеспечивает взаимного исключения, поэтому индекс резервируется атомарно
        write();
        // ожидаем завершения записи всеми участниками перед следующим шагом
        barrier.arrive_and_wait();
    });
}

// структура для хранения названия метода и указателя на функцию гонки
struct Method {
    const char* name;
    RaceResult (*run)(const Strings&);
};

// таблица используемых способов синхронизации
const Method methods[] = {
    {"Mutex", lockedRace<std::mutex>},
    {"Semaphore", lockedRace<Semaphore>},
    {"Barrier", barrierRace},
    {"SpinLock", lockedRace<SpinLock>},
    {"SpinWait", lockedRace<SpinWait>},
    {"Monitor", lockedRace<Monitor>}
};

// проверяет сохранность символов и корректность порядка финиша
void check(const Strings& strings, const RaceResult& result) {
    Strings restored(strings.size());
    for (const Event& e : result.events) {
        if (e.id < 0 || e.id >= static_cast<int>(strings.size()))
            throw std::runtime_error("Ошибка индекса участника.");
        restored[e.id] += e.symbol;
    }
    if (restored != strings) throw std::runtime_error("Потеря символов.");
    // проверяем, что каждый участник присутствует в порядке финиша ровно один раз
    auto finish = result.finish;
    std::sort(finish.begin(), finish.end());
    for (int i = 0; i < static_cast<int>(finish.size()); ++i)
        if (finish[i] != i) throw std::runtime_error("Ошибка порядка финиша.");
}
}

// демонстрирует работу способов синхронизации потоков
void runRace() {
    int count = readInt("Число потоков (1-32): ", 1, 32);
    int length = readInt("Символов на поток (1-10000): ", 1, 10000);
    Strings strings(count, std::string(length, ' '));
    // генерируем строки из печатных символов ASCII
    std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<int> ascii(32, 126);
    for (auto& str : strings)
        for (char& c : str) c = static_cast<char>(ascii(generator));
    std::cout << "Первые символы участников:\n";
    for (int i = 0; i < count; ++i)
        std::cout << "Поток " << i + 1 << ": " << strings[i].substr(0, 40) << '\n';
    std::cout << "\nРезультаты гонки для каждого примитива\n";
    for (const Method& method : methods) {
        RaceResult result = method.run(strings);
        check(strings, result);
        std::cout << "\n" << method.name << ":\n";
        std::cout << "  Порядок финиша: ";
        for (int id : result.finish) std::cout << id + 1 << ' ';
        std::cout << "| победитель: " << result.finish.front() + 1 << '\n';
        std::cout << "  Первые записи (поток:символ): ";
        for (std::size_t i = 0; i < std::min<std::size_t>(40, result.events.size()); ++i)
            std::cout << result.events[i].id + 1 << ':' << result.events[i].symbol << ' ';
        std::cout << '\n';
        std::cout << "  Записано символов: " << result.events.size()
                  << ", все символы сохранены\n";
    }
    std::cout << "\nДля замеров Stopwatch и BenchmarkDotNet выйдите из меню и выполните:\n"
              << "make benchmark THREADS=" << count << " SYMBOLS=" << length << '\n';
}

// интерфейс для вызова той же гонки из измерительного модуля на C#
extern "C" int run_native_race(int method, int count, int length,
                              const char* symbols, int verify) noexcept {
    if (method < 0 || method >= 6 || count < 1 || count > 32 ||
        length < 1 || length > 10000 || symbols == nullptr)
        return -1;
    try {
        // восстанавливаем строки из одинаковых исходных данных для всех примитивов
        Strings strings;
        strings.reserve(count);
        for (int i = 0; i < count; ++i)
            strings.emplace_back(symbols + i * length, length);
        RaceResult result = methods[method].run(strings);
        // проверка выполняется отдельно от измеряемых запусков
        if (verify) check(strings, result);
        return static_cast<int>(result.events.size());
    } catch (...) {
        // исключения C++ не должны выходить за границу вызова из C#
        return -1;
    }
}

// проверяет каждый способ синхронизации на одном и нескольких потоках
void testRace() {
    for (const Method& method : methods) {
        for (const Strings& strings : {Strings{"ABC"}, Strings{"ABC", "xyz", "123"}})
            check(strings, method.run(strings));
    }
}
