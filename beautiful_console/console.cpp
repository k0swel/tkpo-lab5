#include "./console.hpp"
#include "utils/color.hpp"


Console Console::ToForeground(ConsoleColor color) {
        this->foreground_color = color;
        return *this;
}

void Console::_print_text(std::string text, bool end_line) {
    switch (foreground_color) {
        case ConsoleColor::DEFAULT:
            std::cout << text.c_str() << std::endl;
            break;
        case ConsoleColor::WHITE:
            std::cout << dye::white(text.c_str()) << (end_line ? "\n" : " ");
            break;
        case ConsoleColor::BLUE:
            std::cout << dye::blue(text.c_str()) << (end_line ? "\n" : " ");
            break;
        case ConsoleColor::RED:
            std::cout << dye::red(text.c_str()) << (end_line ? "\n" : " ");
            break;
        case ConsoleColor::GREEN:
            std::cout << dye::green(text.c_str()) << (end_line ? "\n" : " ");
            break;
        case ConsoleColor::YELLOW:
            std::cout << dye::yellow(text.c_str()) << (end_line ? "\n" : " ");
            break;
        default:
            std::cout << text.c_str() << (end_line ? "\n" : " ");
            break;
    }
    this->foreground_color = ConsoleColor::DEFAULT;
}

void Console::PrintText(std::string text) {
    _print_text(text, true);
}

void Console::PrintText(std::string text, bool new_line) {
    _print_text(text, new_line);
}

std::string Console::Read(std::string text) {
    _print_text(text + ": ", false);
    #define KBYTE 1024
    char buffer[1 * KBYTE] {"\0"};
    scanf_s("%s", buffer);
    return std::string(buffer);
}