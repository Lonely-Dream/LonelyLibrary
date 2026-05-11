#ifndef ENUM_TOOL_HPP_
#define ENUM_TOOL_HPP_
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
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

template<
    typename EnumType,
    EnumType default_value,
    typename BaseType = std::underlying_type_t<EnumType>,
    BaseType min = static_cast<BaseType>(0),
    BaseType max = static_cast<BaseType>(255)
>
struct EnumInfo {
    static_assert(std::is_enum_v<EnumType>, "EnumInfo requires an enum type");
    static_assert(std::is_integral_v<BaseType>, "BaseType must be an integral type");
    static_assert(min <= max, "EnumInfo requires min <= max");

    static constexpr bool IsValid(BaseType data)
    {
        if (IsOutOfRange(data)) {
            return false;
        }
        const std::size_t idx = ToIndex(data);
        return kIsValid[idx];
    }

    static constexpr std::string_view ToString(EnumType value)
    {
        const BaseType raw = static_cast<BaseType>(value);
        if (IsOutOfRange(raw)) {
            return kUnknownName;
        }
        const std::size_t idx = ToIndex(raw);
        return kIsValid[idx] ? kNames[idx] : kUnknownName;
    }

    static constexpr EnumType FromUnderlying(BaseType data)
    {
        if (IsOutOfRange(data)) {
            return default_value;
        }
        const std::size_t idx = ToIndex(data);
        if (!kIsValid[idx]) {
            return default_value;
        }
        return static_cast<EnumType>(data);
    }

    static constexpr BaseType ToUnderlying(EnumType value)
    {
        return static_cast<BaseType>(value);
    }
private:
    using CompareType = std::conditional_t<std::is_signed_v<BaseType>, std::intmax_t, std::uintmax_t>;
    static constexpr std::string_view kUnknownName{ "<unknown>" };

    static constexpr CompareType ToCompare(BaseType value)
    {
        return static_cast<CompareType>(value);
    }

    static constexpr bool IsOutOfRange(BaseType value)
    {
        const CompareType current = ToCompare(value);
        return (current < ToCompare(min)) || (current > ToCompare(max));
    }

    static constexpr std::size_t ToIndex(BaseType value)
    {
        return static_cast<std::size_t>(ToCompare(value) - ToCompare(min));
    }

    template<std::size_t I>
    static constexpr BaseType ValueAt()
    {
        return static_cast<BaseType>(ToCompare(min) + static_cast<CompareType>(I));
    }

    static constexpr std::size_t kCount =
        static_cast<std::size_t>((ToCompare(max) - ToCompare(min)) + static_cast<CompareType>(1));

    template<typename T, T value>
    static constexpr bool IsValidEnum()
    {
        constexpr auto name = GetEnumValueFullName<EnumType, static_cast<EnumType>(value)>();
        return name.find('(') == std::string_view::npos;
    }

    template<std::size_t... I>
    static constexpr auto BuildNames(std::index_sequence<I...>)
    {
        return std::array<std::string_view, kCount>{
            (IsValidEnum<BaseType, ValueAt<I>()>()
                ? GetEnumValueShortName<EnumType, static_cast<EnumType>(ValueAt<I>())>()
                : kUnknownName)...
        };
    }

    template<std::size_t... I>
    static constexpr auto BuildValidMap(std::index_sequence<I...>)
    {
        return std::array<bool, kCount>{
            IsValidEnum<BaseType, ValueAt<I>()>()...
        };
    }

    static constexpr auto kNames = BuildNames(std::make_index_sequence<kCount>{});
    static constexpr auto kIsValid = BuildValidMap(std::make_index_sequence<kCount>{});
};

#endif
