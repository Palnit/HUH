#pragma once
#include <HUH/Types/Allocators/base_allocator.h>
#include <HUH/Types/Allocators/malloc_allocator.h>

#include <HUH/fastrange.h>

#include <HUH/Types/array.h>
#include <HUH/Types/pair.h>
#include <HUH/hash.h>

#include <immintrin.h>

namespace HUH {

template<typename T>
concept Hashable = requires(const T& a) {
    { Hash(a) } -> HUH::Convertable<Uint64>;
} && HUH::Comparable<T>;

template<HUH::Hashable KeyType, typename ValueType, HUH::Allocator AllocatorType = MallocAllocator>
class Map {

public:
    static constexpr size_t GroupWidth = 16;

    enum class SlotType : Uint8 {
        Empty = 0x80,
        Tombstone = 0xFE,
    };

    template<HUH::Hashable KeyTypeIt, typename ValueTypeIt>
    friend class Iterator;

    template<HUH::Hashable KeyTypeIt, typename ValueTypeIt>
    class Iterator {
    public:
        explicit Iterator(Uint8* control,
                          KeyTypeIt* keys,
                          ValueTypeIt* values,
                          const size_t capacity,
                          const size_t groupSize,
                          const size_t size = 0)
            : m_control(control),
              m_keys(keys),
              m_values(values),
              m_capacity(capacity),
              m_groupSize(groupSize),
              m_groupMask(groupSize - 1),
              m_size(size) {
            SeekForward();
        }

        HUH_FORCE_INLINE Iterator(const Iterator& other) noexcept
            : m_control(other.m_control),
              m_keys(other.m_keys),
              m_values(other.m_values),
              m_capacity(other.m_capacity),
              m_groupSize(other.m_groupSize),
              m_groupMask(other.m_groupMask),
              m_size(other.m_size) {
            if (other.m_pair) {
                m_pair.emplace(m_keys[m_size], m_values[m_size]);
            }
        }

        HUH_FORCE_INLINE Iterator(Iterator&& other) noexcept
            : m_control(other.m_control),
              m_keys(other.m_keys),
              m_values(other.m_values),
              m_capacity(other.m_capacity),
              m_groupSize(other.m_groupSize),
              m_groupMask(other.m_groupMask),
              m_size(other.m_size) {
            if (other.m_pair) {
                m_pair.emplace(m_keys[m_size], m_values[m_size]);
            }
            other.m_pair.reset();
            other.m_size = other.m_capacity;
        }

        HUH_FORCE_INLINE Iterator& operator=(const Iterator& other) noexcept {
            if (this == &other) {
                return *this;
            }

            m_control = other.m_control;
            m_keys = other.m_keys;
            m_values = other.m_values;
            m_capacity = other.m_capacity;
            m_groupSize = other.m_groupSize;
            m_groupMask = other.m_groupMask;
            m_size = other.m_size;
            m_pair.reset();

            if (other.m_pair) {
                m_pair.emplace(m_keys[m_size], m_values[m_size]);
            }

            return *this;
        }

        HUH_FORCE_INLINE Iterator& operator=(Iterator&& other) noexcept {
            if (this == &other) {
                return *this;
            }

            m_control = other.m_control;
            m_keys = other.m_keys;
            m_values = other.m_values;
            m_capacity = other.m_capacity;
            m_groupSize = other.m_groupSize;
            m_groupMask = other.m_groupMask;
            m_size = other.m_size;
            m_pair.reset();

            if (other.m_pair) {
                m_pair.emplace(m_keys[m_size], m_values[m_size]);
            }

            other.m_pair.reset();
            other.m_size = other.m_capacity;
            return *this;
        }

        HUH_NODISCARD HUH_FORCE_INLINE const HUH::Pair<const KeyTypeIt&, ValueTypeIt&>& operator*() { return *m_pair; }

        HUH_NODISCARD HUH_FORCE_INLINE const HUH::Pair<const KeyTypeIt&, ValueTypeIt&>* operator->() {
            return &*m_pair;
        }

        HUH_FORCE_INLINE Iterator& operator++() {
            if (m_size >= m_capacity) {
                return *this;
            }

            ++m_size;
            SeekForward();
            return *this;
        }

