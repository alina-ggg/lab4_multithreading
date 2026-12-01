#pragma once
#include <iostream>
#include <stdexcept>
#include <string>

// считывает целое число и проверяет его принадлежность заданному диапазону
inline int readInt(const std::string& prompt, int low, int high) {
    std::cout << prompt;
    int value;
    if (!(std::cin >> value) || value < low || value > high)
        throw std::runtime_error("Некорректное число.");
    return value;
}
