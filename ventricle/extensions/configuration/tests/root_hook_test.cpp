#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hooks_repository.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/holders.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/base/root.hpp>
#include <ventricle/extensions/configuration/model/parser/parser.hpp>

#include <any>
#include <functional>
#include <generator>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>
#include <gtest/gtest.h>

using namespace vcle;
using namespace vcle::config;

namespace {

	// Supplies a retained collection without constructing simulator nodes.
	class StubNodes final : public IObservableNodes {
	public:
		/* IObservableNodes implementation*/
		ns3::Ptr<const INode> lookupById(const std::string&) const override {
			return nullptr;
		}

		std::generator<ns3::Ptr<const INode>> nodes() const override {
			co_return;
		}
	};

	// Controls section results while exercising the real parser's hook dispatch.
	class StubSectionHook final : public IHook {
	public:
		/* IHook implementation*/
		Error validate(const glz::generic&) const override {
			return Error::success();
		}

		Expected<std::any> process(const glz::generic& definition, ParserContext& context, IParserProxy*) override {
			return onProcess(definition, context);
		}

	public:
		std::function<Expected<std::any>(const glz::generic&, ParserContext&)> onProcess;
	};

	// Routes the root to its implementation and every section to one controllable stub.
	class StubHooks final : public IHookRepository {
	public:
		/* IHookRepository implementation*/
		Expected<> add(const std::string&, ns3::Ptr<IHook>) override {
			return makeError("stub hooks are fixed");
		}

		Expected<ns3::Ptr<IHook>> get(const std::string& path) const override {
			paths.push_back(path);
			return path == "/" ? root : ns3::Ptr<IHook>(section);
		}

	public:
		ns3::Ptr<IHook> root = ns3::Create<RootHook>();
		ns3::Ptr<StubSectionHook> section = ns3::Create<StubSectionHook>();
		mutable std::vector<std::string> paths;
	};

} // namespace

TEST(RootHook, ReturnsErrorWhenRootIsNotAnObject) {
	RootHook hook;
	const std::vector<glz::generic> definitions{nullptr, true, 42, "nodes", glz::generic::array_t{}};

	for (const glz::generic& definition : definitions) {
		Error error = hook.validate(definition);
		EXPECT_TRUE(error);
	}

	Error error = hook.validate(glz::generic::object_t{});
	EXPECT_FALSE(error);
}

TEST(RootHook, ReturnsRetainedNodesWhenAllSectionsSucceed) {
	ns3::Ptr<IObservableNodes> nodes = ns3::Create<StubNodes>();
	ns3::Ptr<IRuntimeConfiguration> runtime;

	{
		ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
		hooks->section->onProcess = [&](const glz::generic& definition, ParserContext& context) -> Expected<std::any> {
			EXPECT_EQ(context.depth(), 1u);
			EXPECT_EQ(definition.get_object().at("name").get<std::string>(), context.path().substr(1));
			if (context.path() == "/nodes") {
				return std::any(nodes);
			}

			return std::any{};
		};
		Parser parser(hooks, {});
		std::string document;
		std::vector<std::string> expectedPaths{"/"};
		for (const std::string_view name : config::detail::holderNames) {
			document.insert(0, std::string(name) + ": {name: " + std::string(name) + "}\n");
			expectedPaths.push_back("/" + std::string(name));
		}

		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(document);

		ASSERT_TRUE(result) << toString(result.error());
		ASSERT_NE(*result, nullptr);
		EXPECT_EQ((*result)->nodes(), nodes);
		EXPECT_EQ(hooks->paths, expectedPaths);
		runtime = std::move(*result);
	}

	EXPECT_EQ(runtime->nodes(), nodes);
	EXPECT_EQ(nodes->GetReferenceCount(), 2u);
	ns3::Ptr<const IObservableNodes> retained = runtime->nodes();
	runtime = nullptr;
	nodes = nullptr;
	EXPECT_EQ(retained->lookupById("missing"), nullptr);
	EXPECT_EQ(retained->GetReferenceCount(), 1u);
}

TEST(RootHook, ReturnsNullNodesWhenNodesSectionIsAbsent) {
	ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
	hooks->section->onProcess = [](const glz::generic&, ParserContext&) -> Expected<std::any> { return std::any(42); };
	Parser parser(hooks, {});

	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("objects: {}\nx-ventricle-example: true\nunknown: {}"));

	ASSERT_TRUE(result) << toString(result.error());
	ASSERT_NE(*result, nullptr);
	EXPECT_EQ((*result)->nodes(), nullptr);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/objects"}));
}

