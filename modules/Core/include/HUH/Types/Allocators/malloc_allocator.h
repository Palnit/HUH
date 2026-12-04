#pragma once

#include <HUH/definitions.h>
#include <cstdlib>

#include <cstddef>
#include <cstdlib>
#include <cstring>

#ifdef HUH_WIN
#include <malloc.h>
#endif

namespace HUH {
// TODO make an allocator without the use of pre defined malloc and make it thread safe similar to google's
class HUH_CORE_API MallocAllocator {
public:
    static constexpr size_t DefaultAlignment = alignof(std::max_align_t);

    HUH_FORCE_INLINE static void* Allocate(const size_t size, const size_t alignment = DefaultAlignment) noexcept {
        if (size == 0 || !std::has_single_bit(alignment)) {
            return nullptr;
        }

        if (alignment <= DefaultAlignment) {
            return std::malloc(size);
        }

#ifdef HUH_WIN
        return _aligned_malloc(size, alignment);
#else
        void* ptr = nullptr;

        if (posix_memalign(&ptr, alignment, size) != 0) {
            return nullptr;
        }

        return ptr;
#endif
    }

    HUH_FORCE_INLINE static void* Reallocate(void* ptr,
                                             const size_t oldSize,
                                             const size_t newSize,
                                             const size_t alignment = DefaultAlignment) noexcept {
        if (ptr == nullptr) {
            return Allocate(newSize, alignment);
        }

        if (newSize == 0) {
            Deallocate(ptr, alignment);
            return nullptr;
        }

        if (alignment <= DefaultAlignment) {
            return std::realloc(ptr, newSize);
        }

#ifdef HUH_WIN
        return _aligned_realloc(ptr, newSize, alignment);
#else
        void* newPtr = Allocate(newSize, alignment);

        if (newPtr == nullptr) {
            return nullptr;
        }

        std::memcpy(newPtr, ptr, std::min(oldSize, newSize));

        Deallocate(ptr, alignment);

        return newPtr;
#endif
    }

    HUH_FORCE_INLINE static void Deallocate(void* ptr, const size_t alignment = DefaultAlignment) noexcept {
        if (ptr == nullptr) {
            return;
        }

#ifdef HUH_WIN
        if (alignment > DefaultAlignment) {
            _aligned_free(ptr);
        } else {
            std::free(ptr);
        }
#else
        std::free(ptr);
#endif
    }

    ~MallocAllocator() = default;
};
}// namespace HUH