#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/helpers/hook_result.hpp>
#include <ventricle/extensions/configuration/identifiers.hpp>
#include <ventricle/extensions/configuration/model/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/holders.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/hooks/base/root.hpp>

#include <any>
#include <string>
#include <string_view>
#include <utility>

#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>

using namespace vcle;
using namespace vcle::config;

Error RootHook::validate(const glz::generic& definition) const {
	if (!definition.is_object()) {
		return StringErrorInfo::create("root configuration must be an object");
	}

	return Error::success();
}

Expected<std::any> RootHook::process(const glz::generic& definition, ParserContext&, IParserProxy* parser) {
	const glz::generic::object_t& members = definition.get_object();
	ns3::Ptr<IObservableNodes> nodes;

	for (const std::string_view name : detail::holderNames) {
		const glz::generic::object_t::const_iterator section = members.find(name);
		if (section == members.end()) {
			continue;
		}

		Expected<std::any> result = parser->process(std::string(name), section->second);
		if (!result) {
			return forwardError(result.error());
		}

		if (name == identifiers::nodes) {
			if (Expected<ns3::Ptr<IObservableNodes>> value = fromHookResultPtr<IObservableNodes>(std::move(result)); !value) {
				return forwardError(value.error());
			} else {
				nodes = std::move(*value);
			}
		}
	}

	ns3::Ptr<IRuntimeConfiguration> runtime = ns3::Create<RuntimeConfiguration>(std::move(nodes));
	return std::any(std::move(runtime));
}
