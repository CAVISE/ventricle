#pragma once

/**
 * @file
 * @brief Directive ownership, typed access, and lifecycle dispatch for configuration parsing.
 */

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>

#include <concepts>
#include <cstddef>
#include <memory>
#include <vector>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Owns typed directives and dispatches their parser lifecycle operations.
	 *
	 * Register directives with @ref initialize, optionally apply @ref updateGlobally, and pair each successful @ref entry with @ref exit. Use @ref
	 * get to borrow a directive by type. Lifecycle calls must not overlap or reenter this context.
	 *
	 * An empty context is valid. Directives receive every global and block entry, including omitted values, and retain their own value history. @ref
	 * get requires RTTI.
	 * Lifecycle operations return @ref Error::success on success; a truthy @ref Error indicates failure.
	 */
	class ParserContext final {
	public:
		/**
		 * @brief Take ownership of directives and initialize their default values.
		 * @pre No block scope is active.
		 * @return An error for null directives, duplicate keys, or a directive initialization failure. Failure preserves
		 * the previous registration; success replaces it.
		 */
		VCLE_NODISCARD Error initialize(std::vector<std::unique_ptr<IParserDirective>> directives);

		/**
		 * @brief Apply global configuration to every directive in registration order.
		 * @param[in] definition JSON object whose direct members contain directive values. Missing keys are passed as null pointers; unknown keys are
		 * ignored.
		 * @pre No block scope is active.
		 * @return An error for a non-object or the first failed update. Earlier successful global updates remain applied.
		 */
		VCLE_NODISCARD Error updateGlobally(const glz::generic& definition);

		/**
		 * @brief Enter one block scope for every directive in registration order.
		 * @param[in] definition JSON object with the same key lookup rules as @ref updateGlobally.
		 * @pre Any previous failed exit has been fully unwound.
		 * @return An error for a non-object or a failed directive update. Earlier successful entries are unwound on failure. If unwinding also fails,
		 * both errors are returned and @ref exit must be retried before parsing continues.
		 */
		VCLE_NODISCARD Error entry(const glz::generic& definition);

		/**
		 * @brief Restore one block's enclosing values in reverse registration order.
		 * @pre A block scope or an unfinished rollback is active.
		 * @return An error if a directive fails to exit. Successfully exited directives are not called again when retrying a
		 * failed exit; finish unwinding before parsing continues.
		 */
		VCLE_NODISCARD Error exit();

		/**
		 * @brief Borrow the first registered directive compatible with @p T.
		 * @return Null when no directive matches. The pointer remains valid until successful reinitialization or context destruction.
		 */
		template <std::derived_from<IParserDirective> T>
		VCLE_NODISCARD const T* get() const noexcept {
			for (const auto& directive : directives_) {
				if (const auto* typed = dynamic_cast<const T*>(directive.get())) {
					return typed;
				}
			}

			return nullptr;
		}

	private:
		std::vector<std::unique_ptr<IParserDirective>> directives_;
		std::vector<std::size_t> frames_;
	};

} // namespace vcle::config
