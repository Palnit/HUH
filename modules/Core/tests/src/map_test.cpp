// Comprehensive Google Test coverage for HUH::Map.
//
// Build this file against the project's HUH headers and GoogleTest. The tests
// intentionally exercise collision chains, triangular group probing,
// tombstones, same-capacity cleanup, growth rehashes, non-trivial values,
// move-only values, and randomized differential behavior.

#include <HUH/hash.h>// Must precede custom HUH::Hash overloads.

#include <compare>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <random>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

// Every CollisionKey deliberately has the same complete hash. This forces
// keys through the same initial group and gives the tests long probe chains.
struct CollisionKey {
    std::uint32_t id = 0;

    friend bool operator==(const CollisionKey&, const CollisionKey&) = default;
    friend auto operator<=>(const CollisionKey&, const CollisionKey&) = default;
};

namespace HUH {
inline Uint64 Hash(const ::CollisionKey&, const size_t = 0) {
    return UINT64_C(0x123456789ABCDEF0);
}
}// namespace HUH

#include <HUH/Types/map.h>

namespace {

template<typename T>
using Map = HUH::Map<T, int>;

struct CollisionKeyHasher {
    std::size_t operator()(const CollisionKey& key) const noexcept { return static_cast<std::size_t>(HUH::Hash(key)); }
};

struct TrackedValue {
    static inline int alive = 0;
    static inline int constructed = 0;
    static inline int destroyed = 0;

    int value = 0;

    TrackedValue() noexcept {
        ++alive;
        ++constructed;
    }

    explicit TrackedValue(int v) noexcept : value(v) {
        ++alive;
        ++constructed;
    }

    TrackedValue(const TrackedValue& other) noexcept : value(other.value) {
        ++alive;
        ++constructed;
    }

    TrackedValue(TrackedValue&& other) noexcept : value(other.value) {
        other.value = -1;
        ++alive;
        ++constructed;
    }

    TrackedValue& operator=(const TrackedValue&) = default;
    TrackedValue& operator=(TrackedValue&&) = default;

    ~TrackedValue() {
        --alive;
        ++destroyed;
    }

    static void ResetCounters() {
        alive = 0;
        constructed = 0;
        destroyed = 0;
    }
};

struct MultiArgValue {
    int number = 0;
    std::string label;

    MultiArgValue() = default;
    MultiArgValue(int n, std::string text) : number(n), label(std::move(text)) {}
};

struct NonDefaultValue {
    explicit NonDefaultValue(int v) : value(v) {}
    NonDefaultValue() = delete;

