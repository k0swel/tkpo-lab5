#ifndef LAB5_CONSOLE_HPP
#define LAB5_CONSOLE_HPP
#include <iostream>
#include <mutex>
#include <string>
enum class ConsoleColor { DEFAULT, WHITE, BLUE, RED, GREEN, YELLOW };
class Console {
public:
    Console& ToForeground(ConsoleColor color);
    void PrintText(std::string text);
    void PrintText(std::string text, bool without_new_line);
    void PrintError(std::string text);
    void PrintError(std::string text, bool without_new_line);
    void PrintDebug(std::string text);
    std::string Read(std::string text);
private:
    void _print_console(std::string text, bool without_new_line);
    void _print_error(std::string text, bool without_new_line);
    ConsoleColor foreground_color{ConsoleColor::DEFAULT};
    std::mutex _mtx;
};
#endif
