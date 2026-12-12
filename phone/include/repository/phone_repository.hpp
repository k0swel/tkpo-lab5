#ifndef H_PHONE_REPOSITORY
#define H_PHONE_REPOSITORY

#include <map>
#include <mutex>
#include "../phone.hpp"
#include <memory>
class PhoneRepository {
public:
    Phone* FindAPhoneByNumber(str phone_number) noexcept(false);

private:
    std::mutex _mutex;
    std::map<str, std::unique_ptr<Phone>> _phone_dictionary;
};

#endif

