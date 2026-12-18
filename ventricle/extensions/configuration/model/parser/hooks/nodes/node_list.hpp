#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <any>
#include <regex>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Parses a list of named nodes into a retained node collection.
	 *
	 * Register at "/nodes" with @ref NodeHook for each immediate child. Each entry must be a single-member object mapping a name to a definition.
	 * Names must be unique and start with an ASCII letter, followed only by ASCII letters, digits, or hyphens.
	 * @ref validate checks entry structure only to extract names safely, then checks name validity and uniqueness. @ref process dispatches entries in
	 * list order and requires each child to return exactly a non-null @c ns3::Ptr<INode> retaining a distinct node. Nested definition validation
	 * belongs to the selected child hook. Success returns exactly @c ns3::Ptr<IObservableNodes> in @c std::any, including a non-null empty collection
	 * for an empty list. A child error stops dispatch and returns no collection; simulator side effects from earlier children are not rolled back.
	 */
	class NodeListHook final : public IHook {
	public:
		/* IHook implementation*/
		VCLE_NODISCARD Error validate(const glz::generic& definition) const override;
		VCLE_NODISCARD Expected<std::any> process(const glz::generic& definition, ParserContext& context, IParserProxy* parser) override;

	private:
		std::regex namePattern_{"[A-Za-z][A-Za-z0-9-]*"};
	};

} // namespace vcle::config
