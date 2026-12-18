#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/identifiers.hpp>
#include <ventricle/extensions/configuration/model/config/runtime_node.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/nodes/node.hpp>

#include <any>
#include <utility>

#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>

using namespace vcle;
using namespace vcle::config;

Error NodeHook::validate(const glz::generic& definition) const {
	if (!definition.is_object()) {
		return StringErrorInfo::create("node definition must be an object");
	}

	const glz::generic::object_t& members = definition.get_object();
	if (members.contains(identifiers::reference)) {
		return StringErrorInfo::create("node references are not supported");
	}

	const glz::generic::object_t::const_iterator applications = members.find(identifiers::applications);
	if (applications != members.end() && !applications->second.is_array()) {
		return StringErrorInfo::create("node applications must be a list");
	}

	const glz::generic::object_t::const_iterator devices = members.find(identifiers::netDevices);
	if (devices != members.end() && !devices->second.is_array()) {
		return StringErrorInfo::create("node net-devices must be a list");
	}

	return Error::success();
}

Expected<std::any> NodeHook::process(const glz::generic&, ParserContext&, IParserProxy*) {
	ns3::Ptr<INode> node = ns3::Create<RuntimeNode>();

	// shortcut: application and device sections are placeholders, install their contents when their hooks are implemented.
	return std::any(std::move(node));
}
