#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>

#include <any>
#include <string>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Provides the declaration-processing command available to parser hooks.
	 *
	 * Hooks use @ref process to delegate nested declarations without depending on document loading or the concrete parser. Parsed YAML blocks use the
	 * same @ref glz::generic representation as the other parser services. Calls are synchronous; recursive calls from hooks are supported, but
	 * concurrent calls are not.
	 *
	 * Interface pointers are borrowed for the duration of the hook call; hooks must not retain them.
	 */
	class IParserProxy {
	public:
		virtual ~IParserProxy() = default;

		/**
		 * @brief Validate and process one declaration through its selected @ref IHook.
		 * @param[in] identifier Nonempty, case-sensitive component to enter below the current configuration path, such as "nodes" or a node
		 * identifier. The resulting path must follow the concrete path syntax of @ref IHookRepository.
		 * @param[in] definition Parsed block borrowed for this call and any nested hook calls.
		 * @return The hook's result, or an error for an invalid identifier, failed hook resolution, failed validation, or failed processing. An empty
		 * @c std::any is a successful result without a value.
		 *
		 * Resolve the resulting path through @ref IHookRepository::get, then call @ref IHook::validate before @ref IHook::process; a validation error
		 * prevents processing. The hook delegates child blocks through recursive calls to this method. Restore the caller's parser path and depth
		 * before returning either a result or an error. Result values must not borrow from the parsed document or parser.
		 */
		VCLE_NODISCARD virtual Expected<std::any> process(const std::string& identifier, const glz::generic& definition) = 0;
	};

} // namespace vcle::config
