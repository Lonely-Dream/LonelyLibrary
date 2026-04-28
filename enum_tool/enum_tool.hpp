#ifndef ENUM_TOOL_HPP_
#define ENUM_TOOL_HPP_
#pragma once

#include <array>
#include <cstddef>
#include <string_view>
#include <type_traits>


/// @brief 
/// @tparam EnumType 
/// @tparam value 
/// @return 
/// @note 有效枚举值返回:constexpr auto GetRawName() [with EnumType = Color; EnumType value = Color::Red]
/// @note 无效枚举值返回:constexpr auto GetRawName() [with EnumType = Color; EnumType value = (Color)-3]
template<typename EnumType, EnumType value>
constexpr auto GetRawName()
{
#if defined(__clang__) || defined(__GNUC__)
    return std::string_view{ &__PRETTY_FUNCTION__[0] };
#elif defined(_MSC_VER)
    return std::string_view{ &__FUNCSIG__[0] };
#else
    static_assert(false, "Unsupported compiler");
#endif
}

template<typename EnumType, EnumType value>
constexpr std::string_view GetEnumValueFullName()
{
    constexpr std::string_view raw_name = GetRawName<EnumType, value>();
    const auto start_pos = raw_name.find_last_of(" ") + 1;
    const auto end_pos = raw_name.length() - 1;
    return raw_name.substr(start_pos, end_pos - start_pos);
}

template<typename EnumType, EnumType value>
constexpr std::string_view GetEnumValueShortName()
{
    constexpr std::string_view enum_value_full_name = GetEnumValueFullName<EnumType, value>();
    const auto start_pos = enum_value_full_name.find_last_of(":") + 1;
    return enum_value_full_name.substr(start_pos);
}

template<typename EnumType, typename T, T value>
constexpr bool IsValidEnum()
{
    constexpr auto name = GetEnumValueFullName<EnumType, static_cast<EnumType>(value)>();
    return !name.empty() && name[0] != '(';
}

template<
    typename EnumType,
    EnumType default_value,
    typename BaseType = std::underlying_type_t<EnumType>,
    BaseType min = 0, BaseType max = 255
>
struct EnumInfo {
    static_assert(std::is_enum_v<EnumType>, "EnumInfo requires an enum type");
    static_assert(std::is_integral_v<BaseType>, "BaseType must be an integral type");
    static_assert(min <= max, "EnumInfo requires min <= max");

    static constexpr std::string_view ToString(EnumType value)
    {
        const BaseType raw = static_cast<BaseType>(value);
        if (raw < min || raw > max) {
            return "<unknown>";
        }
        const std::size_t idx = static_cast<std::size_t>(raw - min);
        return kIsValid[idx] ? kNames[idx] : "<unknown>";
    }

    static constexpr EnumType FromUnderlying(BaseType data)
    {
        if (data < min || data > max) {
            return default_value;
        }
        const std::size_t idx = static_cast<std::size_t>(data - min);
        if (!kIsValid[idx]) {
            return default_value;
        }
        return static_cast<EnumType>(data);
    }
private:
    static constexpr std::size_t kCount = static_cast<std::size_t>(max - min + 1);

    template<std::size_t... I>
    static constexpr auto BuildNames(std::index_sequence<I...>)
    {
        return std::array<std::string_view, kCount>{
            (IsValidEnum<EnumType, BaseType, static_cast<BaseType>(min + static_cast<BaseType>(I))>()
                ? GetEnumValueShortName<EnumType, static_cast<EnumType>(min + static_cast<BaseType>(I))>()
                : std::string_view{"<unknown>"})...
        };
    }

    template<std::size_t... I>
    static constexpr auto BuildValidMap(std::index_sequence<I...>)
    {
        return std::array<bool, kCount>{
            IsValidEnum<EnumType, BaseType, static_cast<BaseType>(min + static_cast<BaseType>(I))>()...
        };
    }

    static constexpr auto kNames = BuildNames(std::make_index_sequence<kCount>{});
    static constexpr auto kIsValid = BuildValidMap(std::make_index_sequence<kCount>{});
};

#endif
