#ifndef H_APPLICATION
#define H_APPLICATION

enum class ACTIONS {
    TO_CALL,
    TO_WAIT_INCOMING_EVENT,
    TOP_UP_BALANCE,
    CONFIGURE_DEVICE,
    PRINT_CONFIGURATION,
    OPEN_CHAT_WITH_PEER,
    FINISH_A_CALL,
    EXIT
};

class Application {
public:
    static void run();

private:
    static void PrintHelloMessage();
    static void PrintAvailableActions();
    static ACTIONS _choose_action();
    static void _handle_choice(ACTIONS choice);
};

#endif
