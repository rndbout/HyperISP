// File: print_compat.hpp
// Description: hyperisp::print / hyperisp::println, which forward to C++23 std::print where the
//              standard library has <print> (GCC 14+, Clang/libc++ 18+), and otherwise fall back
//              to std::format (GCC 13, e.g. the default compiler on Ubuntu 24.04)
// Licensed under the GNU General Public License v3.0 (GPL-3.0)

#pragma once

#if __has_include(<print>)

    #include <print>

namespace hyperisp
{
using std::print;
using std::println;
}  // namespace hyperisp

#else

    #include <cstdio>
    #include <format>
    #include <string>
    #include <utility>

namespace hyperisp
{

template <typename... Args>
inline void
print(std::FILE* stream, std::format_string<Args...> fmt, Args&&... args)
{
    const std::string s = std::format(fmt, std::forward<Args>(args)...);
    std::fwrite(s.data(), 1, s.size(), stream);
}

template <typename... Args>
inline void
print(std::format_string<Args...> fmt, Args&&... args)
{
    print(stdout, fmt, std::forward<Args>(args)...);
}

template <typename... Args>
inline void
println(std::FILE* stream, std::format_string<Args...> fmt, Args&&... args)
{
    print(stream, fmt, std::forward<Args>(args)...);
    std::fputc('\n', stream);
}

template <typename... Args>
inline void
println(std::format_string<Args...> fmt, Args&&... args)
{
    println(stdout, fmt, std::forward<Args>(args)...);
}

}  // namespace hyperisp

#endif
