#pragma once

#include <HUH/concepts.h>
#include <HUH/definitions.h>
#include <format>
#include <string>

#define HUH_ENUM_BIT_OPERATORS(EnumName) \
    HUH_CONSTEXPR_FORCE EnumName operator|(const EnumName lhs,const EnumName rhs) {return static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) | static_cast<std::underlying_type_t<EnumName>>(rhs)); } \
    HUH_CONSTEXPR_FORCE EnumName operator&(const EnumName lhs,const EnumName rhs) {return static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) & static_cast<std::underlying_type_t<EnumName>>(rhs)); } \
    HUH_CONSTEXPR_FORCE EnumName operator^(const EnumName lhs,const EnumName rhs) {return static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) ^ static_cast<std::underlying_type_t<EnumName>>(rhs)); } \
    HUH_CONSTEXPR_FORCE EnumName operator~(const EnumName Enum) {return static_cast<EnumName>(~static_cast<std::underlying_type_t<EnumName>>(Enum)); } \
    HUH_FORCE_INLINE EnumName& operator|=(EnumName& lhs,EnumName rhs) {return lhs = static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) | static_cast<std::underlying_type_t<EnumName>>(rhs)); } \
    HUH_FORCE_INLINE EnumName& operator&=(EnumName& lhs,EnumName rhs) {return lhs = static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) & static_cast<std::underlying_type_t<EnumName>>(rhs)); } \
    HUH_FORCE_INLINE EnumName& operator^=(EnumName& lhs,EnumName rhs) {return lhs = static_cast<EnumName>(static_cast<std::underlying_type_t<EnumName>>(lhs) ^ static_cast<std::underlying_type_t<EnumName>>(rhs)); }

#define HUH_ENUM_CLASS_EQUAL_OPERATOR(EnumName) \
    HUH_CONSTEXPR_FORCE bool operator==(const EnumName lhs, const std::underlying_type_t<EnumName> rhs) {return static_cast<std::underlying_type_t<EnumName>>(lhs) == rhs; } \
    HUH_CONSTEXPR_FORCE bool operator!=(const EnumName lhs, const std::underlying_type_t<EnumName> rhs) {return !(lhs == rhs); }

namespace HUH {

namespace Detail {
void ToString() = delete;

template<HUH::Enum Type>
constexpr decltype(auto) ToStringADLHelper(Type const& value) noexcept(noexcept(ToString(value))) {
    return ToString(value);
}

template<typename>
inline constexpr bool enum_meta_always_false = false;
}// namespace Detail

template<HUH::Enum Type>
struct EnumMeta {

    static constexpr std::string ToString(Type value) noexcept(noexcept(HUH::Detail::ToStringADLHelper(value))) {
        return HUH::Detail::ToStringADLHelper(value);
    }

    static constexpr Type FromString(const std::string& value) noexcept {
        static_assert(HUH::Detail::enum_meta_always_false<Type>, "Unimplemented FromString for this enum type");
        return {};
    }
};
}// namespace HUH

template<HUH::Enum Type>
struct std::formatter<Type> : std::formatter<std::string> {// NOLINT(*-dcl58-cpp)
    auto format(Type const& value, std::format_context& ctx) const {
        std::string text = HUH::EnumMeta<Type>::ToString(value);
        return std::formatter<std::string>::format(text, ctx);
    }
};
