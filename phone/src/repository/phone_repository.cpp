#include "../../include/repository/phone_repository.hpp"
#include "../../include/errors.hpp"
#include "../../../beautiful_console/console.hpp"

extern Console console;

Phone* PhoneRepository::FindAPhoneByNumber(str phone_number) {
    std::lock_guard<std::mutex> lock(_mutex);
    const auto it = _phone_dictionary.find(phone_number);
    if (it == _phone_dictionary.end()) {
        console.PrintError("A phone number (" + phone_number + ") does not exist");
        return nullptr;
    }
    return it->second.get();
}
