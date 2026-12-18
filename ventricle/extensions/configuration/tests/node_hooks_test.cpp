#include <ventricle/core/contracts/identities.hpp>
#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/config/runtime_node.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hooks_repository.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/base/root.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/nodes/node.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/nodes/node_list.hpp>
#include <ventricle/extensions/configuration/model/parser/parser.hpp>
#include <ventricle/extensions/configuration/model/schema.hpp>

#include <any>
#include <array>
#include <cstddef>
#include <functional>
#include <iterator>
#include <set>
#include <string>
#include <system_error>
#include <vector>

#include <ns3/constant-position-mobility-model.h>
#include <ns3/node-list.h>
#include <ns3/node.h>
#include <ns3/object.h>
#include <ns3/ptr.h>
#include <ns3/random-variable-stream.h>
#include <ns3/simulator.h>

#include <glaze/json/generic_fwd.hpp>
#include <glaze/json/read.hpp>
#include <gtest/gtest.h>

using namespace vcle;
using namespace vcle::config;

namespace {

	// Allows a child hook to return failures or malformed results through the real parser.
	class ResultHook final : public IHook {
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

	// Supplies the three node parsing routes without implementing a general hook repository.
	class NodeHooks final : public IHookRepository {
	public:
		/* IHookRepository implementation*/
		Expected<> add(const std::string&, ns3::Ptr<IHook>) override {
			return makeError("test hook routes are fixed");
		}

		Expected<ns3::Ptr<IHook>> get(const std::string& path) const override {
			paths.push_back(path);
			if (path == "/") {
				return root;
			}
			if (path == "/nodes") {
				return list;
			}
			if (path.starts_with("/nodes/")) {
				return node;
			}

			return makeError("unexpected test hook path");
		}

	public:
		ns3::Ptr<IHook> root = ns3::Create<RootHook>();
		ns3::Ptr<IHook> list = ns3::Create<NodeListHook>();
		ns3::Ptr<IHook> node = ns3::Create<NodeHook>();
		mutable std::vector<std::string> paths;
	};

	// Removes ns-3 nodes and scheduled initialization events after every case, including failures.
	class NodeHookTest : public testing::Test {
	protected:
		/* testing::Test implementation*/
		void TearDown() override {
			ns3::Simulator::Destroy();
		}
	};

	// Reuses simulator cleanup while naming each suite after its subject.
	using NodeListHookTest = NodeHookTest;
	using RuntimeNodeTest = NodeHookTest;

