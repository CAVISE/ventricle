#include <ventricle/core/error.hpp>

#include <string>

#include <gtest/gtest.h>

using namespace vcle;

TEST(StringErrorInfo, OwnsMessageWhenSourceStringChanges) {
	std::string message = "missing {feature}";
	auto error = StringErrorInfo::create(message);
	message.clear();

	EXPECT_TRUE(static_cast<bool>(error));
	bool visited = false;
	error.handle([&](const StringErrorInfo& info) {
		visited = true;
		EXPECT_EQ(info.string(), "missing {feature}");
	});
	EXPECT_TRUE(visited);
}

TEST(StringErrorInfo, FormatsMessageWhenArgumentsAreProvided) {
	const std::string name = "feature";
	auto error = StringErrorInfo::create("missing {} at index {:02}", name, 7);

	EXPECT_TRUE(static_cast<bool>(error));
	bool visited = false;
	error.handle([&](const StringErrorInfo& info) {
		visited = true;
		EXPECT_EQ(info.string(), "missing feature at index 07");
	});
	EXPECT_TRUE(visited);
}

TEST(StringErrorInfo, PreservesBracesWhenLiteralHasNoFormatArguments) {
	auto error = StringErrorInfo::create("missing {} at {index}");

	EXPECT_TRUE(static_cast<bool>(error));
	error.handle([](const StringErrorInfo& info) { EXPECT_EQ(info.string(), "missing {} at {index}"); });
}

TEST(StringErrorInfo, ReturnsFailureWhenMessageIsEmpty) {
	auto error = StringErrorInfo::create("");

	EXPECT_TRUE(static_cast<bool>(error));
	error.handle([](const StringErrorInfo& info) { EXPECT_TRUE(info.string().empty()); });
}