        HUH_FORCE_INLINE Iterator operator++(int) {
            Iterator temp = *this;
            this->operator++();
            return temp;
        }

        HUH_FORCE_INLINE Iterator& operator--() {
            if (m_size == 0) {
                return *this;
            }

            --m_size;
            SeekBackward();
            return *this;
        }

        HUH_FORCE_INLINE Iterator operator--(int) {
            Iterator temp = *this;
            this->operator--();
            return temp;
        }

        HUH_NODISCARD HUH_FORCE_INLINE bool operator==(const Iterator& rhs) const {
            return m_control == rhs.m_control && m_keys == rhs.m_keys && m_values == rhs.m_values
                && m_size == rhs.m_size;
        }

        HUH_NODISCARD HUH_FORCE_INLINE bool operator!=(const Iterator& rhs) const { return !(*this == rhs); }

    private:
        HUH_FORCE_INLINE void SeekForward() {
            m_pair.reset();

            if (m_control == nullptr || m_size >= m_capacity) {
                return;
            }

            size_t groupOffset = m_size & ~m_groupMask;
            size_t firstLane = m_size & m_groupMask;

            for (; groupOffset < m_capacity; groupOffset += m_groupSize, firstLane = 0) {
                Uint16 occupied = Map::MatchOccupied(m_control, groupOffset);
                occupied &= static_cast<Uint16>(0xFFFFu << firstLane);

                if (occupied == 0) {
                    continue;
                }

                m_size = groupOffset + std::countr_zero(static_cast<unsigned int>(occupied));
                m_pair.emplace(m_keys[m_size], m_values[m_size]);
                return;
            }

            m_size = m_capacity;
        }

        HUH_FORCE_INLINE void SeekBackward() {
            m_pair.reset();

            if (m_control == nullptr || m_size >= m_capacity) {
                return;
            }

            size_t groupOffset = m_size & ~m_groupMask;
            size_t lastLane = m_size & m_groupMask;

            for (;;) {
                Uint16 occupied = Map::MatchOccupied(m_control, groupOffset);
                const Uint32 laneMask = (Uint32{1} << (lastLane + 1)) - 1;
                occupied &= static_cast<Uint16>(laneMask);

                if (occupied != 0) {
                    m_size = groupOffset + std::bit_width(static_cast<Uint32>(occupied)) - 1;
                    m_pair.emplace(m_keys[m_size], m_values[m_size]);
                    return;
                }

                if (groupOffset == 0) {
                    m_size = 0;
                    return;
                }

                groupOffset -= m_groupSize;
                lastLane = m_groupMask;
            }
        }

        Uint8* m_control = nullptr;
        KeyTypeIt* m_keys = nullptr;
        ValueTypeIt* m_values = nullptr;
        size_t m_capacity = 0;
        size_t m_groupSize = Map::GroupWidth;
        size_t m_groupMask = Map::GroupWidth - 1;
        size_t m_size = 0;
        std::optional<HUH::Pair<const KeyTypeIt&, ValueTypeIt&>> m_pair;
    };

    explicit Map(AllocatorType&& allocator = MallocAllocator()) : m_allocator(std::move(allocator)) {}

    ~Map() {
        if (m_control == nullptr) {
            return;
        }
        KeyType* key = m_keys;
        ValueType* value = m_values;
        for (const Uint8 *control = m_control, *controlEnd = m_control + m_capacity; control != controlEnd;
             ++control, ++key, ++value) {
            if (*control & static_cast<Uint8>(SlotType::Empty)) {
                continue;
            }
            DefaultDestruct(key);
            DefaultDestruct(value);
        }

        DefaultDestruct(m_control, m_capacity);
        m_allocator.Deallocate(m_control, GroupWidth);
        m_allocator.Deallocate(m_values, alignof(ValueType));
        m_allocator.Deallocate(m_keys, alignof(KeyType));
    };

    using ForwardIterator = Iterator<KeyType, ValueType>;
    using ConstForwardIterator = Iterator<KeyType, const ValueType>;