	// Identifies one independently owned protocol identity in the runtime-node test.
	struct TestIdentity {
		using Value = int;
	};

} // namespace

TEST_F(RuntimeNodeTest, ReturnsIdentitiesAndAggregatedMobilityWhenNodeIsRetained) {
	ns3::Ptr<RuntimeNode> node = ns3::Create<RuntimeNode>();
	ns3::Ptr<const INode> retained = node;
	ASSERT_EQ(ns3::NodeList::GetNNodes(), 1u);
	EXPECT_EQ(node->mobility(), nullptr);
	EXPECT_EQ(retained->mobility(), nullptr);

	node->identities()->set<TestIdentity>(42);
	ASSERT_NE(retained->identities()->find<TestIdentity>(), nullptr);
	EXPECT_EQ(*retained->identities()->find<TestIdentity>(), 42);

	ns3::Ptr<ns3::ConstantPositionMobilityModel> mobility = ns3::CreateObject<ns3::ConstantPositionMobilityModel>();
	ns3::NodeList::GetNode(0)->AggregateObject(mobility);
	EXPECT_EQ(node->mobility(), mobility);
	EXPECT_EQ(retained->mobility(), mobility);

	node = nullptr;
	EXPECT_EQ(retained->mobility(), mobility);
	EXPECT_EQ(*retained->identities()->find<TestIdentity>(), 42);
}

TEST_F(NodeListHookTest, ReturnsRetainedNodesWhenEntriesAreNamedDefinitions) {
	ns3::Ptr<const IObservableNodes> collection;
	{
		ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
		Parser parser(hooks, {});
		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string(R"(nodes:
  - a:
      applications:
        - echo:
            x-ventricle-type: "apps::EchoServer"
      net-devices:
        - p2p:
            x-ventricle-type: "nic::P2PNetDevice"
  - b:
      applications: []
  - c: {}
)"));

		ASSERT_TRUE(result) << toString(result.error());
		collection = (*result)->nodes();
		EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/a", "/nodes/b", "/nodes/c"}));
	}

	ASSERT_NE(collection, nullptr);
	ASSERT_EQ(ns3::NodeList::GetNNodes(), 3u);
	EXPECT_EQ(collection->lookupById(""), nullptr);
	EXPECT_EQ(collection->lookupById("missing"), nullptr);
	EXPECT_EQ(collection->lookupById("A"), nullptr);

	std::set<const INode*> expected;
	for (const std::string& name : {std::string("a"), std::string("b"), std::string("c")}) {
		ns3::Ptr<const INode> node = collection->lookupById(name);
		ASSERT_NE(node, nullptr);
		EXPECT_NE(node->identities(), nullptr);
		EXPECT_EQ(node->mobility(), nullptr);
		expected.insert(ns3::PeekPointer(node));
	}
	EXPECT_EQ(expected.size(), 3u);

	for (int pass = 0; pass < 2; ++pass) {
		std::set<const INode*> visited;
		std::size_t count = 0;
		for (const ns3::Ptr<const INode>& node : collection->nodes()) {
			visited.insert(ns3::PeekPointer(node));
			++count;
		}
		EXPECT_EQ(visited, expected);
		EXPECT_EQ(count, 3u);
	}

	for (unsigned int index = 0; index < ns3::NodeList::GetNNodes(); ++index) {
		EXPECT_EQ(ns3::NodeList::GetNode(index)->GetNApplications(), 0u);
		EXPECT_EQ(ns3::NodeList::GetNode(index)->GetNDevices(), 0u);
	}

	ns3::Ptr<const INode> retained = collection->lookupById("a");
	collection = nullptr;
	EXPECT_EQ(retained->GetReferenceCount(), 1u);
	EXPECT_NE(retained->identities(), nullptr);
}

TEST_F(NodeListHookTest, ReturnsEmptyCollectionWhenListIsEmpty) {
	ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
	Parser parser(hooks, {});
	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("nodes: []"));

	ASSERT_TRUE(result) << toString(result.error());
	ns3::Ptr<const IObservableNodes> collection = (*result)->nodes();
	ASSERT_NE(collection, nullptr);
	EXPECT_EQ(collection->lookupById("a"), nullptr);
	EXPECT_TRUE(collection->nodes().begin() == std::default_sentinel);
	EXPECT_EQ(ns3::NodeList::GetNNodes(), 0u);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes"}));
}

TEST_F(NodeListHookTest, ReturnsNodesWhenIdsStartWithLettersAndUseLettersDigitsOrHyphens) {
	ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
	Parser parser(hooks, {});
	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(
		std::string(R"({"nodes": [{"a": {}}, {"Z": {}}, {"Node-42": {}}, {"a0-B": {}}, {"Node": {}}, {"node": {}}, {"trailing-": {}}]})")
	);

	ASSERT_TRUE(result) << toString(result.error());
	ns3::Ptr<const IObservableNodes> collection = (*result)->nodes();
	ASSERT_NE(collection, nullptr);
	for (const std::string& name : std::vector<std::string>{"a", "Z", "Node-42", "a0-B", "Node", "node", "trailing-"}) {
		EXPECT_NE(collection->lookupById(name), nullptr) << name;
	}
	EXPECT_NE(collection->lookupById("Node"), collection->lookupById("node"));
}

