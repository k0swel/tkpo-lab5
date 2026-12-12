#ifndef H_UTILS
#define H_UTILS
#include <string>
#include <uuid/uuid.h>
std::string GenerateUUID()
{
    uuid_t uuid;
    uuid_generate_random(uuid);

    char uuid_str[37]{};
    uuid_unparse_lower(uuid, uuid_str);

    return std::string(uuid_str);
}
#endif