#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <any>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Creates a runtime node from a nested node definition.
	 *
	 * Register under "/nodes" using a single-component wildcard. The definition must be an object; optional applications and net-devices sections
	 * must be lists. Their contents and other members are not applied yet. Node references are rejected until reference resolution is implemented.
	 * Processing returns exactly a non-null @c ns3::Ptr<INode> in @c std::any. The new node has no applications, devices, or mobility model.
	 * Created ns-3 nodes remain registered until @ref ns3::Simulator::Destroy, including when a later hook fails.
	 */
	class NodeHook final : public IHook {
	public:
		/* IHook implementation*/
		VCLE_NODISCARD Error validate(const glz::generic& definition) const override;
		VCLE_NODISCARD Expected<std::any> process(const glz::generic& definition, ParserContext& context, IParserProxy* parser) override;
	};

} // namespace vcle::config
