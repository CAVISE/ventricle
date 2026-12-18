#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/identifiers.hpp>
#include <ventricle/extensions/configuration/model/holders.hpp>
#include <ventricle/extensions/configuration/model/schema.hpp>
#include <ventricle/extensions/configuration/model/schema_context.hpp>

#include <expected>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <system_error>
#include <utility>

#include <ns3/type-id.h>

#include <glaze/json/schema.hpp>
#include <glaze/json/write.hpp>

using namespace vcle;

using namespace vcle::config;
using namespace vcle::config::detail;

Expected<std::string> vcle::config::generateSchema(std::span<const ns3::TypeId> types) {
	std::set<ns3::TypeId> seen;
	for (const auto& type : types) {
		if (!type.GetUid()) {
			return makeError(std::errc::invalid_argument, "uninitialized TypeId");
		}
		if (!seen.insert(type).second) {
			return makeError(std::errc::invalid_argument, "Duplicate exposed TypeId");
		}
	}

	glz::schema root{
		.title = "Ventricle auto-generated configuration schema. "
				 "This schema supports objects specifically provided at generation time - "
				 "refer to docs for how to use support your extensions",
		.description = "This root element provides access to simulator-devided extension types.",
		.type = "object",
		.additionalProperties = false,
	};

	Context ctx;
	root.properties.emplace();
	auto namedEntries = std::make_shared<glz::schema>();
	namedEntries->oneOf.emplace();

	for (const ns3::TypeId& id : types) {
		auto schema = ctx.withSchema(glz::schema{}).invoke([&]() { return ctx.schemaForID(id); });
		if (!schema) {
			return std::unexpected(std::move(schema.error()));
		}

		glz::schema named = *schema;
		if (!named.required) {
			named.required.emplace();
		}
		named.required->emplace_back(identifiers::typeId);
		(*named.properties)[identifiers::typeId].constant = ctx.store(id.GetName());
		namedEntries->oneOf->push_back(std::move(named));

		if (const auto& [_, hasInserted] = root.properties->try_emplace(ctx.store(id.GetName()), std::move(*schema)); !hasInserted) {
			return makeError(std::errc::file_exists, "type was already inserted into properties, duplicate found (type_name: {})", id.GetName());
		}
	}

	if (!types.empty()) {
		root.additionalProperties = namedEntries;
		// A named entry may itself use a registered TypeId as its ID.
		for (auto& [name, entry] : *root.properties) {
			glz::schema alternatives;
			alternatives.anyOf.emplace().push_back(std::move(entry));
			alternatives.anyOf->push_back(*namedEntries);
			entry = std::move(alternatives);
		}
	}

	// Holder entries follow the same rules as root entries, without recursively nesting holders.
	glz::schema holder;
	holder.type = "object";
	holder.properties = root.properties;
	holder.additionalProperties = root.additionalProperties;
	for (const auto name : holderNames) {
		(*root.properties)[name] = holder;
	}

	glz::schema nodeDefinition;
	nodeDefinition.type = "object";
	nodeDefinition.properties.emplace();
	(*nodeDefinition.properties)[identifiers::applications].type = "array";
	(*nodeDefinition.properties)[identifiers::netDevices].type = "array";

	glz::schema namedNode;
	namedNode.type = "object";
	namedNode.minProperties = 1;
	namedNode.maxProperties = 1;
	namedNode.additionalProperties = std::make_shared<glz::schema>(std::move(nodeDefinition));

	glz::schema& nodes = (*root.properties)[identifiers::nodes];
	nodes = glz::schema{
		.description = "List of named node definitions with unique IDs. Application and network device setup is not implemented yet.",
		.type = "array",
		.items = std::make_shared<glz::schema>(std::move(namedNode))
	};
	// shortcut: Glaze cannot express propertyNames, validate named-entry keys in NodeListHook until schema support is available.

	auto out = glz::write_json(root);
	if (!out.has_value()) {
		return makeError(std::errc::io_error, "failed to write JSON (error: {})", out.error().custom_error_message);
	}

	return *out;
}
