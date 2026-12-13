#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hooks_repository.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <any>
#include <filesystem>
#include <string>
#include <vector>

#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Loads configuration documents and processes them through the root hook.
	 *
	 * Retains the supplied @ref IHookRepository and directives. Each @ref parse call initializes its @ref ParserContext with the same directive
	 * instances and clears it before returning a result or error. Calls sharing directives must not overlap or reenter parsing. Documents use YAML
	 * syntax, including JSON objects.
	 *
	 * Global directives are applied before the hook registered at "/" validates and processes the document. Its result must hold a non-null
	 * @c ns3::Ptr<IRuntimeConfiguration> in @c std::any.
	 *
	 * Retain concrete instances with @ref ns3::Ptr and borrow @ref IParser or @ref IParserProxy pointers for calls. Each concrete instance has a
	 * single reference count.
	 *
	 * Hooks use @ref process to dispatch child identifiers relative to the current @ref ParserContext::path. The context tracks the path and depth,
	 * entering and exiting directive scopes through @ref ParserContext::entry and @ref ParserContext::exit. A failed exit blocks child dispatch until
	 * cleanup succeeds.
	 * @note Syntax validation follows Glaze, which currently accepts unfinished empty flow sequences.
	 * @note Exceptions propagate and leave parser state undefined; discard the parser after an exception.
	 */
	class Parser final : public IParser, public IParserProxy, public ns3::SimpleRefCount<Parser> {
	public:
		/// @pre @p hooks is non-null; a null repository aborts construction.
		Parser(ns3::Ptr<IHookRepository> hooks, std::vector<ns3::Ptr<IParserDirective>> directives);

		/* IParser implementation*/
		VCLE_NODISCARD Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::filesystem::path& path) override;
		VCLE_NODISCARD Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::string& definition) override;

		/* IParserProxy implementation*/
		/// @pre A document parse is active; calls outside parsing return an error.
		VCLE_NODISCARD Expected<std::any> process(const std::string& identifier, const glz::generic& definition) override;

	private:
		Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::filesystem::path& path, ParserContext& context);
		Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::string& definition, ParserContext& context);
		Expected<std::any> process(const std::string& identifier, const glz::generic& definition, ParserContext& context);
		Expected<ns3::Ptr<IRuntimeConfiguration>> root(const glz::generic& definition, ParserContext& context);

	private:
		ns3::Ptr<IHookRepository> hooks_;
		std::vector<ns3::Ptr<IParserDirective>> directives_;
		ParserContext context_;
	};

} // namespace vcle::config
