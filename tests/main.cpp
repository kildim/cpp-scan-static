#include <gtest/gtest.h>

#include "scan.hpp"

using namespace stdx::details;

TEST(FixedString, Constructors) {
    // Вывод типа из строкового литерала
    constexpr fixed_string a{"abc"};
    static_assert(a.size() == 4);
    static_assert(a.data[0] == 'a' && a.data[3] == '\0');

    // Конструктор с совпадающим размером
    constexpr fixed_string<4> b{"xyz"};
    static_assert(b.data[1] == 'y');

    // Конструктор с меньшим размером массива
    constexpr fixed_string<10> c{"hi"};
    static_assert(c.size() == 10);
    static_assert(c.data[0] == 'h' && c.data[2] == '\0');

    // Конструктор от двух указателей
    constexpr const char* s = "hello";
    constexpr fixed_string<6> d{s, s + 5};
    static_assert(d.data[4] == 'o' && d.data[5] == '\0');

    SUCCEED();
}