TEST(RootHook, ReturnsEmptyRuntimeWhenDocumentHasNoSections) {
	ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
	Parser parser(hooks, {});

	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("{}"));

	ASSERT_TRUE(result) << toString(result.error());
	ASSERT_NE(*result, nullptr);
	EXPECT_EQ((*result)->nodes(), nullptr);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/"}));
}

TEST(RootHook, ReturnsNoRuntimeWhenAnySectionFails) {
	ns3::Ptr<IObservableNodes> nodes = ns3::Create<StubNodes>();
	std::string document;
	for (const std::string_view name : config::detail::holderNames) {
		document += std::string(name) + ": {}\n";
	}

	for (const std::string_view failedSection : config::detail::holderNames) {
		SCOPED_TRACE(failedSection);
		const std::string failedPath = "/" + std::string(failedSection);
		ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
		hooks->section->onProcess = [&](const glz::generic&, ParserContext& context) -> Expected<std::any> {
			if (context.path() == failedPath) {
				return makeError(std::errc::io_error, "section failed");
			}

			return context.path() == "/nodes" ? std::any(nodes) : std::any{};
		};
		Parser parser(hooks, {});

		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(document);

		ASSERT_FALSE(result);
		EXPECT_EQ(result.value_or(nullptr), nullptr);
		bool visited = false;
		result.error().handle([&](const EnumeratedErrorInfo<std::errc>& info) {
			visited = true;
			EXPECT_EQ(info.code(), std::errc::io_error);
			EXPECT_EQ(info.string(), "section failed");
		});
		EXPECT_TRUE(visited);
		EXPECT_EQ(hooks->paths.back(), failedPath);
		EXPECT_EQ(nodes->GetReferenceCount(), 1u);
	}
}

TEST(RootHook, ReturnsNoRuntimeWhenNodesResultCannotBeCast) {
	const std::vector<std::pair<std::any, std::string>> invalidResults{
		{std::any{}, "hook result has an unexpected type"},
		{42, "hook result has an unexpected type"},
		{ns3::Ptr<IObservableNodes>{}, "hook result contains a null pointer"},
		{ns3::Create<StubNodes>(), "hook result has an unexpected type"}
	};

	for (const std::pair<std::any, std::string>& sample : invalidResults) {
		SCOPED_TRACE(sample.second);
		ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
		hooks->section->onProcess = [&](const glz::generic&, ParserContext&) -> Expected<std::any> { return sample.first; };
		Parser parser(hooks, {});

		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("nodes: {}\ndefaults: {}"));

		ASSERT_FALSE(result);
		EXPECT_EQ(result.value_or(nullptr), nullptr);
		bool visited = false;
		result.error().handle([&](const StringErrorInfo& info) {
			visited = true;
			EXPECT_EQ(info.string(), sample.second);
		});
		EXPECT_TRUE(visited);
		EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes"}));
	}
}

TEST(RootHook, ReturnsFreshRuntimeWhenReusedAfterFailure) {
	ns3::Ptr<IObservableNodes> nodes = ns3::Create<StubNodes>();
	ns3::Ptr<StubHooks> hooks = ns3::Create<StubHooks>();
	hooks->section->onProcess = [&](const glz::generic&, ParserContext& context) -> Expected<std::any> {
		if (context.path() == "/nodes") {
			return std::any(nodes);
		}

		return makeError("section failed");
	};
	Parser parser(hooks, {});

	Expected<ns3::Ptr<IRuntimeConfiguration>> failed = parser.parse(std::string("nodes: {}\ndefaults: {}"));
	ASSERT_FALSE(failed);
	failed.error().handle();
	EXPECT_EQ(nodes->GetReferenceCount(), 1u);

	Expected<ns3::Ptr<IRuntimeConfiguration>> empty = parser.parse(std::string("{}"));
	ASSERT_TRUE(empty) << toString(empty.error());
	ASSERT_NE(*empty, nullptr);
	EXPECT_EQ((*empty)->nodes(), nullptr);

	Expected<ns3::Ptr<IRuntimeConfiguration>> successful = parser.parse(std::string("nodes: {}"));
	ASSERT_TRUE(successful) << toString(successful.error());
	ASSERT_NE(*successful, nullptr);
	EXPECT_EQ((*successful)->nodes(), nodes);
	EXPECT_EQ((*empty)->nodes(), nullptr);
}
