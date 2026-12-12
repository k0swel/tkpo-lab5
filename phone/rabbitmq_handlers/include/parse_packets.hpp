#ifndef H_PARSE_PACKETS
#define H_PARSE_PACKETS
#include <string>
#include <chrono>
#include <cstdint>
#include <nlohmann/json.hpp>
using json = nlohmann::json;
using PhoneNumber = std::string;
using timestamp = std::chrono::system_clock::time_point;
struct IncomingCallPacket {
    PhoneNumber from;
    timestamp time_send;
};

struct TheVerdictnOnTheCallProposalPacket {
    PhoneNumber from;
    timestamp time_send;
    std::string value;
};

struct ErrorMessagePacket {
    PhoneNumber from;
    timestamp time_send;
    std::string value;
};

inline IncomingCallPacket parse_incoming_call_packet(const char* data, size_t size) {
    // вся дата в джсон
    std::string json_str = std::string(data, size);
    json j = json::parse(json_str);
    timestamp tp = std::chrono::system_clock::from_time_t(j["timestamp"].get<std::uint64_t>()); //time point
    return IncomingCallPacket {.from = j["from"], .time_send = tp};
}

inline TheVerdictnOnTheCallProposalPacket parse_the_verdict_of_the_call_proposal_packet(const char* data, size_t size) {
    // вся дата в джсон
    std::string json_str = std::string(data, size);
    json j = json::parse(json_str);
    timestamp tp = std::chrono::system_clock::from_time_t(j["timestamp"].get<std::uint64_t>()); //time point
    return TheVerdictnOnTheCallProposalPacket{.from = j["from"], .time_send = tp, .value = j.value("value", j.value("text", std::string{}))};

}

inline ErrorMessagePacket parse_error_message(const char* data, size_t size) {
    // вся дата в джсон
    std::string json_str = std::string(data, size);
    json j = json::parse(json_str);
    timestamp tp = std::chrono::system_clock::from_time_t(j["timestamp"].get<std::uint64_t>()); //time point
    return ErrorMessagePacket{.from = j["from"], .time_send = tp, .value = j.value("value", j.value("text", std::string{}))};

}



#endif
