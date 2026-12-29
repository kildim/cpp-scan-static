#pragma once

#include <cstddef>
#include <tuple>

namespace stdx::details {

// Шаблонный класс, хранящий C-style строку фиксированной длины.
// Используется как non-type template parameter для передачи строк в шаблоны.
template <std::size_t N>
struct fixed_string {
    // Единственное поле — C-style массив символов размера N.
    char data[N]{};

    constexpr fixed_string() = default;

    // Конструктор из массива символов, размер которого совпадает с размером класса.
    template <std::size_t M>
        requires(M == N)
    constexpr fixed_string(const char (&str)[M]) {
        for (std::size_t i = 0; i < N; ++i) {
            data[i] = str[i];
        }
    }

    // Конструктор из массива символов, размер которого меньше размера класса.
    template <std::size_t M>
        requires(M < N)
    constexpr fixed_string(const char (&str)[M]) {
        static_assert(M <= N, "Source string is longer than fixed_string capacity");
        for (std::size_t i = 0; i < M; ++i) {
            data[i] = str[i];
        }
    }

    // Конструктор из двух указателей: последовательно копирует данные между ними.
    // Копирование ограничено ёмкостью N (с резервом под нуль-терминатор),
    // чтобы не выйти за границы массива и всегда завершать строку.
    constexpr fixed_string(const char* first, const char* last) {
        std::size_t i = 0;
        for (; first != last && i + 1 < N; ++first, ++i) {
            data[i] = *first;
        }
        if (i < N) {
            data[i] = '\0';
        }
    }

    // Размер строки (включая нуль-терминатор, как и у исходного массива).
    [[nodiscard]] constexpr std::size_t size() const { return N; }
};

// Правило вывода типа: строка выводится в fixed_string соответствующей длины.
template <std::size_t M>
fixed_string(const char (&)[M]) -> fixed_string<M>;

// Шаблонный класс, хранящий fixed_string достаточной длины для хранения ошибки парсинга.
// Наследуется от fixed_string<64>: этого достаточно для самых длинных сообщений
// из get_number_placeholders (например, "'}' hasn't been found in appropriate place").
struct parse_error : fixed_string<64> {
    using fixed_string<64>::fixed_string;

    // Метод data() скрывает одноимённое поле базового класса, чтобы объект
    // удовлетворял требованиям текстового сообщения static_assert (методы data/size).
    [[nodiscard]] constexpr const char* data() const { return fixed_string<64>::data; }

    // Фактическая длина текста ошибки (без хвостовых нулей буфера).
    [[nodiscard]] constexpr std::size_t size() const {
        std::size_t n = 0;
        while (n < fixed_string<64>::size() && fixed_string<64>::data[n] != '\0') {
            ++n;
        }
        return n;
    }
};

// Шаблонный класс для хранения результатов парсинга.
// Хранит кортеж значений указанных типов и предоставляет доступ к ним.
// cv-квалификаторы с элементов снимаются: значение-результат — prvalue,
// а tuple с volatile-элементом не является literal-типом (нельзя хранить в constexpr).
template <typename... Ts>
struct scan_result {
    using values_type = std::tuple<std::remove_cv_t<Ts>...>;

    // Кортеж отсканированных значений.
    values_type values_;

    // Удобный доступ к кортежу результатов.
    [[nodiscard]] constexpr const values_type& values() const { return values_; }
};

} // namespace stdx::details