    HUH_FORCE_INLINE ForwardIterator begin() {
        return ForwardIterator(m_control, m_keys, m_values, m_capacity, GroupWidth);
    }
    HUH_FORCE_INLINE ConstForwardIterator begin() const {
        return ConstForwardIterator(m_control, m_keys, m_values, m_capacity, GroupWidth);
    }
    HUH_FORCE_INLINE ForwardIterator end() {
        return ForwardIterator(m_control, m_keys, m_values, m_capacity, GroupWidth, m_capacity);
    }
    HUH_FORCE_INLINE ConstForwardIterator end() const {
        return ConstForwardIterator(m_control, m_keys, m_values, m_capacity, GroupWidth, m_capacity);
    }

    template<typename K, typename... V>
        requires((HUH::Constructable<KeyType, K> || HUH::Reference<K>) && std::constructible_from<ValueType, V...>)
    HUH_FORCE_INLINE void Add(K&& key, V&&... value) {
        if (m_control == nullptr) {
            CheckAndReHash();
        }

        auto [h1, h2] = GetHash(key);

        auto [index, found] = Probe(key, h1, h2);

        if (found) {
            if constexpr (std::is_assignable_v<ValueType&, ValueType>) {
                m_values[index] = ValueType(std::forward<V>(value)...);
            } else {
                DefaultDestruct(m_values + index);

                new (m_values + index) ValueType(std::forward<V>(value)...);
            }

            return;
        }

        if (CheckAndReHash(index)) {
            auto [index2, found2] = Probe(key, h1, h2);
            index = index2;
            found = found2;
        }

        assert(index != m_capacity);

        InsertAt(index, h2, std::forward<K>(key), std::forward<V>(value)...);
    }

    template<typename K, typename... V>
        requires((HUH::Constructable<KeyType, K> || HUH::Reference<K>) && std::constructible_from<ValueType, V...>)
    HUH_NODISCARD HUH_FORCE_INLINE ValueType& FindOrAdd(K&& key, V&&... value) {
        if (m_control == nullptr) {
            CheckAndReHash();
        }

        auto [h1, h2] = GetHash(key);

        auto [index, found] = Probe(key, h1, h2);

        if (found) {
            return m_values[index];
        }

        if (CheckAndReHash(index)) {
            auto result = Probe(key, h1, h2);
            index = result.first;
        }

        assert(index != m_capacity);

        return InsertAt(index, h2, std::forward<K>(key), std::forward<V>(value)...);
    }

    template<typename K>
        requires(HUH::Constructable<KeyType, K> || HUH::Reference<K>)
    HUH_NODISCARD HUH_FORCE_INLINE ValueType* Find(K&& key) {
        if (IsEmpty()) {
            return nullptr;
        }

        auto [h1, h2] = GetHash(key);
        // Separate probe without tombstones ?
        const auto [index, found] = Probe(key, h1, h2);

        return found ? m_values + index : nullptr;
    }

    template<typename K>
        requires(HUH::Constructable<KeyType, K> || HUH::Reference<K>)
    HUH_FORCE_INLINE bool Remove(K&& key) {
        if (IsEmpty()) {
            return false;
        }

        auto [h1, h2] = GetHash(key);
        // Separate probe without tombstones ?
        const auto [index, found] = Probe(key, h1, h2);

        if (!found) {
            return false;
        }

        m_control[index] = static_cast<Uint8>(SlotType::Tombstone);

        DefaultDestruct(m_keys + index);
        DefaultDestruct(m_values + index);

        --m_size;
        ++m_tombstones;

        return true;
    }

    template<typename K>
        requires(HUH::Constructable<KeyType, K> || HUH::Reference<K>)
    HUH_NODISCARD HUH_FORCE_INLINE bool Contains(K&& key) {
        if (Find(std::forward<K>(key))) {
            return true;
        }
        return false;
    }

    template<typename K>
        requires(HUH::Constructable<KeyType, K> || HUH::Reference<K>)
    HUH_NODISCARD HUH_FORCE_INLINE ValueType& operator[](K&& key) {
        return FindOrAdd(std::forward<K>(key));
    }

