#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>

#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

namespace vcle::config {

	/**
	 * @brief Exposes the runtime's retained node collection.
	 *
	 * @ref nodes exposes every registered node exactly once, including ungrouped nodes. The returned pointer retains the collection independently
	 * of the runtime configuration; an omitted nodes section returns nullptr.
	 *
	 * Access follows the simulator-thread and lifetime contracts of @ref IObservableNodes.
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IRuntimeConfiguration : public ns3::SimpleRefCount<IRuntimeConfiguration> {
	public:
		virtual ~IRuntimeConfiguration() = default;

		VCLE_NODISCARD virtual ns3::Ptr<const IObservableNodes> nodes() const = 0;
	};

} // namespace vcle::config
