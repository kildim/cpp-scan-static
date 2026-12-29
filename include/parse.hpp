#pragma once

#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <utility>

#include "format_string.hpp"
#include "types.hpp"

namespace stdx::details {

// Шаблонная функция, возвращающая пару позиций в строке с исходными данными,
// соответствующих I-ому плейсхолдеру.
template <int I, format_string fmt, fixed_string source>
consteval auto get_current_source_for_parsing() {
    static_assert(I >= 0 && I < static_cast<int>(fmt.number_placeholders), "Invalid placeholder index");

    constexpr auto to_sv = [](const auto& fs) { return std::string_view(fs.data, fs.size() - 1); };

    constexpr auto fmt_sv = to_sv(fmt.fmt);
    constexpr auto src_sv = to_sv(source);
    constexpr auto& positions = fmt.placeholder_positions;

    // Границы текущего плейсхолдера в формате
    constexpr auto pos_i = positions[I];
    constexpr std::size_t fmt_start = pos_i.first;
    constexpr std::size_t fmt_end = pos_i.second;

    // Находим начало в исходной строке
    constexpr auto src_start = [&] {
        if constexpr (I == 0) {
            return fmt_start;
        } else {
            // Конец предыдущего значения в исходной строке
            constexpr auto prev_bounds = get_current_source_for_parsing<I - 1, fmt, source>();
            const auto prev_end = prev_bounds.second;

            // Разделитель между текущим и предыдущим плейсхолдерами
            constexpr auto prev_fmt_end = positions[I - 1].second;
            constexpr auto sep = fmt_sv.substr(prev_fmt_end + 1, fmt_start - (prev_fmt_end + 1));

            // Ищем разделитель после предыдущего значения
            auto pos = src_sv.find(sep, prev_end);
            return pos != std::string_view::npos ? pos + sep.size() : src_sv.size();
        }
    }();

    // Находим конец в исходной строке
    constexpr auto src_end = [&] {
        // Разделитель после текущего плейсхолдера
        if constexpr (fmt_end == (fmt_sv.size() - 1)) {
            return src_sv.size();
        }
        constexpr auto sep = fmt_sv.substr(
            fmt_end + 1,
            (I < static_cast<int>(fmt.number_placeholders) - 1) ? positions[I + 1].first - (fmt_end + 1)
                                                                : fmt_sv.size() - (fmt_end + 1));
        // Ищем разделитель после текущего значения
        constexpr auto pos = src_sv.find(sep, src_start);
        return pos != std::string_view::npos ? pos : src_sv.size();
    }();

    return std::pair{src_start, src_end};
}

// Возвращает спецификатор формата I-го плейсхолдера, если он задан, иначе '\0'.
template <int I, format_string fmt>
consteval char get_specifier() {
    constexpr auto pos = fmt.placeholder_positions[I];
    constexpr std::string_view sv(fmt.fmt.data, fmt.fmt.size() - 1);
    constexpr auto inner = sv.substr(pos.first + 1, pos.second - pos.first - 1);
    if constexpr (inner.size() >= 2 && inner[0] == '%') {
        return inner[1];
    } else {
        return '\0';
    }
}

// Семейство функций parse_value: преобразование подстроки в конкретный тип.

// Целочисленные типы — через std::from_chars с проверкой полноты разбора.
// Парсинг выполняется в тип без cv-квалификаторов (from_chars не принимает const).
template <std::integral T, fixed_string Sub>
consteval std::expected<std::remove_cv_t<T>, parse_error> parse_value() {
    using value_type = std::remove_cv_t<T>;
    constexpr std::string_view sv(Sub.data, Sub.size() - 1);
    value_type value{};
    const auto [ptr, ec] = std::from_chars(sv.data(), sv.data() + sv.size(), value);
    if (ec != std::errc{}) {
        return std::unexpected(parse_error{"Failed to parse integer"});
    }
    if (ptr != sv.data() + sv.size()) {
        return std::unexpected(parse_error{"Trailing characters after number"});
    }
    return value;
}

// Строковые данные — подстрока как есть. cv-квалификаторы допускаются.
template <typename T, fixed_string Sub>
    requires std::same_as<std::remove_cv_t<T>, std::string_view>
consteval std::expected<std::remove_cv_t<T>, parse_error> parse_value() {
    return std::string_view(Sub.data, Sub.size() - 1);
}

// Проверка совместимости спецификатора формата с целевым типом.
template <char Spec, typename T>
consteval bool specifier_matches() {
    if constexpr (Spec == '\0') {
        return true; // спецификатор не задан — ограничений нет
    } else if constexpr (Spec == 's') {
        return std::same_as<std::remove_cv_t<T>, std::string_view>;
    } else if constexpr (Spec == 'd') {
        return std::integral<std::remove_cv_t<T>> && std::is_signed_v<std::remove_cv_t<T>>;
    } else if constexpr (Spec == 'u') {
        return std::integral<std::remove_cv_t<T>> && std::is_unsigned_v<std::remove_cv_t<T>>;
    } else {
        return false;
    }
}

// Шаблонная функция, выполняющая преобразование исходных данных в конкретный тип
// на основе I-го плейсхолдера. Возвращает значение без cv-квалификаторов
// (результат — prvalue; cv снимается, как и в scan_result).
template <int I, format_string fmt, fixed_string source, typename T>
consteval std::remove_cv_t<T> parse_input() {
    constexpr auto bounds = get_current_source_for_parsing<I, fmt, source>();
    constexpr std::size_t start = bounds.first;
    constexpr std::size_t end = bounds.second;

    // Формируем фиксированную строку из найденных границ
    constexpr auto sub = fixed_string<end - start + 1>{source.data + start, source.data + end};

    // Проверяем, что спецификатор формата совместим с целевым типом
    constexpr char spec = get_specifier<I, fmt>();
    static_assert(specifier_matches<spec, T>(), parse_error{"Specifier is incompatible with the target type"});

    constexpr auto result = parse_value<T, sub>();
    static_assert(result.has_value(), result.error());
    return result.value();
}

} // namespace stdx::details