    HUH_NODISCARD HUH_CONSTEXPR_FORCE bool IsEmpty() const { return m_size == 0; }

private:
    HUH_NODISCARD HUH_CONSTEXPR_FORCE HUH::Pair<const Uint64, const Uint8> GetHash(const KeyType& key) {
        const Uint64 hash = Hash(key);
        static constexpr Uint64 mask = ((static_cast<Uint64>(1) << 57) - 1);
        return {hash & mask, static_cast<Uint8>(hash >> 57)};
    }

    HUH_NODISCARD HUH_FORCE_INLINE HUH::Pair<size_t, bool> Probe(const KeyType& key,
                                                                 const Uint64 h1,
                                                                 const Uint8 h2) const {
        size_t group = HUH::FastRange(h1 << 7, m_groups);
        size_t step = 0;

        size_t firstTombstone = m_capacity;

        for (size_t i = 0; i < m_groups; ++i) {
            const size_t offset = group * GroupWidth;

            auto [fingerprints, empties, tombstones] = MatchGroup(m_control, offset, h2);

            while (fingerprints != 0) {
                const size_t lane = std::countr_zero(fingerprints);
                const size_t index = offset + lane;

                if (m_keys[index] == key) {
                    return {index, true};
                }

                fingerprints &= fingerprints - 1;
            }

            if (firstTombstone == m_capacity && tombstones != 0) {
                firstTombstone = offset + std::countr_zero(tombstones);
            }

            if (empties != 0) {
                const size_t index = firstTombstone != m_capacity ? firstTombstone : offset + std::countr_zero(empties);

                return {index, false};
            }

            ++step;
            group = (group + step) & (m_groups - 1);
        }

        if (firstTombstone != m_capacity) {
            return {firstTombstone, false};
        }

        return {m_capacity, false};
    }

    template<typename K, typename... V>
    HUH_FORCE_INLINE ValueType& InsertAt(const size_t index, const Uint8 h2, K&& key, V&&... value) {
        if (m_control[index] == static_cast<Uint8>(SlotType::Tombstone)) {

            --m_tombstones;
        }

        (void)new (m_keys + index) KeyType(std::forward<K>(key));

        (void)new (m_values + index) ValueType(std::forward<V>(value)...);

        m_control[index] = h2;
        ++m_size;

        return m_values[index];
    }

    template<typename K, typename... V>
        requires((HUH::Constructable<KeyType, K> || HUH::Reference<K>) && std::constructible_from<ValueType, V...>)
    HUH_FORCE_INLINE void AddWithoutRehash(K&& key, V&&... value) {
        auto [h1, h2] = GetHash(key);

        const auto [index, found] = Probe(key, h1, h2);

        if (found) {
            DefaultDestruct(m_values + index);

            (void)new (m_values + index) ValueType(std::forward<V>(value)...);

            return;
        }

        assert(index != m_capacity);

        InsertAt(index, h2, std::forward<K>(key), std::forward<V>(value)...);
    }

    HUH_FORCE_INLINE bool CheckAndReHash(size_t insertionIndex = static_cast<size_t>(-1)) {
        if (m_control == nullptr) {
            AllocateMemory<&Map::m_control>(GroupWidth);

            std::memset(m_control, static_cast<Uint8>(SlotType::Empty), sizeof(Uint8) * GroupWidth);

            AllocateMemory<&Map::m_values>(GroupWidth);
            AllocateMemory<&Map::m_keys>(GroupWidth);

            m_capacity = GroupWidth;
            m_groups = 1;

            return true;
        }

        const size_t limit = GetMaxLoad();

        const bool reusingTombstone =
            insertionIndex < m_capacity && m_control[insertionIndex] == static_cast<Uint8>(SlotType::Tombstone);

        const bool grow = m_size + 1 > limit;

        const bool occupiedPressure = !reusingTombstone && m_size + m_tombstones + 1 > limit;

        const bool cleanup = !reusingTombstone && ShouldCleanupTombstones();

        if (!grow && !occupiedPressure && !cleanup) {
            return false;
        }

        const size_t newCapacity = grow ? m_capacity * 2 : m_capacity;

        Rehash(newCapacity);

        return true;
    }

