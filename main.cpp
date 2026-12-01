#include "race.h"
#include "domino.h"
#include "banker.h"
#include "common.h"

// запускает главное меню или автоматические тесты лабораторной работы
int main(int argc, char* argv[]) {
    try {
        // при наличии параметра запускаем тесты всех заданий
        if (argc == 2 && std::string(argv[1]) == "--test") {
            testRace();
            std::cout << "Задание 1: тесты пройдены.\n";
            testDomino();
            std::cout << "Задание 2: тесты пройдены.\n";
            testBanker();
            std::cout << "Задание 3: тесты пройдены.\n";
            return 0;
        }
        // повторяем выбор задания до выхода пользователя
        while (true) {
            std::cout << "\nЛабораторная работа №4. Вариант 7\n"
                      << "1. Гонка потоков\n2. Домино\n3. Алгоритм банкира\n0. Выход\n";
            int choice = readInt("Выберите задание: ", 0, 3);
            if (choice == 0) return 0;
            try {
                if (choice == 1) runRace();
                if (choice == 2) runDomino();
                if (choice == 3) runBanker();
            } catch (const std::exception& e) {
                std::cerr << "Ошибка: " << e.what() << '\n';
                // восстанавливаем поток ввода после некорректных данных
                if (std::cin.eof()) return 1;
                std::cin.clear();
                std::string line;
                std::getline(std::cin, line);
            }
        }
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << '\n';
        return 1;
    }
}
