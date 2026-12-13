#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>

#include <string>

#include <glaze/core/context.hpp>
#include <glaze/core/reflect.hpp>

namespace vcle::config {

	/**
	 * @brief Convert a Glaze result into an owned @ref Error diagnostic.
	 * @param[in] message Description of the failed operation, prepended to Glaze's diagnostic.
	 * @return @ref Error::success when Glaze reports success; otherwise an error owning the Glaze error code name and custom message, without source
	 * locations or snippets.
	 */
	VCLE_NODISCARD inline Error fromGlazeError(const glz::error_ctx& error, const std::string& message) {
		if (!error) {
			return Error::success();
		}

		return StringErrorInfo::create("{}: {}", message, glz::format_error(error));
	}

} // namespace vcle::config
