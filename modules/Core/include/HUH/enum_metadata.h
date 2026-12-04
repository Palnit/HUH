#pragma once

#include "HUH/concepts.h"

#include <HUH/enum_define.h>
#include <HUH/macro_programing.h>

#define HUH_ENUM_STRING_CASE(Enum, x) \
    case Enum::x: return #x;

#define HUH_ENUM_TO_STRING_IMP_CONSTEXPR(Enum, ...)                      \
    static HUH_CONSTEXPR_FORCE std::string ToString(Enum value) noexcept \
    {                                                                    \
        switch (value)                                                   \
        {                                                                \
            HUH_FOR_EACH_CTX(                                            \
                HUH_ENUM_STRING_CASE, Enum, __VA_ARGS__                  \
            )                                                            \
            default:                                                     \
            return {};                                                   \
        }                                                                \
    }

#define HUH_ENUM_TO_STRING_IMP(Enum, ...)                          \
    std::string HUH::EnumMeta<Enum>::ToString(Enum value) noexcept \
    {                                                              \
        switch (value)                                             \
        {                                                          \
            HUH_FOR_EACH_CTX(                                      \
                HUH_ENUM_STRING_CASE, Enum, __VA_ARGS__            \
            )                                                      \
            default:                                               \
            return {};                                             \
        }                                                          \
    }

#define HUH_ENUM_STRING_IF(Enum, x) \
    if (value == #x) {              \
        return Enum::x;             \
    }

#define HUH_ENUM_FROM_STRING_IMP_CONSTEXPR(Enum, ...)                             \
    static HUH_CONSTEXPR_FORCE Enum FromString(const std::string& value) noexcept \
    {                                                                             \
        HUH_FOR_EACH_CTX(                                                         \
            HUH_ENUM_STRING_IF, Enum, __VA_ARGS__                                 \
        )                                                                         \
        return {};                                                                \
    }

#define HUH_ENUM_FROM_STRING_IMP(Enum, ...)                                 \
    Enum HUH::EnumMeta<Enum>::FromString(const std::string& value) noexcept \
    {                                                                       \
        HUH_FOR_EACH_CTX(                                                   \
            HUH_ENUM_STRING_IF, Enum, __VA_ARGS__                           \
        )                                                                   \
        return {};                                                          \
    }

#define HUH_ENUM_VALUE(Enum, x) Enum::x,

#define HUH_ENUM_META_DEFINE(Enum)                                 \
    namespace HUH {                                                \
    template<>                                                     \
    struct EnumMeta<Enum> {                                        \
         using Type = Enum;                                        \
                                                                   \
        static const Type Values[];                                \
        static const std::size_t Count;                            \
                                                                   \
        static std::string ToString(Enum value) noexcept;          \
        static Enum FromString(const std::string& value) noexcept; \
    };                                                             \
    }

#define HUH_ENUM_META_FULL(Enum, ...)                           \
    namespace HUH {                                             \
    template<>                                                  \
    struct EnumMeta<Enum> {                                     \
         using Type = Enum;                                     \
                                                                \
        inline static constexpr Type Values[] =                 \
        {                                                       \
            HUH_FOR_EACH_CTX(HUH_ENUM_VALUE, Enum, __VA_ARGS__) \
        };                                                      \
                                                                \
        static constexpr std::size_t Count =                    \
            sizeof(Values) / sizeof(Values[0]);                 \
                                                                \
        HUH_ENUM_TO_STRING_IMP_CONSTEXPR(Enum, __VA_ARGS__)     \
        HUH_ENUM_FROM_STRING_IMP_CONSTEXPR(Enum, __VA_ARGS__)   \
    };                                                          \
    }

#define HUH_ENUM_META_IMP(Enum, ...)               \
    const Enum HUH::EnumMeta<Enum>::Values[] =     \
    {                                              \
        HUH_FOR_EACH_CTX(                          \
            HUH_ENUM_VALUE, Enum, __VA_ARGS__      \
        )                                          \
    };                                             \
                                                   \
    const std::size_t HUH::EnumMeta<Enum>::Count = \
        sizeof(HUH::EnumMeta<Enum>::Values) /      \
        sizeof(HUH::EnumMeta<Enum>::Values[0]);    \
                                                   \
    HUH_ENUM_TO_STRING_IMP(Enum, __VA_ARGS__)      \
    HUH_ENUM_FROM_STRING_IMP(Enum, __VA_ARGS__)
