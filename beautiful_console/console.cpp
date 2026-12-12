#include "./console.hpp"
#include "utils/color.hpp" // Подключаем библиотеку colors.hpp
#include <thread>
#include <string>
#include <limits>

using str = std::string;
Console& Console::ToForeground(ConsoleColor color) {
    this->foreground_color = color;
    return *this;
}

void Console::_print_console(std::string text, bool without_new_line) {
    switch (foreground_color) {
        case ConsoleColor::DEFAULT:
            std::cout << text << (without_new_line ? "" : "\n");
            break;
        case ConsoleColor::WHITE:
            std::cout << colors::white << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::BLUE:
            std::cout << colors::blue << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::RED:
            std::cout << colors::red << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::GREEN:
            std::cout << colors::green << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::YELLOW:
            std::cout << colors::yellow << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        default:
            std::cout << text << (without_new_line ? "" : "\n");
            break;
    }
    this->foreground_color = ConsoleColor::DEFAULT;
}


void Console::_print_error(std::string text, bool without_new_line) {
    switch (foreground_color) {
        case ConsoleColor::DEFAULT:
            // Для цвета по умолчанию просто выводим текст.
            // Манипулятор colors::reset не обязателен, но можно добавить для единообразия.
            std::cerr << text << (without_new_line ? "" : "\n");
            break;
        case ConsoleColor::WHITE:
            std::cerr << colors::white << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::BLUE:
            std::cerr << colors::blue << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::RED:
            std::cerr << colors::red << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::GREEN:
            std::cerr << colors::green << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        case ConsoleColor::YELLOW:
            std::cerr << colors::yellow << text << (without_new_line ? "" : "\n") << colors::reset;
            break;
        default:
            std::cerr << text << (without_new_line ? "" : "\n");
            break;
    }
    // Сброс состояния цвета после вывода, чтобы он не влиял на следующий вывод.
    this->foreground_color = ConsoleColor::DEFAULT;
}

long print_time() {
    auto now = std::chrono::system_clock::now();
// Получаем общее количество наносекунд с эпохи (обычно 1970-01-01 UTC)
auto nanos = std::chrono::duration_cast<std::chrono::nanoseconds>(
    now.time_since_epoch()
).count();
    return nanos;
}

void Console::PrintDebug(std::string text) {
    #ifdef DEBUG
    PrintText(" [DEBUG] " + text);
    #endif
}
void Console::PrintText(std::string text) {
    std::lock_guard<std::mutex> mutex(_mtx);
    #ifdef DEBUG
    ToForeground(ConsoleColor::GREEN)._print_console(str("[thread_id = ") + std::to_string(gettid()) + "; ", true);
    ToForeground(ConsoleColor::GREEN)._print_console(str("timestamp_ns = ") + std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count()) + str("] "), true);
    #endif
    _print_console(text, false);
}

void Console::PrintText(std::string text, bool without_new_line) {
    std::lock_guard<std::mutex> mutex(_mtx);
    _print_console(text, without_new_line);
}

std::string Console::Read(std::string text) {
    {
        #ifdef DEBUG
        ToForeground(ConsoleColor::RED)._print_console(str("[thread_id = ") + std::to_string(gettid()) + "; ", true);
        ToForeground(ConsoleColor::RED)._print_console(str("timestamp_ns = ") + std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count()) + str("] "), true);
        #endif
        _print_console(text + ": ", true);
    }
    std::string input;
    if (!std::getline(std::cin, input)) return {};
    return input;
}


void Console::PrintError(std::string text) {
    std::lock_guard<std::mutex> mutex(_mtx);
    #ifdef DEBUG
    ToForeground(ConsoleColor::RED)._print_error(str("[thread_id = ") + std::to_string(gettid()) + "; ", true);
    ToForeground(ConsoleColor::RED)._print_error(str("timestamp_ns = ") + std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::system_clock::now().time_since_epoch()).count()) + str("] "), true);
    #endif
    ToForeground(ConsoleColor::RED)._print_error("[ERROR] ", 1);
    ToForeground(ConsoleColor::WHITE)._print_error(text, 0);
}

void Console::PrintError(std::string text, bool without_new_line) {
    std::lock_guard<std::mutex> mutex(_mtx);
    _print_error("[ERROR] " + text, without_new_line);
}