    int value;
};

void ExpectMapMatchesReference(HUH::Map<int, int>& actual,
                               const std::unordered_map<int, int>& expected,
                               int keyMin,
                               int keyMax) {
    for (int key = keyMin; key <= keyMax; ++key) {
        const auto expectedIt = expected.find(key);
        int* actualValue = actual.Find(key);

        if (expectedIt == expected.end()) {
            EXPECT_EQ(actualValue, nullptr) << "key=" << key;
            EXPECT_FALSE(actual.Contains(key)) << "key=" << key;
        } else {
            ASSERT_NE(actualValue, nullptr) << "key=" << key;
            EXPECT_EQ(*actualValue, expectedIt->second) << "key=" << key;
            EXPECT_TRUE(actual.Contains(key)) << "key=" << key;
        }
    }
}

// --------------------------------------------------------------------------
// Construction, empty-map behavior, and basic API
// --------------------------------------------------------------------------

TEST(MapConstruction, DefaultConstructs) {
    HUH::Map<int, int> map;
    EXPECT_TRUE(map.IsEmpty());
    EXPECT_EQ(map.Find(42), nullptr);
    EXPECT_FALSE(map.Contains(42));
    EXPECT_FALSE(map.Remove(42));
}

TEST(MapConstruction, CanDestroyNeverInitializedMap) {
    // Run this test with UBSan too. The current destructor performs pointer
    // arithmetic on m_control even when it is nullptr; UBSan can diagnose it.
    {
        HUH::Map<int, int> map;
    }
    SUCCEED();
}

TEST(MapBasic, AddFindContainsAndRemove) {
    HUH::Map<int, int> map;

    map.Add(10, 100);
    ASSERT_NE(map.Find(10), nullptr);
    EXPECT_EQ(*map.Find(10), 100);
    EXPECT_TRUE(map.Contains(10));

    EXPECT_TRUE(map.Remove(10));
    EXPECT_EQ(map.Find(10), nullptr);
    EXPECT_FALSE(map.Contains(10));
    EXPECT_FALSE(map.Remove(10));
}

TEST(MapBasic, AddUpdatesExistingValue) {
    HUH::Map<int, int> map;

    map.Add(7, 70);
    map.Add(7, 700);

    ASSERT_NE(map.Find(7), nullptr);
    EXPECT_EQ(*map.Find(7), 700);
}

TEST(MapBasic, FindReturnsMutableValuePointer) {
    HUH::Map<int, int> map;
    map.Add(3, 30);

    int* value = map.Find(3);
    ASSERT_NE(value, nullptr);
    *value = 123;

    ASSERT_NE(map.Find(3), nullptr);
    EXPECT_EQ(*map.Find(3), 123);
}

TEST(MapBasic, MissingOperationsDoNotAffectExistingEntries) {
    HUH::Map<int, int> map;
    map.Add(1, 11);
    map.Add(2, 22);

    EXPECT_EQ(map.Find(999), nullptr);
    EXPECT_FALSE(map.Contains(999));
    EXPECT_FALSE(map.Remove(999));

    ASSERT_NE(map.Find(1), nullptr);
    ASSERT_NE(map.Find(2), nullptr);
    EXPECT_EQ(*map.Find(1), 11);
    EXPECT_EQ(*map.Find(2), 22);
}

TEST(MapBasic, IsEmptyTracksLiveElements) {
    // This test distinguishes logical emptiness from allocation/initialization.
    // It is expected to fail until IsEmpty() checks m_size rather than m_control.
    HUH::Map<int, int> map;
    EXPECT_TRUE(map.IsEmpty());

    map.Add(1, 10);
    EXPECT_FALSE(map.IsEmpty());

    EXPECT_TRUE(map.Remove(1));
    EXPECT_TRUE(map.IsEmpty());
}

// --------------------------------------------------------------------------
// FindOrAdd and operator[]
// --------------------------------------------------------------------------

TEST(MapFindOrAdd, DefaultConstructsMissingValue) {
    HUH::Map<int, int> map;

    int& first = map.FindOrAdd(5);
    EXPECT_EQ(first, 0);
    first = 55;

    int& second = map.FindOrAdd(5);
    EXPECT_EQ(&first, &second);
    EXPECT_EQ(second, 55);
}

TEST(MapFindOrAdd, SupportsMultiArgumentValueConstruction) {
    HUH::Map<int, MultiArgValue> map;

    MultiArgValue& value = map.FindOrAdd(1, 42, std::string("answer"));
    EXPECT_EQ(value.number, 42);
    EXPECT_EQ(value.label, "answer");

    MultiArgValue& existing = map.FindOrAdd(1, 999, std::string("ignored"));
    EXPECT_EQ(&value, &existing);
    EXPECT_EQ(existing.number, 42);
    EXPECT_EQ(existing.label, "answer");
}

TEST(MapFindOrAdd, SubscriptInsertsAndReturnsMutableReference) {
    HUH::Map<int, int> map;

    map[4] = 40;
    EXPECT_EQ(map[4], 40);

    map[4] = 44;
    EXPECT_EQ(map[4], 44);
}

// The current one-value forwarding overload of FindOrAdd(K, V) calls itself
// recursively. Enable this test after removing/fixing that overload.
#if defined(HUH_MAP_TEST_SINGLE_VALUE_FINDORADD)
TEST(MapFindOrAdd, SupportsSingleExplicitMappedValue) {
    HUH::Map<int, int> map;
    int& value = map.FindOrAdd(9, 90);
    EXPECT_EQ(value, 90);
}
#endif

// --------------------------------------------------------------------------
// Collision chains and SIMD-group probing
// --------------------------------------------------------------------------

TEST(MapCollision, HandlesManyKeysWithIdenticalFullHash) {
    HUH::Map<CollisionKey, int> map;

    constexpr std::uint32_t count = 48;
    for (std::uint32_t i = 0; i < count; ++i) {
        map.Add(CollisionKey{i}, static_cast<int>(i * 10));
    }

    for (std::uint32_t i = 0; i < count; ++i) {
        int* value = map.Find(CollisionKey{i});
        ASSERT_NE(value, nullptr) << "key=" << i;
        EXPECT_EQ(*value, static_cast<int>(i * 10));
    }
}

TEST(MapCollision, RemovalAtBeginningOfProbeChainDoesNotHideLaterKeys) {
    HUH::Map<CollisionKey, int> map;

    for (std::uint32_t i = 0; i < 24; ++i) {
        map.Add(CollisionKey{i}, static_cast<int>(i));
    }

    EXPECT_TRUE(map.Remove(CollisionKey{0}));
    EXPECT_EQ(map.Find(CollisionKey{0}), nullptr);

    for (std::uint32_t i = 1; i < 24; ++i) {
        int* value = map.Find(CollisionKey{i});
        ASSERT_NE(value, nullptr) << "key=" << i;
        EXPECT_EQ(*value, static_cast<int>(i));
    }
}

TEST(MapCollision, RemovalInLaterGroupDoesNotBreakOtherGroups) {
    HUH::Map<CollisionKey, int> map;

    for (std::uint32_t i = 0; i < 40; ++i) {
        map.Add(CollisionKey{i}, static_cast<int>(i + 100));
    }

    EXPECT_TRUE(map.Remove(CollisionKey{20}));

    for (std::uint32_t i = 0; i < 40; ++i) {
        int* value = map.Find(CollisionKey{i});
        if (i == 20) {
            EXPECT_EQ(value, nullptr);
        } else {
            ASSERT_NE(value, nullptr) << "key=" << i;
            EXPECT_EQ(*value, static_cast<int>(i + 100));
        }
    }
}

TEST(MapCollision, ReinsertAfterRemovalPreservesProbeChain) {
    HUH::Map<CollisionKey, int> map;

    for (std::uint32_t i = 0; i < 24; ++i) {
        map.Add(CollisionKey{i}, static_cast<int>(i));
    }

    EXPECT_TRUE(map.Remove(CollisionKey{3}));
    map.Add(CollisionKey{1000}, 10000);

    EXPECT_EQ(map.Find(CollisionKey{3}), nullptr);
    ASSERT_NE(map.Find(CollisionKey{1000}), nullptr);
    EXPECT_EQ(*map.Find(CollisionKey{1000}), 10000);

    for (std::uint32_t i = 0; i < 24; ++i) {
        if (i == 3) {
            continue;
        }
        ASSERT_NE(map.Find(CollisionKey{i}), nullptr) << "key=" << i;
    }
}

// --------------------------------------------------------------------------
// Growth, tombstone reuse, and same-capacity cleanup
// --------------------------------------------------------------------------

TEST(MapRehash, GrowthRehashPreservesAllEntries) {
    HUH::Map<int, int> map;

    constexpr int count = 5000;
    for (int i = 0; i < count; ++i) {
        map.Add(i, i * 3);
    }

    for (int i = 0; i < count; ++i) {
        int* value = map.Find(i);
        ASSERT_NE(value, nullptr) << "key=" << i;
        EXPECT_EQ(*value, i * 3);
    }
}

TEST(MapRehash, SameCapacityCleanupDoesNotResurrectRemovedKeys) {
    HUH::Map<int, int> map;

    // Initial capacity is 16 and the current maximum live/occupied threshold
    // is 14. Thirteen inserts followed by six removes leave seven live values
    // and six tombstones. The next insertion crosses the occupied threshold
    // and should trigger a same-capacity cleanup.
    for (int i = 0; i < 13; ++i) {
        map.Add(i, i + 100);
    }

    for (int i = 0; i < 6; ++i) {
        ASSERT_TRUE(map.Remove(i));
    }

    map.Add(1000, 2000);

    for (int i = 0; i < 6; ++i) {
        EXPECT_EQ(map.Find(i), nullptr) << "removed key resurrected: " << i;
    }

    for (int i = 6; i < 13; ++i) {
        int* value = map.Find(i);
        ASSERT_NE(value, nullptr) << "key=" << i;
        EXPECT_EQ(*value, i + 100);
    }

    ASSERT_NE(map.Find(1000), nullptr);
    EXPECT_EQ(*map.Find(1000), 2000);
}

TEST(MapRehash, TombstonesCanBeReusedWithoutLosingOtherEntries) {
    HUH::Map<CollisionKey, int> map;

    for (std::uint32_t i = 0; i < 8; ++i) {
        map.Add(CollisionKey{i}, static_cast<int>(i));
    }

    ASSERT_TRUE(map.Remove(CollisionKey{2}));
    map.Add(CollisionKey{100}, 1000);

    EXPECT_EQ(map.Find(CollisionKey{2}), nullptr);
    ASSERT_NE(map.Find(CollisionKey{100}), nullptr);
    EXPECT_EQ(*map.Find(CollisionKey{100}), 1000);

    for (std::uint32_t i = 0; i < 8; ++i) {
        if (i == 2) {
            continue;
        }
        ASSERT_NE(map.Find(CollisionKey{i}), nullptr);
    }
}

TEST(MapRehash, RepeatedInsertRemoveCyclesRemainCorrect) {
    HUH::Map<int, int> map;

    for (int round = 0; round < 30; ++round) {
        const int base = round * 100;

        for (int i = 0; i < 80; ++i) {
            map.Add(base + i, round + i);
        }

        for (int i = 0; i < 80; i += 2) {
            EXPECT_TRUE(map.Remove(base + i));
        }

        for (int i = 0; i < 80; ++i) {
            int* value = map.Find(base + i);
            if ((i % 2) == 0) {
                EXPECT_EQ(value, nullptr);
            } else {
                ASSERT_NE(value, nullptr);
                EXPECT_EQ(*value, round + i);
            }
        }
    }
}

// --------------------------------------------------------------------------
// Value types, object lifetime, and move-only values
// --------------------------------------------------------------------------

TEST(MapValueTypes, SupportsNonTrivialMappedValues) {
    TrackedValue::ResetCounters();

    {
        HUH::Map<int, TrackedValue> map;
        for (int i = 0; i < 40; ++i) {
            map.Add(i, i * 10);
        }

        for (int i = 0; i < 12; ++i) {
            EXPECT_TRUE(map.Remove(i));
        }

        for (int i = 40; i < 90; ++i) {
            map.Add(i, i * 10);
        }

        for (int i = 12; i < 40; ++i) {
            TrackedValue* value = map.Find(i);
            ASSERT_NE(value, nullptr);
            EXPECT_EQ(value->value, i * 10);
        }
    }

    EXPECT_EQ(TrackedValue::alive, 0);
    EXPECT_EQ(TrackedValue::constructed, TrackedValue::destroyed);
}

TEST(MapValueTypes, ReusingTombstoneDoesNotDoubleDestroyOldObjects) {
    TrackedValue::ResetCounters();

    {
        HUH::Map<CollisionKey, TrackedValue> map;

        for (std::uint32_t i = 0; i < 6; ++i) {
            map.Add(CollisionKey{i}, static_cast<int>(i));
        }

        ASSERT_EQ(TrackedValue::alive, 6);

        ASSERT_TRUE(map.Remove(CollisionKey{1}));

        // The removed value is destroyed immediately.
        EXPECT_EQ(TrackedValue::alive, 5);
        EXPECT_EQ(TrackedValue::destroyed, 1);

        // Reuses the tombstone and constructs a new value.
        map.Add(CollisionKey{100}, 1000);

        EXPECT_EQ(TrackedValue::alive, 6);
        EXPECT_EQ(TrackedValue::constructed, 7);
        EXPECT_EQ(TrackedValue::destroyed, 1);
    }

    EXPECT_EQ(TrackedValue::alive, 0);
    EXPECT_EQ(TrackedValue::constructed, TrackedValue::destroyed);
}

TEST(MapValueTypes, RehashDestroysObjectsHeldInTombstones) {
    TrackedValue::ResetCounters();

    {
        HUH::Map<int, TrackedValue> map;

        for (int i = 0; i < 13; ++i) {
            map.Add(i, i);
        }

        for (int i = 0; i < 6; ++i) {
            ASSERT_TRUE(map.Remove(i));
        }

        // This insertion crosses the initial table's occupied threshold and
        // causes a same-capacity rehash in the supplied implementation.
        map.Add(100, 100);

        for (int i = 6; i < 13; ++i) {
            ASSERT_NE(map.Find(i), nullptr);
        }
    }

    EXPECT_EQ(TrackedValue::alive, 0);
    EXPECT_EQ(TrackedValue::constructed, TrackedValue::destroyed);
}

TEST(MapValueTypes, SupportsMoveOnlyMappedValuesAcrossGrowthRehashes) {
    HUH::Map<int, std::unique_ptr<int>> map;

    for (int i = 0; i < 300; ++i) {
        map.Add(i, std::make_unique<int>(i * 5));
    }

    for (int i = 0; i < 300; ++i) {
        auto* value = map.Find(i);
        ASSERT_NE(value, nullptr);
        ASSERT_NE(value->get(), nullptr);
        EXPECT_EQ(**value, i * 5);
    }
}

TEST(MapValueTypes, SupportsMultiArgumentConstructionInAdd) {
    HUH::Map<int, MultiArgValue> map;

    map.Add(1, 17, std::string("seventeen"));

    MultiArgValue* value = map.Find(1);
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(value->number, 17);
    EXPECT_EQ(value->label, "seventeen");
}

TEST(MapValueTypes, SupportsNonDefaultConstructibleMappedValues) {
    HUH::Map<int, NonDefaultValue> map;

    map.Add(1, 123);
    auto* value = map.Find(1);
    ASSERT_NE(value, nullptr);
    EXPECT_EQ(value->value, 123);
}

// --------------------------------------------------------------------------
// Randomized differential test against std::unordered_map
// --------------------------------------------------------------------------

TEST(MapDifferential, RandomizedOperationsMatchUnorderedMap) {
    HUH::Map<int, int> actual;
    std::unordered_map<int, int> expected;

    std::mt19937_64 rng(UINT64_C(0xC0FFEE123456789));
    std::uniform_int_distribution<int> keyDistribution(0, 511);
    std::uniform_int_distribution<int> valueDistribution(-100000, 100000);
    std::uniform_int_distribution<int> operationDistribution(0, 4);

    constexpr int operations = 30000;

    for (int operation = 0; operation < operations; ++operation) {
        const int key = keyDistribution(rng);
        const int value = valueDistribution(rng);
        const int kind = operationDistribution(rng);

        switch (kind) {
            case 0: {// Add / insert-or-assign
                actual.Add(key, value);
                expected.insert_or_assign(key, value);
                break;
            }
            case 1: {// Remove
                const bool actualRemoved = actual.Remove(key);
                const bool expectedRemoved = expected.erase(key) != 0;
                EXPECT_EQ(actualRemoved, expectedRemoved) << "operation=" << operation;
                break;
            }
            case 2: {// Find
                int* actualValue = actual.Find(key);
                const auto expectedIt = expected.find(key);
                if (expectedIt == expected.end()) {
                    EXPECT_EQ(actualValue, nullptr) << "operation=" << operation;
                } else {
                    ASSERT_NE(actualValue, nullptr) << "operation=" << operation;
                    EXPECT_EQ(*actualValue, expectedIt->second) << "operation=" << operation;
                }
                break;
            }
            case 3: {// Contains
                EXPECT_EQ(actual.Contains(key), expected.contains(key)) << "operation=" << operation;
                break;
            }
            case 4: {// FindOrAdd with default-constructed mapped value
                int& actualValue = actual.FindOrAdd(key);
                auto [expectedIt, inserted] = expected.try_emplace(key, 0);
                (void)inserted;
                EXPECT_EQ(actualValue, expectedIt->second) << "operation=" << operation;

                // Mutate the returned reference to exercise reference correctness.
                actualValue = value;
                expectedIt->second = value;
                break;
            }
            default:
                FAIL() << "Unexpected operation type";
        }

        // Check the key touched by this operation immediately.
        const auto expectedIt = expected.find(key);
        int* actualValue = actual.Find(key);
        if (expectedIt == expected.end()) {
            EXPECT_EQ(actualValue, nullptr) << "operation=" << operation;
        } else {
            ASSERT_NE(actualValue, nullptr) << "operation=" << operation;
            EXPECT_EQ(*actualValue, expectedIt->second) << "operation=" << operation;
        }
    }

    ExpectMapMatchesReference(actual, expected, 0, 511);
}

TEST(MapDifferential, RandomizedConstantHashOperationsMatchReference) {
    HUH::Map<CollisionKey, int> actual;
    std::unordered_map<CollisionKey, int, CollisionKeyHasher> expected;

    std::mt19937 rng(0x5EED1234);
    std::uniform_int_distribution<std::uint32_t> keyDistribution(0, 95);
    std::uniform_int_distribution<int> valueDistribution(-5000, 5000);
    std::uniform_int_distribution<int> operationDistribution(0, 3);

    for (int operation = 0; operation < 10000; ++operation) {
        const CollisionKey key{keyDistribution(rng)};
        const int value = valueDistribution(rng);

        switch (operationDistribution(rng)) {
            case 0:
                actual.Add(key, value);
                expected.insert_or_assign(key, value);
                break;
            case 1: {
                const bool actualRemoved = actual.Remove(key);
                const bool expectedRemoved = expected.erase(key) != 0;
                EXPECT_EQ(actualRemoved, expectedRemoved);
                break;
            }
            case 2: {
                int* actualValue = actual.Find(key);
                const auto expectedIt = expected.find(key);
                if (expectedIt == expected.end()) {
                    EXPECT_EQ(actualValue, nullptr);
                } else {
                    ASSERT_NE(actualValue, nullptr);
                    EXPECT_EQ(*actualValue, expectedIt->second);
                }
                break;
            }
            case 3:
                EXPECT_EQ(actual.Contains(key), expected.contains(key));
                break;
        }
    }

    for (std::uint32_t key = 0; key < 96; ++key) {
        const auto expectedIt = expected.find(CollisionKey{key});
        int* actualValue = actual.Find(CollisionKey{key});
        if (expectedIt == expected.end()) {
            EXPECT_EQ(actualValue, nullptr) << "key=" << key;
        } else {
            ASSERT_NE(actualValue, nullptr) << "key=" << key;
            EXPECT_EQ(*actualValue, expectedIt->second) << "key=" << key;
        }
    }
}

// The current iterator constructor dereferences before skipping empty slots;
// end() also constructs an iterator from one-past-the-end pointers. Enable only
// after the iterator has been rewritten to use an index and lazy dereferencing.
TEST(MapIteration, RangeForVisitsEveryLiveEntryExactlyOnce) {
    HUH::Map<int, int> map;

    std::unordered_map<int, int> expected;
    for (int i = 0; i < 100; ++i) {
        map.Add(i, i * 2);
        expected.emplace(i, i * 2);
    }
    for (int i = 0; i < 100; i += 3) {
        map.Remove(i);
        expected.erase(i);
    }

    std::unordered_map<int, int> actual;
    for (auto&& [key, value] : map) {
        EXPECT_TRUE(actual.emplace(key, value).second) << "duplicate key yielded by iterator: " << key;
    }

    EXPECT_EQ(actual, expected);
}

}// namespace

GTEST_API_ int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
