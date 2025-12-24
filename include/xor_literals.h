#pragma once

#include "XorString.h"

#include <cstddef>
#include <string>

template <std::size_t N>
struct FixedString
{
    char data[N]{};

    consteval FixedString(const char (&str)[N])
    {
        for (std::size_t i = 0; i < N; ++i)
        {
            data[i] = str[i];
        }
    }

    consteval std::size_t size() const { return N - 1; }
};

template <std::size_t N, int K = 0>
struct XorLiteral
{
    XorCompileTime::XorString<N, K, char> value;

    constexpr XorLiteral(const char* str)
        : value(str, std::make_index_sequence<N>{}){}

    operator std::string() { return value.decrypt(); }
    operator const char*() { return value.decrypt(); }
};

template <FixedString Str>
auto operator""_xor()
{
    return XorLiteral<Str.size()>(Str.data);
}
