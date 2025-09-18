#pragma once

#include <QString>
#include <stdexcept>

class Failure final : public std::runtime_error
{
public:
    explicit Failure(const char* key, int errorNumber = 0) : std::runtime_error(key), code(errorNumber)
    {
    }

    int code;
};

inline void requireResult(int result, const char* key)
{
    if (result < 0)
        throw Failure(key, -result);
}
