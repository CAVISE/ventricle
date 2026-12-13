#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>

#include <filesystem>
#include <string>

#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Processes configuration documents into reference-counted runtime configurations.
	 *
	 * Call @ref parse with a filesystem path for a file or a string for document text. Successful results are non-null and own their data
	 * independently of the input and parser.
	 * Interface pointers are borrowed; the owner of the concrete parser must outlive calls through this interface.
	 */
	class IParser {
	public:
		virtual ~IParser() = default;

		/**
		 * @brief Load and process the configuration document at @p path.
		 * @return A retained runtime configuration, or a file access, parsing, validation, or processing error.
		 */
		VCLE_NODISCARD virtual Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::filesystem::path& path) = 0;

		/**
		 * @brief Process configuration document text borrowed for this call.
		 * @return A retained runtime configuration, or a parsing, validation, or processing error.
		 */
		VCLE_NODISCARD virtual Expected<ns3::Ptr<IRuntimeConfiguration>> parse(const std::string& definition) = 0;
	};

} // namespace vcle::config
