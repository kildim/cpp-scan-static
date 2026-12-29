#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>

#include <gtest/gtest.h>

#include "scan.hpp"

using namespace stdx;
using namespace stdx::details;

// --- fixed_string ---------------------------------------------------------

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

    // Диапазон длиннее ёмкости — копирование обрезается, без выхода за границы
    constexpr const char* long_s = "hello world";
    constexpr fixed_string<4> e{long_s, long_s + 11};
    static_assert(e.data[0] == 'h' && e.data[2] == 'l' && e.data[3] == '\0');

    SUCCEED();
}

// --- format_string --------------------------------------------------------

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

// --- parse_input ----------------------------------------------------------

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

// --- scan -----------------------------------------------------------------

// 1. Базовый сценарий: спецификаторы d, s, u
TEST(Scan, BasicSpecifiers) {
    constexpr auto result =
        scan<"Values: {%d}, {%s}, {%u}"_fs, fixed_string{"Values: 42, hello, 7"}, int, std::string_view, unsigned>();

    static_assert(std::get<0>(result.values()) == 42);
    static_assert(std::get<1>(result.values()) == "hello");
    static_assert(std::get<2>(result.values()) == 7u);

    SUCCEED();
}

// 2. Плейсхолдеры без спецификаторов
TEST(Scan, WithoutSpecifiers) {
    constexpr auto result = scan<"{} {}"_fs, fixed_string{"10 20"}, int, int>();

    static_assert(std::get<0>(result.values()) == 10);
    static_assert(std::get<1>(result.values()) == 20);

    SUCCEED();
}

// 3. Один плейсхолдер
TEST(Scan, SinglePlaceholder) {
    constexpr auto result = scan<"{%d}"_fs, fixed_string{"123"}, int>();
    static_assert(std::get<0>(result.values()) == 123);

    SUCCEED();
}

// 4. Пустая форматирующая строка без плейсхолдеров
TEST(Scan, NoPlaceholders) {
    constexpr auto result = scan<"no placeholders"_fs, fixed_string{"whatever"}>();
    static_assert(std::tuple_size_v<std::remove_cvref_t<decltype(result.values())>> == 0);

    SUCCEED();
}

// 5. Все поддерживаемые целочисленные типы
TEST(Scan, AllIntegerTypes) {
    constexpr auto result = scan<"{%d} {%d} {%d} {%d} {%u} {%u} {%u} {%u}"_fs,
                                 fixed_string{"-1 -2 -3 -4 5 6 7 8"}, int8_t, int16_t, int32_t, int64_t, uint8_t,
                                 uint16_t, uint32_t, uint64_t>();

    static_assert(std::get<0>(result.values()) == int8_t{-1});
    static_assert(std::get<1>(result.values()) == int16_t{-2});
    static_assert(std::get<2>(result.values()) == int32_t{-3});
    static_assert(std::get<3>(result.values()) == int64_t{-4});
    static_assert(std::get<4>(result.values()) == uint8_t{5});
    static_assert(std::get<5>(result.values()) == uint16_t{6});
    static_assert(std::get<6>(result.values()) == uint32_t{7});
    static_assert(std::get<7>(result.values()) == uint64_t{8});

    SUCCEED();
}

// 6. Граничные значения целых типов
TEST(Scan, IntegerBoundaries) {
    constexpr auto result =
        scan<"{%d} {%d}"_fs, fixed_string{"-2147483648 2147483647"}, int32_t, int32_t>();

    static_assert(std::get<0>(result.values()) == INT32_MIN);
    static_assert(std::get<1>(result.values()) == INT32_MAX);

    SUCCEED();
}

// 7. Строки с пробелами и разделителями
TEST(Scan, StringWithSpaces) {
    constexpr auto result =
        scan<"name: {%s}, age: {%u}"_fs, fixed_string{"name: John Smith, age: 30"}, std::string_view, unsigned>();

    static_assert(std::get<0>(result.values()) == "John Smith");
    static_assert(std::get<1>(result.values()) == 30u);

    SUCCEED();
}

// 8. cv-квалифицированные типы в scan
TEST(Scan, CvQualifiedTypes) {
    constexpr auto result =
        scan<"{%d} {%u}"_fs, fixed_string{"42 7"}, const int, const volatile unsigned>();

    static_assert(std::get<0>(result.values()) == 42);
    static_assert(std::get<1>(result.values()) == 7u);

    SUCCEED();
}

// 8a. cv-квалифицированный std::string_view
TEST(Scan, CvQualifiedStringView) {
    constexpr auto c = scan<"{%s}"_fs, fixed_string{"hi"}, const std::string_view>();
    static_assert(std::get<0>(c.values()) == "hi");

    constexpr auto v = scan<"{%s}"_fs, fixed_string{"yo"}, volatile std::string_view>();
    static_assert(std::get<0>(v.values()) == "yo");

    constexpr auto cv = scan<"{%s}"_fs, fixed_string{"ok"}, const volatile std::string_view>();
    static_assert(std::get<0>(cv.values()) == "ok");

    SUCCEED();
}

// 9. Строковые данные в начале и конце строки
TEST(Scan, StringAtEdges) {
    constexpr auto result =
        scan<"{%s}|{%d}|{%s}"_fs, fixed_string{"abc|5|def"}, std::string_view, int, std::string_view>();

    static_assert(std::get<0>(result.values()) == "abc");
    static_assert(std::get<1>(result.values()) == 5);
    static_assert(std::get<2>(result.values()) == "def");

    SUCCEED();
}

// 10. Значение типа из NTTP можно читать как константу времени компиляции
TEST(Scan, CompileTimeConstant) {
    constexpr auto result = scan<"{%d}"_fs, fixed_string{"100"}, int>();

    // constexpr-значение доступно на этапе компиляции
    constexpr int value = std::get<0>(result.values());
    static_assert(value == 100);

    SUCCEED();
}

// 11. Большие значения uint64_t
TEST(Scan, LargeUnsigned) {
    constexpr auto result =
        scan<"{%u}"_fs, fixed_string{"18446744073709551615"}, uint64_t>();

    static_assert(std::get<0>(result.values()) == UINT64_MAX);

    SUCCEED();
}

// 12. Отрицательные значения int64_t
TEST(Scan, NegativeInt64) {
    constexpr auto result =
        scan<"{%d}"_fs, fixed_string{"-9223372036854775808"}, int64_t>();

    static_assert(std::get<0>(result.values()) == INT64_MIN);

    SUCCEED();
}
