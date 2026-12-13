#pragma once

/**
 * @file
 * @brief Current parsing path, directive ownership, and lifecycle dispatch for configuration parsing.
 */

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>

#include <concepts>
#include <cstddef>
#include <string>
#include <vector>

#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Tracks the current parsing path and retains typed parser directives.
	 *
	 * The initial @ref path is "/" at @ref depth zero. Pair each successful @ref entry with @ref exit to track child paths and their directive scopes
	 * together.
	 *
	 * Register directives with @ref initialize, optionally apply @ref updateGlobally, and pair each successful @ref entry with @ref exit. Use @ref
	 * get to retain a directive by type. Lifecycle calls must not overlap or reenter this context, including through other contexts sharing its
	 * directives.
	 *
	 * An empty context is valid. Directives receive every global and block entry, including omitted values, and retain their own value history. @ref
	 * get requires RTTI.
	 * Lifecycle operations return @ref Error::success on success; a truthy @ref Error indicates failure.
	 */
	class ParserContext final {
	public:
		/// @brief Whether initialization is in progress or the context remains initialized.
		VCLE_NODISCARD bool active() const noexcept;

		/// @brief Current absolute configuration path, starting at "/".
		VCLE_NODISCARD const std::string& path() const noexcept;

		/// @brief Number of child scopes below the root path.
		VCLE_NODISCARD std::size_t depth() const noexcept;

		/**
		 * @brief Retain directives and initialize their default values.
		 * @pre No block scope is active.
		 * Marks the context @ref active before invoking directives. Success keeps it active until @ref deinitialize.
		 * @return An error for null directives, duplicate keys, or a directive initialization failure. Failure preserves the previous registration
		 * and active state; success replaces the registration.
		 */
		VCLE_NODISCARD Error initialize(std::vector<ns3::Ptr<IParserDirective>> directives);

		/**
		 * @brief Clear per-parse state and release directives without invoking their lifecycle callbacks.
		 * Marks the context inactive, restores the root path, and discards unfinished scopes. Call @ref initialize before reusing directives for
		 * another parse.
		 */
		void deinitialize() noexcept;

		/**
		 * @brief Apply global configuration to every directive in registration order.
		 * @param[in] definition JSON object whose direct members contain directive values. Missing keys are passed as null pointers; unknown keys are
		 * ignored.
		 * @pre No block scope is active.
		 * @return An error for a non-object or the first failed update. Earlier successful global updates remain applied.
		 */
		VCLE_NODISCARD Error updateGlobally(const glz::generic& definition);

		/**
		 * @brief Enter a child path and one block scope for every directive in registration order.
		 * @param[in] identifier Nonempty relative child component without slashes or wildcards.
		 * @param[in] definition Block with the same key lookup rules as @ref updateGlobally. Non-object blocks inherit enclosing directive values.
		 * @pre Any previous failed exit has been fully unwound.
		 * @return An error for an invalid identifier, unfinished exit, or failed directive update. Earlier successful entries and the path are
		 * unwound on failure. If unwinding also fails, both errors are returned and @ref exit must be retried before parsing continues.
		 */
		VCLE_NODISCARD Error entry(const std::string& identifier, const glz::generic& definition);

		/**
		 * @brief Restore one block's enclosing values in reverse registration order, then restore its parent path.
		 * @pre A block scope or an unfinished rollback is active.
		 * @return An error if a directive fails to exit. Successfully exited directives are not called again when retrying a
		 * failed exit; the child path remains active until unwinding completes.
		 */
		VCLE_NODISCARD Error exit();

		/**
		 * @brief Retain the first registered directive compatible with @p T.
		 * @return Null when no directive matches. A returned directive remains alive independently of context reinitialization or destruction.
		 */
		template <std::derived_from<IParserDirective> T>
		VCLE_NODISCARD ns3::Ptr<const T> get() const noexcept {
			for (const auto& directive : directives_) {
				if (auto typed = ns3::DynamicCast<const T>(directive)) {
					return typed;
				}
			}

			return nullptr;
		}

	private:
		std::vector<std::string> paths_{"/"};
		std::vector<ns3::Ptr<IParserDirective>> directives_;
		std::vector<std::size_t> frames_;
		bool active_ = false;
		bool unwinding_ = false;
	};

} // namespace vcle::config
