#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>

#include <any>
#include <utility>

#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Extract an owned value from a hook result or propagate its error.
	 * @tparam T Exact type stored in @c std::any; no implicit conversions are performed.
	 * @return The stored value, the original hook error, or an error for an empty or mismatched @c std::any. Valid values such as zero, false, and
	 * null pointers are preserved.
	 */
	template <typename T>
	VCLE_NODISCARD Expected<T> fromHookResult(Expected<std::any>&& result) {
		if (!result) {
			return forwardError(result.error());
		}

		auto* value = std::any_cast<T>(&*result);
		if (!value) {
			return makeError("hook result has an unexpected type");
		}

		return std::move(*value);
	}

	/**
	 * @brief Extract a non-null retained pointer from a hook result.
	 * @tparam T Pointee type; the hook must store exactly @c ns3::Ptr<T> in its result.
	 * @return A non-null pointer, an error from @ref fromHookResult, or an error for a null pointer.
	 */
	template <typename T>
	VCLE_NODISCARD Expected<ns3::Ptr<T>> fromHookResultPtr(Expected<std::any>&& result) {
		Expected<ns3::Ptr<T>> value = fromHookResult<ns3::Ptr<T>>(std::move(result));

		if (!value) {
			return forwardError(value.error());
		} else if (!*value) {
			return makeError("hook result contains a null pointer");
		}

		return value;
	}

} // namespace vcle::config
