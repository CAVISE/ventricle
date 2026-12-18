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
	 * @brief Processes predefined root sections into a runtime configuration.
	 *
	 * Register at "/". Present sections are dispatched in @ref detail::holderNames order; omitted sections and other root members are skipped.
	 * The nodes hook must return exactly a non-null @c ns3::Ptr<IObservableNodes>. Other section results are discarded after checking for errors.
	 * Successful processing returns @c ns3::Ptr<IRuntimeConfiguration> in @c std::any, with nullptr nodes when the section is absent.
	 * Any section or result-conversion error stops processing and returns no runtime configuration. Section side effects are not rolled back.
	 */
	class RootHook final : public IHook {
	public:
		/* IHook implementation*/
		VCLE_NODISCARD Error validate(const glz::generic& definition) const override;
		VCLE_NODISCARD Expected<std::any> process(const glz::generic& definition, ParserContext& context, IParserProxy* parser) override;
	};

} // namespace vcle::config
