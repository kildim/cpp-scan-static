#pragma once

#include <array>
#include <cstddef>
#include <expected>
#include <string_view>
#include <utility>

#include "types.hpp"

namespace stdx::details {

// Шаблонный класс для хранения форматирующей строки и её особенностей.
// Параметризован non-type template parameter типа fixed_string.
template <fixed_string Fmt>
class format_string {
public:
    // Доступ к форматирующей строке (NTTP) снаружи класса.
    static constexpr fixed_string fmt = Fmt;

    // Пара позиций (начало '{', конец '}') одного плейсхолдера.
    using placeholder_positions_type = std::pair<std::size_t, std::size_t>;

    // Функция для получения количества плейсхолдеров и проверки корректности
    // форматирующей строки. Возвращает количество плейсхолдеров либо ошибку.
    static consteval std::expected<std::size_t, parse_error> get_number_placeholders() {
        constexpr std::size_t N = fmt.size();
        if (!N) {
            return 0;
        }

        std::size_t placeholder_count = 0;
        std::size_t pos = 0;
        const std::size_t size = N - 1; // -1 для игнорирования нуль-терминатора

        while (pos < size) {
            // Пропускаем все символы до '{'
            if (fmt.data[pos] != '{') {
                ++pos;
                continue;
            }

            // Проверяем незакрытый плейсхолдер
            if (pos + 1 >= size) {
                return std::unexpected(parse_error{"Unclosed last placeholder"});
            }

            // Начало плейсхолдера
            ++placeholder_count;
            ++pos;

            // Проверка спецификатора формата
            if (fmt.data[pos] == '%') {
                ++pos;
                if (pos >= size) {
                    return std::unexpected(parse_error{"Unclosed last placeholder"});
                }

                // Проверяем допустимые спецификаторы (f не поддерживается)
                const char spec = fmt.data[pos];
                constexpr char valid_specs[] = {'d', 'u', 's'};
                bool valid = false;

                for (const char s : valid_specs) {
                    if (spec == s) {
                        valid = true;
                        break;
                    }
                }

                if (!valid) {
                    return std::unexpected(parse_error{"Invalid specifier."});
                }
                ++pos;
            }

            // Проверяем закрывающую скобку
            if (pos >= size || fmt.data[pos] != '}') {
                return std::unexpected(parse_error{"'}' hasn't been found in appropriate place"});
            }
            ++pos;
        }

        return placeholder_count;
    }

    // Количество плейсхолдеров с compile-time-проверкой успешного выполнения
    // get_number_placeholders.
    static constexpr std::size_t number_placeholders = [] {
        constexpr auto result = get_number_placeholders();
        static_assert(result.has_value(), result.error());
        return result.value();
    }();

    // Позиции плейсхолдеров в форматирующей строке.
    static consteval std::array<placeholder_positions_type, number_placeholders> get_placeholder_positions() {
        constexpr std::string_view sv(fmt.data, fmt.size() - 1);
        std::array<placeholder_positions_type, number_placeholders> positions{};

        std::size_t idx = 0;
        std::size_t pos = 0;
        while (pos < sv.size() && idx < number_placeholders) {
            if (sv[pos] != '{') {
                ++pos;
                continue;
            }

            const std::size_t start = pos;
            const std::size_t end = sv.find('}', start + 1);
            positions[idx++] = {start, end};
            pos = end + 1;
        }
        return positions;
    }

    // Позиции плейсхолдеров для удобного доступа.
    static constexpr std::array<placeholder_positions_type, number_placeholders> placeholder_positions =
        get_placeholder_positions();
};

// Пользовательский литерал для преобразования C-style строки в format_string.
template <fixed_string Fmt>
consteval format_string<Fmt> operator""_fs() {
    return {};
}

} // namespace stdx::details
