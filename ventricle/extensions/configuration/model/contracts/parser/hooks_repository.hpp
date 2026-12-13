#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>

#include <cstdint>
#include <string>

#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

namespace vcle::config {

	/**
	 * @brief Registers parser hooks by configuration path patterns and resolves concrete paths.
	 *
	 * Use @ref add to register patterns, then @ref get to resolve concrete paths such as "/nodes/car-1". Paths are absolute,
	 * case-sensitive, slash-separated sequences of nonempty components; "/" denotes the document root. Other paths must not have trailing or repeated
	 * slashes. Slash is reserved as a separator; components cannot contain it.
	 *
	 * A pattern component consisting of a single asterisk matches exactly one component. Other uses of asterisks, including recursive wildcards, are
	 * invalid; lookup paths contain no asterisks. Matching covers the entire path. The matching pattern with the most literal components wins, so an
	 * exact path overrides wildcard patterns. A tie is an error, independent of registration order, even when the tied patterns share a hook.
	 *
	 * The repository copies pattern strings and retains hooks through @ref ns3::Ptr. Lookups return the registered instance, which may outlive the
	 * repository. Failures carry @ref ErrorCode in an @ref EnumeratedErrorInfo payload. Calls are not synchronized.
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IHookRepository : public ns3::SimpleRefCount<IHookRepository> {
	public:
		/// @brief Distinguishes registration and path-resolution failures.
		enum class ErrorCode : std::int_fast8_t {
			INVALID_PATTERN,   ///< The registration pattern violates the path or wildcard syntax.
			NULL_HOOK,		   ///< Registration received a null hook.
			DUPLICATE_PATTERN, ///< The same pattern is already registered.
			INVALID_PATH,	   ///< The lookup path violates the concrete path syntax.
			NO_MATCHING_HOOK,  ///< No registered pattern matches the entire path.
			AMBIGUOUS_MATCH,   ///< Multiple matching patterns share the highest specificity.
		};

		virtual ~IHookRepository() = default;

		/**
		 * @brief Retain a hook under a path pattern without replacing an existing registration.
		 * @param[in] pattern Absolute configuration path, optionally containing single-component wildcards.
		 * @param[in] hook Non-null hook to share with the repository; one instance may serve multiple patterns.
		 * @return Success, or @ref ErrorCode::INVALID_PATTERN, @ref ErrorCode::NULL_HOOK, or @ref ErrorCode::DUPLICATE_PATTERN.
		 *
		 * Overlapping patterns are allowed; @ref get resolves specificity and reports ambiguous matches. Failed registration leaves the repository
		 * unchanged.
		 */
		VCLE_NODISCARD virtual Expected<> add(const std::string& pattern, ns3::Ptr<IHook> hook) = 0;

		/**
		 * @brief Return a retained reference to the most specific hook for a concrete configuration path.
		 * @param[in] path Absolute configuration path without wildcards, including identifier components.
		 * @return A non-null hook, or @ref ErrorCode::INVALID_PATH, @ref ErrorCode::NO_MATCHING_HOOK, or @ref ErrorCode::AMBIGUOUS_MATCH.
		 *
		 * Lookup does not invoke @ref IHook::validate or @ref IHook::process; the parser invokes them on the selected hook.
		 */
		VCLE_NODISCARD virtual Expected<ns3::Ptr<IHook>> get(const std::string& path) const = 0;
	};

} // namespace vcle::config
