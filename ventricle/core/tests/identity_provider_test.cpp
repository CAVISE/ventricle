#include <ventricle/core/contracts/identities.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <utility>

#include <gtest/gtest.h>

using namespace vcle;

namespace {

	// Provides a scalar identity for insertion, lookup, and removal checks.
	struct NumericId {
		using Value = std::uint32_t;
	};

	// Shares the scalar type with NumericId to expose collisions between distinct keys.
	struct OtherNumericId {
		using Value = std::uint32_t;
	};

	// Exercises ownership and replacement of string identities.
	struct StringId {
		using Value = std::string;
	};

	// Supplies multiple fields to verify storage of a user-defined value.
	struct CompositeValue {
		std::uint32_t partition;
		std::string name;
	};

	// Associates the structured value with an identity key.
	struct CompositeId {
		using Value = CompositeValue;
	};

	// Omits the required Value alias to exercise key rejection.
	struct MissingValue {};

	// Checks that a key cannot use void as its stored value.
	struct VoidValue {
		using Value = void;
	};

	// Checks that a key cannot borrow its value through a reference type.
	struct ReferenceValue {
		using Value = std::string&;
	};

	// Checks that the declared value type must be unqualified.
	struct ConstValue {
		using Value = const std::string;
	};

	// Checks that array values are rejected instead of decaying to pointers.
	struct ArrayValue {
		using Value = char[8]; // NOLINT(modernize-avoid-c-arrays)
	};

	// Checks that stored values must support copying.
	struct MoveOnlyValue {
		using Value = std::unique_ptr<int>;
	};

	static_assert(IdentityKey<NumericId>);
	static_assert(IdentityKey<StringId>);
	static_assert(IdentityKey<CompositeId>);
	static_assert(!IdentityKey<int>);
	static_assert(!IdentityKey<MissingValue>);
	static_assert(!IdentityKey<VoidValue>);
	static_assert(!IdentityKey<ReferenceValue>);
	static_assert(!IdentityKey<ConstValue>);
	static_assert(!IdentityKey<ArrayValue>);
	static_assert(!IdentityKey<MoveOnlyValue>);

} // namespace

TEST(IdentityProvider, FindsAndErasesNothingWhenIdentityIsNotSet) {
	IdentityProvider provider;

	EXPECT_EQ(provider.find<NumericId>(), nullptr);
	EXPECT_FALSE(provider.erase<NumericId>());
}

TEST(IdentityProvider, KeepsValuesIndependentWhenKeysShareValueType) {
	IdentityProvider provider;
	provider.set<NumericId>(12);
	provider.set<OtherNumericId>(34);
	provider.set<NumericId>(56);

	ASSERT_NE(provider.find<NumericId>(), nullptr);
	ASSERT_NE(provider.find<OtherNumericId>(), nullptr);
	EXPECT_EQ(*provider.find<NumericId>(), 56u);
	EXPECT_EQ(*provider.find<OtherNumericId>(), 34u);

	EXPECT_TRUE(provider.erase<NumericId>());
	EXPECT_EQ(provider.find<NumericId>(), nullptr);
	EXPECT_FALSE(provider.erase<NumericId>());
	ASSERT_NE(provider.find<OtherNumericId>(), nullptr);
	EXPECT_EQ(*provider.find<OtherNumericId>(), 34u);
}

TEST(IdentityProvider, CopiesAndReplacesStringValues) {
	IdentityProvider provider;
	std::string value = "original";
	provider.set<StringId>(value);
	value = "changed";

	ASSERT_NE(provider.find<StringId>(), nullptr);
	EXPECT_EQ(*provider.find<StringId>(), "original");

	provider.set<StringId>("replacement");

	ASSERT_NE(provider.find<StringId>(), nullptr);
	EXPECT_EQ(*provider.find<StringId>(), "replacement");
}

TEST(IdentityProvider, StoresAndFindsValueWhenIdentityIsStructured) {
	IdentityProvider provider;
	provider.set<CompositeId>({.partition = 7, .name = "entry"});

	const auto* value = std::as_const(provider).find<CompositeId>();

	ASSERT_NE(value, nullptr);
	EXPECT_EQ(value->partition, 7u);
	EXPECT_EQ(value->name, "entry");
}

TEST(IdentityProvider, PreservesBorrowedValueWhenOtherIdentitiesChange) {
	IdentityProvider provider;
	provider.set<StringId>("stable");
	const auto* value = provider.find<StringId>();

	provider.set<NumericId>(12);
	provider.set<NumericId>(34);
	provider.erase<NumericId>();

	ASSERT_NE(value, nullptr);
	EXPECT_EQ(provider.find<StringId>(), value);
	EXPECT_EQ(*value, "stable");
}