TEST_F(NodeListHookTest, ReturnsErrorBeforeDispatchWhenListShapeOrNamesAreInvalid) {
	const std::vector<std::string> lists{
		"null",
		"true",
		"42",
		"\"a\"",
		"{}",
		"[null]",
		"[true]",
		"[42]",
		"[[]]",
		"[{}]",
		R"([{"a": {}, "b": {}}])",
		R"(["a"])",
		R"([{"": {}}])",
		R"([{"7node": {}}])",
		R"([{"-node": {}}])",
		R"([{"node_name": {}}])",
		R"([{"node name": {}}])",
		R"([{"node\tname": {}}])",
		R"([{"node\n": {}}])",
		R"([{"\u00e9": {}}])",
		R"([{"a/b": {}}])",
		R"([{"a*b": {}}])",
		R"([{"a": {}}, {"a": {}}])",
		R"([{"valid": {}}, {"a": null, "applications": []}])",
		R"([{"valid": {}}, "a"])",
		R"([{"valid": {}}, 42])"
	};

	for (const std::string& list : lists) {
		SCOPED_TRACE(list);
		ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
		Parser parser(hooks, {});
		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("{\"nodes\": " + list + "}"));

		ASSERT_FALSE(result);
		result.error().handle();
		EXPECT_EQ(ns3::NodeList::GetNNodes(), 0u);
		EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes"}));
	}
}

TEST(NodeHook, ReturnsErrorWhenDefinitionIsNotAnObject) {
	NodeHook hook;
	for (const glz::generic& definition : std::vector<glz::generic>{nullptr, true, 42, "a", glz::generic::array_t{}}) {
		Error error = hook.validate(definition);
		EXPECT_TRUE(error);
	}
}

TEST_F(NodeHookTest, ReturnsErrorWhenDefinitionIsInvalid) {
	const std::vector<std::string> definitions{
		"null",
		"true",
		"42",
		"[]",
		R"("b")",
		R"({"applications": null})",
		R"({"applications": {}})",
		R"({"applications": 42})",
		R"({"applications": "echo"})",
		R"({"net-devices": null})",
		R"({"net-devices": {}})",
		R"({"net-devices": true})",
		R"({"net-devices": "p2p"})",
		R"({"x-ventricle-reference": "other"})"
	};

	for (const std::string& definition : definitions) {
		SCOPED_TRACE(definition);
		ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
		Parser parser(hooks, {});
		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string(R"({"nodes": [{"a": )" + definition + "}]}"));

		ASSERT_FALSE(result);
		result.error().handle();
		EXPECT_EQ(ns3::NodeList::GetNNodes(), 0u);
		EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/a"}));
	}
}

TEST_F(NodeListHookTest, ReturnsErrorAndCanBeReusedWhenAChildFails) {
	ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
	ns3::Ptr<ResultHook> child = ns3::Create<ResultHook>();
	ns3::Ptr<INode> first;
	child->onProcess = [&](const glz::generic& definition, ParserContext& context) -> Expected<std::any> {
		EXPECT_EQ(context.depth(), 2u);
		if (context.path() == "/nodes/a") {
			EXPECT_TRUE(definition.get_object().at("marker").get<bool>());
			first = ns3::Create<RuntimeNode>();
			return std::any(first);
		}

		EXPECT_EQ(context.path(), "/nodes/b");
		EXPECT_TRUE(definition.get_object().empty());
		return makeError(std::errc::io_error, "child failed");
	};
	hooks->node = child;
	Parser parser(hooks, {});
	Expected<ns3::Ptr<IRuntimeConfiguration>> failed = parser.parse(std::string(R"({"nodes": [{"a": {"marker": true}}, {"b": {}}, {"c": {}}]})"));

	ASSERT_FALSE(failed);
	bool handled = false;
	failed.error().handle([&](const EnumeratedErrorInfo<std::errc>& info) {
		handled = true;
		EXPECT_EQ(info.code(), std::errc::io_error);
		EXPECT_EQ(info.string(), "child failed");
	});
	EXPECT_TRUE(handled);
	ASSERT_NE(first, nullptr);
	EXPECT_EQ(first->GetReferenceCount(), 1u);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/a", "/nodes/b"}));

	hooks->node = ns3::Create<NodeHook>();
	hooks->paths.clear();
	Expected<ns3::Ptr<IRuntimeConfiguration>> successful = parser.parse(std::string("nodes: [{b: {}}]"));
	ASSERT_TRUE(successful) << toString(successful.error());
	EXPECT_EQ((*successful)->nodes()->lookupById("a"), nullptr);
	EXPECT_NE((*successful)->nodes()->lookupById("b"), nullptr);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/b"}));
	EXPECT_EQ(ns3::NodeList::GetNNodes(), 2u);
}

