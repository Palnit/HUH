/**
 * CLOAK preprocessor metaprogramming library.
 *
 * Based on the CLOAK implementation by Paul Fultz II:
 * https://github.com/pfultz2/Cloak
 *
 * Original copyright:
 * Copyright (c) 2015 Paul Fultz II
 *
 * Modifications:
 * Copyright (c) 2026 Palnit
 *
 * This file has been modified from the original implementation.
 * Licensed under the Boost Software License, Version 1.0.
 * See the accompanying LICENSE_1_0.txt file or:
 * https://www.boost.org/LICENSE_1_0.txt
 */
#pragma once

#define HUH_EVAL0(...)  __VA_ARGS__

#define HUH_EVAL1(...)  HUH_EVAL0(HUH_EVAL0(__VA_ARGS__))
#define HUH_EVAL2(...)  HUH_EVAL1(HUH_EVAL1(__VA_ARGS__))
#define HUH_EVAL3(...)  HUH_EVAL2(HUH_EVAL2(__VA_ARGS__))
#define HUH_EVAL4(...)  HUH_EVAL3(HUH_EVAL3(__VA_ARGS__))
#define HUH_EVAL5(...)  HUH_EVAL4(HUH_EVAL4(__VA_ARGS__))
#define HUH_EVAL6(...)  HUH_EVAL5(HUH_EVAL5(__VA_ARGS__))
#define HUH_EVAL7(...)  HUH_EVAL6(HUH_EVAL6(__VA_ARGS__))
#define HUH_EVAL8(...)  HUH_EVAL7(HUH_EVAL7(__VA_ARGS__))

#define HUH_EVAL9(...)  HUH_EVAL8(HUH_EVAL8(__VA_ARGS__))
#define HUH_EVAL10(...) HUH_EVAL9(HUH_EVAL9(__VA_ARGS__))
#define HUH_EVAL11(...) HUH_EVAL10(HUH_EVAL10(__VA_ARGS__))
#define HUH_EVAL12(...) HUH_EVAL11(HUH_EVAL11(__VA_ARGS__))
#define HUH_EVAL13(...) HUH_EVAL12(HUH_EVAL12(__VA_ARGS__))
#define HUH_EVAL14(...) HUH_EVAL13(HUH_EVAL13(__VA_ARGS__))
#define HUH_EVAL15(...) HUH_EVAL14(HUH_EVAL14(__VA_ARGS__))
#define HUH_EVAL16(...) HUH_EVAL15(HUH_EVAL15(__VA_ARGS__))

// Normal limit's for macro expansion
#define HUH_EVAL_256(...)   HUH_EVAL8(__VA_ARGS__)

// Extended limit's for macro expansion
#define HUH_EVAL_65535(...) HUH_EVAL16(__VA_ARGS__)

#define HUH_EMPTY()
#define HUH_DEFER(id)       id HUH_EMPTY()
#define HUH_OBSTRUCT(id)    id HUH_DEFER(HUH_EMPTY)()
#define HUH_EXPAND(...)     __VA_ARGS__

#define HUH_CAT(a, b) HUH_PRIMITIVE_CAT(a, b)
#define HUH_PRIMITIVE_CAT(a, b) a## b

#define HUH_STRINGIFY(x) HUH_STRINGIFY_IMP(x)
#define HUH_STRINGIFY_IMP(x) #x

#define HUH_COMPL(b) HUH_PRIMITIVE_CAT(HUH_COMPL_, b)
#define HUH_COMPL_0 1
#define HUH_COMPL_1 0

#define HUH_BITAND(x) HUH_PRIMITIVE_CAT(HUH_BITAND_, x)
#define HUH_BITAND_0(y) 0
#define HUH_BITAND_1(y) y

#define HUH_CHECK_N(x, n, ...) n
#define HUH_CHECK(...) HUH_CHECK_N(__VA_ARGS__, 0,)
#define HUH_PROBE(x) x, 1,

#define HUH_IS_PAREN(x) HUH_CHECK(HUH_IS_PAREN_PROBE x)
#define HUH_IS_PAREN_PROBE(...) HUH_PROBE(~)

