#include "../../include/repository/phone_repository.hpp"
#include "../../include/errors.hpp"
Phone& PhoneRepository::FindAPhoneByNumber(str phone_number) noexcept(false) {
    _mutex.lock();
    auto iterator = _phone_dictionary.find(phone_number);
    if (*iterator == *_phone_dictionary.end()) {
        _mutex.unlock();
        #define BYTE 1
        char error_buffer[512* BYTE];
        sprintf_s(error_buffer, "A phone number %s does not exists", phone_number.c_str());
        throw PhoneRepositoryErrors::PhoneDoesNotExistsError(error_buffer);
    }
    _mutex.unlock();
    return iterator->second.operator*();
}