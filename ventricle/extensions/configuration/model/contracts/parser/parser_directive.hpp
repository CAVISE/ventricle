#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>

#include <string>

#include <ns3/simple-ref-count.h>

#include <glaze/json/generic_fwd.hpp>

namespace vcle::config {

	/**
	 * @brief Provides a service value that follows the parser's block scope.
	 *
	 * Call @ref initialize before optionally applying @ref updateGlobally. Pair each successful @ref updateOnEntry with @ref updateOnExit to restore
	 * the enclosing value. Failed operations leave the value and scope depth unchanged.
	 * Lifecycle operations return @ref Error::success on success; a truthy @ref Error indicates failure.
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IParserDirective : public ns3::SimpleRefCount<IParserDirective> {
	public:
		virtual ~IParserDirective() = default;

		/// @brief Establish the directive's default value before global or block updates.
		VCLE_NODISCARD virtual Error initialize() = 0;

		/**
		 * @brief Replace the default with the initial global value.
		 * @param[in] value Borrowed JSON value associated with @ref key, or null when the global configuration omits it. An omitted value preserves
		 * the default.
		 * @pre Initialization succeeded and no block scope is active.
		 */
		VCLE_NODISCARD virtual Error updateGlobally(const glz::generic* value) = 0;

		/**
		 * @brief Preserve the enclosing value and apply the value for a new block scope.
		 * @param[in] value Borrowed JSON value associated with @ref key, or null when the block omits it. Always push a scope; an omitted value
		 * inherits the enclosing value.
		 */
		VCLE_NODISCARD virtual Error updateOnEntry(const glz::generic* value) = 0;

		/**
		 * @brief Leave one block scope and restore the enclosing value.
		 * @return An error if no block scope is active; the initial value is never popped.
		 */
		VCLE_NODISCARD virtual Error updateOnExit() = 0;

		/// @brief Borrow the parser lookup key, such as "x-ventricle-feature", stable for this directive's lifetime.
		VCLE_NODISCARD virtual const std::string& key() const noexcept = 0;
	};

} // namespace vcle::config