#define HUH_NOT(x) HUH_CHECK(HUH_PRIMITIVE_CAT(HUH_NOT_, x))
#define HUH_NOT_0 HUH_PROBE(~)

#define HUH_BOOL(x) HUH_COMPL(HUH_NOT(x))

#define HUH_IIF(c) HUH_PRIMITIVE_CAT(HUH_IIF_, c)
#define HUH_IIF_0(t, ...) __VA_ARGS__
#define HUH_IIF_1(t, ...) t

#define HUH_IF(c) HUH_IIF(HUH_BOOL(c))

#define HUH_EAT(...)
#define HUH_WHEN(c) HUH_IF(c)(HUH_EXPAND, HUH_EAT)

#define HUH_WHILE(pred, op, ...) \
    HUH_IF(pred(__VA_ARGS__)) \
    ( \
        HUH_OBSTRUCT(HUH_WHILE_INDIRECT) () \
        ( \
            pred, op, op(__VA_ARGS__) \
        ), \
        __VA_ARGS__ \
    )
#define HUH_WHILE_INDIRECT() HUH_WHILE

#define HUH_PRIMITIVE_COMPARE(x, y) HUH_IS_PAREN \
( \
    HUH_COMPARE_ ## x ( HUH_COMPARE_ ## y) (())  \
)

#define HUH_IS_COMPARABLE(x) HUH_IS_PAREN( HUH_CAT(HUH_COMPARE_, x) (()) )

#define HUH_NOT_EQUAL(x, y)                                          \
    HUH_IIF(HUH_BITAND(HUH_IS_COMPARABLE(x))(HUH_IS_COMPARABLE(y)) ) \
    (                                                                \
       HUH_PRIMITIVE_COMPARE,                                        \
       1 HUH_EAT                                                         \
    )(x, y)

#define HUH_EQUAL(x, y) HUH_COMPL(HUH_NOT_EQUAL(x, y))

#define HUH_FOR_EACH_IMP(m, x, ...)           \
    m(x)                                      \
    __VA_OPT__(                               \
        HUH_OBSTRUCT(HUH_FOR_EACH_INDIRECT)() \
        (m, __VA_ARGS__)                      \
    )

#define HUH_FOR_EACH_INDIRECT() HUH_FOR_EACH_IMP

#define HUH_FOR_EACH(m, ...)                 \
    __VA_OPT__(                              \
        HUH_EVAL_256(                        \
            HUH_FOR_EACH_IMP(m, __VA_ARGS__) \
        )                                    \
    )

#define HUH_FOR_EACH_CTX_IMP(m, ctx, x, ...)            \
    m(ctx, x)                                       \
    __VA_OPT__(                                     \
        HUH_OBSTRUCT(HUH_FOR_EACH_CTX_INDIRECT)()     \
        (m, ctx, __VA_ARGS__)                       \
    )

#define HUH_FOR_EACH_CTX_INDIRECT() HUH_FOR_EACH_CTX_IMP

#define HUH_FOR_EACH_CTX(m, ctx, ...)                 \
    __VA_OPT__(                                     \
        HUH_EVAL_256(                                \
            HUH_FOR_EACH_CTX_IMP(m, ctx, __VA_ARGS__)  \
        )                                           \
    )

#define HUH_HEAD(first, ...) first

#define HUH_TAIL(first, ...) __VA_ARGS__

#define HUH_LAST(...) \
    HUH_EVAL_256(HUH_LAST_IMP(__VA_ARGS__))

#define HUH_LAST_IMP(first, ...)                    \
    HUH_IIF(HUH_HAS_ARGS(__VA_ARGS__))(             \
        HUH_LAST_RECURSE,                           \
        HUH_LAST_RETURN                             \
    )(first, __VA_ARGS__)

#define HUH_LAST_RECURSE(first, ...) \
    HUH_OBSTRUCT(HUH_LAST_INDIRECT)()(__VA_ARGS__)

#define HUH_LAST_RETURN(first, ...) first

#define HUH_LAST_INDIRECT() HUH_LAST_IMP
