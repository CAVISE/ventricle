#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>

#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Retains the node collection produced by configuration parsing.
	 */
	class RuntimeConfiguration final : public IRuntimeConfiguration {
	public:
		explicit RuntimeConfiguration(ns3::Ptr<const IObservableNodes> nodes = nullptr);

		/* IRuntimeConfiguration implementation*/
		VCLE_NODISCARD ns3::Ptr<const IObservableNodes> nodes() const override;

	private:
		ns3::Ptr<const IObservableNodes> nodes_;
	};

} // namespace vcle::config