    HUH_FORCE_INLINE void Rehash(const size_t newCapacity) {
        const size_t oldCapacity = m_capacity;

        auto* oldControl = m_control;
        auto* oldValues = m_values;
        auto* oldKeys = m_keys;

        m_capacity = newCapacity;
        m_groups = newCapacity / GroupWidth;

        AllocateMemory<&Map::m_control>(m_capacity);
        std::memset(m_control, static_cast<Uint8>(SlotType::Empty), sizeof(Uint8) * m_capacity);

        AllocateMemory<&Map::m_values>(m_capacity);
        AllocateMemory<&Map::m_keys>(m_capacity);

        m_size = 0;
        m_tombstones = 0;

        KeyType* key = oldKeys;
        ValueType* value = oldValues;

        for (const Uint8 *control = oldControl, *controlEnd = oldControl + oldCapacity; control != controlEnd;
             ++control, ++key, ++value) {

            if (*control & static_cast<Uint8>(SlotType::Empty)) {
                continue;
            }

            AddWithoutRehash(std::move(*key), std::move(*value));

            DefaultDestruct(key);
            DefaultDestruct(value);
        }

        m_allocator.Deallocate(oldControl);
        m_allocator.Deallocate(oldValues);
        m_allocator.Deallocate(oldKeys);
    }

    HUH_NODISCARD static HUH_FORCE_INLINE HUH::Tuple<Uint16, Uint16, Uint16> MatchGroup(const Uint8* control,
                                                                                        const size_t offset,
                                                                                        const Uint8 h2) {
        const __m128i metadata = _mm_load_si128(reinterpret_cast<const __m128i*>(control + offset));

        const __m128i fingerprint = _mm_set1_epi8(static_cast<char>(h2));

        const __m128i empty = _mm_set1_epi8(static_cast<char>(SlotType::Empty));

        const auto fingerprints = static_cast<Uint16>(_mm_movemask_epi8(_mm_cmpeq_epi8(metadata, fingerprint)));

        const auto empties = static_cast<Uint16>(_mm_movemask_epi8(_mm_cmpeq_epi8(metadata, empty)));

        const auto special = static_cast<Uint16>(_mm_movemask_epi8(metadata));

        const auto tombstones = static_cast<Uint16>(special & ~empties);

        return {fingerprints, empties, tombstones};
    }

    HUH_NODISCARD static HUH_FORCE_INLINE Uint16 MatchOccupied(const Uint8* control, const size_t offset) {
        const __m128i metadata = _mm_load_si128(reinterpret_cast<const __m128i*>(control + offset));
        const auto special = static_cast<Uint16>(_mm_movemask_epi8(metadata));
        return static_cast<Uint16>(~special);
    }

    HUH_NODISCARD HUH_FORCE_INLINE bool ShouldCleanupTombstones() const {
        const size_t threshold = m_capacity / 8 > GroupWidth ? m_capacity / 8 : GroupWidth;

        return m_tombstones > threshold;
    }

    HUH_NODISCARD HUH_CONSTEXPR_FORCE size_t GetMaxLoad() const { return m_capacity - m_capacity / 8; }

    template<auto T>
        requires(IsMemberPtr<T>)
    HUH_FORCE_INLINE void AllocateMemory(const size_t newMax) {
        using Type = std::remove_pointer_t<typename ClassMemberTypeHelper<T>::Type>;
        constexpr size_t alignment = [] {
            if constexpr (HUH::Same<decltype(T), decltype(&Map::m_control)>) {
                if constexpr (T == &Map::m_control) {
                    return GroupWidth;
                }
            }

            return alignof(Type);
        }();
        this->*T = static_cast<Type*>(m_allocator.Allocate(sizeof(Type) * newMax, alignment));
    }

    Uint8* m_control = nullptr;
    KeyType* m_keys = nullptr;
    ValueType* m_values = nullptr;
    size_t m_groups = 0;
    size_t m_capacity = 0;
    size_t m_tombstones = 0;
    size_t m_size = 0;
    [[no_unique_address]] AllocatorType m_allocator;
};

}// namespace HUH