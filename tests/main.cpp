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

TEST(FormatString, Placeholders) {
    using fmt = decltype("Hello {} {%s} {%u}"_fs);

    static_assert(fmt::number_placeholders == 3);
    static_assert(fmt::placeholder_positions[0] == std::pair<std::size_t, std::size_t>{6, 7});
    static_assert(fmt::placeholder_positions[1] == std::pair<std::size_t, std::size_t>{9, 12});
    static_assert(fmt::placeholder_positions[2] == std::pair<std::size_t, std::size_t>{14, 17});

    // Нет плейсхолдеров
    static_assert(decltype("plain"_fs)::number_placeholders == 0);

    // Доступ к NTTP снаружи
    static_assert(decltype("ab"_fs)::fmt.data[0] == 'a');

    SUCCEED();
}

TEST(ParseInput, Values) {
    constexpr auto fmt = "a:{%d} b:{%s} c:{%u}"_fs;
    constexpr fixed_string src{"a:42 b:hi c:7"};

    static_assert(parse_input<0, fmt, src, int>() == 42);
    static_assert(parse_input<1, fmt, src, std::string_view>() == "hi");
    static_assert(parse_input<2, fmt, src, unsigned>() == 7u);

    // cv-квалифицированные типы
    static_assert(parse_input<0, fmt, src, const int>() == 42);
    static_assert(parse_input<0, fmt, src, const volatile int>() == 42);

    SUCCEED();
}

TEST(Scan, Basic) {
    constexpr auto result = stdx::scan<"Values: {%d}, {%s}, {%u}"_fs, fixed_string{"Values: 42, hello, 7"}, int,
                                       std::string_view, unsigned>();

    static_assert(std::get<0>(result.values()) == 42);
    static_assert(std::get<1>(result.values()) == "hello");
    static_assert(std::get<2>(result.values()) == 7u);

    SUCCEED();
}
