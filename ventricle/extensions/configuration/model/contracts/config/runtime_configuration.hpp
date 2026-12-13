#pragma once

#include <ventricle/core/defs.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_channels.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_groups.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>

#include <ns3/simple-ref-count.h>

namespace vcle::config {

	/**
	 * @brief Exposes the runtime's node, group, and channel collections through composed interfaces.
	 *
	 * Implementations own the collections and return references valid until runtime destruction. @ref nodes exposes every registered node exactly
	 * once, including ungrouped nodes; @ref groups exposes every registered group. The node and group collections refer to the same runtime nodes.
	 * @ref channels exposes every registered channel.
	 *
	 * Access follows the simulator-thread and lifetime contracts of @ref IObservableNodes, @ref IObservableGroups, and @ref IObservableChannels.
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IRuntimeConfiguration : public ns3::SimpleRefCount<IRuntimeConfiguration> {
	public:
		virtual ~IRuntimeConfiguration() = default;

		VCLE_NODISCARD virtual const IObservableNodes& nodes() const = 0;
		VCLE_NODISCARD virtual const IObservableGroups& groups() const = 0;
		VCLE_NODISCARD virtual const IObservableChannels& channels() const = 0;
	};

} // namespace vcle::config
