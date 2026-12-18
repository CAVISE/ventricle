#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/helpers/hook_result.hpp>
#include <ventricle/extensions/configuration/model/config/node_collection.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/nodes/node_list.hpp>

#include <any>
#include <map>
#include <regex>
#include <string>
#include <unordered_set>
#include <utility>

#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>

using namespace vcle;
using namespace vcle::config;

namespace {

	// Callers validate the entry shape before accessing its sole ID/body pair.
	const glz::generic::object_t::value_type& nodeEntry(const glz::generic& entry) {
		return *entry.get_object().begin();
	}

} // namespace

Error NodeListHook::validate(const glz::generic& definition) const {
	if (!definition.is_array()) {
		return StringErrorInfo::create("nodes must be a list");
	}

	std::unordered_set<std::string> names;
	for (const glz::generic& entry : definition.get_array()) {
		if (!entry.is_object() || entry.get_object().size() != 1) {
			return StringErrorInfo::create("node entry must be a single named definition");
		}

		const std::string& name = nodeEntry(entry).first;
		if (!std::regex_match(name, namePattern_)) {
			return StringErrorInfo::create("node name must start with an ASCII letter and contain only ASCII letters, digits, or hyphens");
		}

		if (const auto& [_, ok] = names.insert(name); !ok) {
			return StringErrorInfo::create("node names must be unique");
		}
	}

	return Error::success();
}

Expected<std::any> NodeListHook::process(const glz::generic& definition, ParserContext&, IParserProxy* parser) {
	std::map<std::string, ns3::Ptr<INode>> nodes;
	std::unordered_set<const INode*> instances;

	for (const glz::generic& entry : definition.get_array()) {
		const auto& [name, body] = nodeEntry(entry);
		if (Expected<ns3::Ptr<INode>> node = fromHookResultPtr<INode>(parser->process(name, body)); !node) {
			return forwardError(node.error());
		} else if (!instances.insert(ns3::PeekPointer(*node)).second) {
			return makeError("node hook returned an already collected node");
		} else {
			nodes.emplace(name, std::move(*node));
		}
	}

	ns3::Ptr<IObservableNodes> collection = ns3::Create<NodeCollection>(std::move(nodes));
	return std::any(std::move(collection));
}
