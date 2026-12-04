#pragma once

#include <HUH/concepts.h>
#include <HUH/definitions.h>
#include <HUH/lib_defines.h>
#include <HUH/types.h>

namespace HUH {

template<typename Type>
concept Allocator = requires(Type type, void* ptr, size_t size, const size_t alignment) {
    { type.Allocate(size, alignment) } -> Same<void*>;
    { type.Reallocate(ptr, size, alignment) } -> Same<void*>;
    { type.Deallocate(ptr, alignment) } -> Same<void>;
};

}// namespace HUH