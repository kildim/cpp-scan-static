#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

#include "format_string.hpp"
#include "parse.hpp"
#include "types.hpp"

namespace stdx {

namespace details {

// Допустимые целочисленные типы для сканирования: только 8/16/32/64-битные
// знаковые и беззнаковые из <cstdint>. Проверка идёт по точному совпадению с
// псевдонимами (а не по размеру), чтобы отсечь char, wchar_t, char8_t, bool,
// long long и прочие типы того же размера.
template <typename T>
concept supported_integer = std::same_as<std::remove_cv_t<T>, std::int8_t> ||
                            std::same_as<std::remove_cv_t<T>, std::int16_t> ||
                            std::same_as<std::remove_cv_t<T>, std::int32_t> ||
                            std::same_as<std::remove_cv_t<T>, std::int64_t> ||
                            std::same_as<std::remove_cv_t<T>, std::uint8_t> ||
                            std::same_as<std::remove_cv_t<T>, std::uint16_t> ||
                            std::same_as<std::remove_cv_t<T>, std::uint32_t> ||
                            std::same_as<std::remove_cv_t<T>, std::uint64_t>;

// Концепт, ограничивающий набор типов, с которыми может работать scan.
// Разрешены целые 8/16/32/64-битные и std::string_view (в т.ч. cv-квалифицированные),
// но не ссылки и не std::string.
template <typename T>
concept scannable_type = !std::is_reference_v<T> &&
                         (std::same_as<std::remove_cv_t<T>, std::string_view> || supported_integer<T>);

} // namespace details

// Главная функция: сканирует source по форматирующей строке fmt и конвертирует
// данные в набор объектов типов Ts. Выполняется строго во время компиляции.
template <details::format_string fmt, details::fixed_string source, typename... Ts>
consteval details::scan_result<Ts...> scan() {
    static_assert(sizeof...(Ts) == fmt.number_placeholders,
                  "Number of types must match number of placeholders in the format string");
    static_assert((details::scannable_type<Ts> && ...),
                  "Unsupported type: allowed types are int8/16/32/64, uint8/16/32/64 and std::string_view "
                  "(cv-qualified versions are allowed)");

    return [&]<std::size_t... I>(std::index_sequence<I...>) {
        using result_type = details::scan_result<Ts...>;
        return result_type{
            typename result_type::values_type{details::parse_input<static_cast<int>(I), fmt, source, Ts>()...}};
    }(std::make_index_sequence<sizeof...(Ts)>{});
}

} // namespace stdx
