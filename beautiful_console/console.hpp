#ifndef H_CONSOLE_HPP
#define H_CONSOLE_HPP
#include <string>


enum class ConsoleColor {
    DEFAULT,
    WHITE,
    BLUE,
    RED,
    GREEN,
    YELLOW,
};

class Console {
public:
    Console ToForeground(ConsoleColor color);
    void PrintText(std::string text);
    void PrintText(std::string text, bool new_line);
    std::string Read(std::string text);
private:
    void _print_text(std::string text, bool end_line);
    ConsoleColor foreground_color = ConsoleColor::DEFAULT;
};

#endif
