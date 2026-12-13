#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_proxy.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <any>

#include <ns3/simple-ref-count.h>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Validates and processes a configuration block selected by @ref IParserProxy.
	 *
	 * The parser calls @ref validate before @ref process for the same block. Implementations define the concrete result type stored in @c std::any
	 * and may delegate child declarations through @ref IParserProxy::process. The definition, context, and parser are borrowed only for the duration
	 * of each call. Parser commands operate within the active block scope.
	 *
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IHook : public ns3::SimpleRefCount<IHook> {
	public:
		virtual ~IHook() = default;

		/**
		 * @brief Check the block's shape and contents without processing declarations or changing parser state.
		 * @param[in] definition Parsed block to validate, such as a list for a global nodes hook.
		 * @return @ref Error::success when valid; otherwise an error describing the invalid block.
		 */
		VCLE_NODISCARD virtual Error validate(const glz::generic& definition) const = 0;

		/**
		 * @brief Process the current block and produce its result.
		 * @param[in] definition The same block accepted by @ref validate.
		 * @param[in,out] context Active parser context for the current block scope.
		 * @param[in,out] parser Non-null borrowed proxy for processing nested declarations within the current parser scope; must not be retained.
		 * @pre Validation succeeded for @p definition.
		 * @return A hook-defined value, an empty @c std::any for success without a value, or a processing error. Stored values must own their data or
		 * retain referenced runtime objects independently of the parsed document and parser.
		 */
		VCLE_NODISCARD virtual Expected<std::any> process(const glz::generic& definition, ParserContext& context, IParserProxy* parser) = 0;
	};

} // namespace vcle::config