TEST_F(NodeListHookTest, ReturnsErrorWhenChildResultHasWrongTypeOrNullPointer) {
	const std::vector<std::any> results{std::any{}, 42, ns3::Ptr<INode>{}, ns3::Create<RuntimeNode>()};
	for (const std::any& value : results) {
		ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
		ns3::Ptr<ResultHook> child = ns3::Create<ResultHook>();
		child->onProcess = [&](const glz::generic&, ParserContext&) -> Expected<std::any> { return value; };
		hooks->node = child;
		Parser parser(hooks, {});
		Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("nodes: [{a: {}}, {b: {}}]"));

		ASSERT_FALSE(result);
		result.error().handle();
		EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/a"}));
	}
}

TEST_F(NodeListHookTest, ReturnsErrorWhenChildReusesAnAlreadyCollectedNode) {
	ns3::Ptr<INode> node = ns3::Create<RuntimeNode>();
	ns3::Ptr<NodeHooks> hooks = ns3::Create<NodeHooks>();
	ns3::Ptr<ResultHook> child = ns3::Create<ResultHook>();
	child->onProcess = [&](const glz::generic&, ParserContext&) -> Expected<std::any> { return std::any(node); };
	hooks->node = child;
	Parser parser(hooks, {});
	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parser.parse(std::string("nodes: [{a: {}}, {b: {}}, {c: {}}]"));

	ASSERT_FALSE(result);
	bool handled = false;
	result.error().handle([&](const StringErrorInfo& info) {
		handled = true;
		EXPECT_EQ(info.string(), "node hook returned an already collected node");
	});
	EXPECT_TRUE(handled);
	EXPECT_EQ(node->GetReferenceCount(), 1u);
	EXPECT_EQ(hooks->paths, (std::vector<std::string>{"/", "/nodes", "/nodes/a", "/nodes/b"}));
}

TEST(ConfigurationSchema, DescribesNodeListsWhenOtherHoldersContainExposedTypes) {
	const std::array<ns3::TypeId, 1> types{ns3::ConstantRandomVariable::GetTypeId()};
	Expected<std::string> result = generateSchema(types);
	ASSERT_TRUE(result) << toString(result.error());
	glz::generic schema;
	ASSERT_FALSE(glz::read_json(schema, *result));

	glz::generic& properties = schema["properties"];
	glz::generic& nodes = properties["nodes"];
	EXPECT_EQ(nodes["type"].get<std::string>(), "array");
	const glz::generic::object_t& named = nodes["items"].get_object();
	EXPECT_EQ(named.at("type").get<std::string>(), "object");
	EXPECT_EQ(named.at("minProperties").get<double>(), 1);
	EXPECT_EQ(named.at("maxProperties").get<double>(), 1);
	const glz::generic::object_t& body = named.at("additionalProperties").get_object();
	EXPECT_EQ(body.at("type").get<std::string>(), "object");
	const glz::generic::object_t& sections = body.at("properties").get_object();
	EXPECT_EQ(sections.at("applications").get_object().at("type").get<std::string>(), "array");
	EXPECT_EQ(sections.at("net-devices").get_object().at("type").get<std::string>(), "array");
	EXPECT_EQ(properties["objects"]["type"].get<std::string>(), "object");
	EXPECT_TRUE(properties["objects"]["properties"].get_object().contains("ns3::ConstantRandomVariable"));
}
