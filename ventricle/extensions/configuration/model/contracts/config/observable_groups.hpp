#pragma once

/**
 * @file
 * @brief Shared read-only node group lookup and traversal contract.
 */

#include <ventricle/core/contracts/node_group.hpp>
#include <ventricle/core/defs.hpp>

#include <generator>
#include <string>

#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Provides lookup and traversal of runtime node groups.
	 *
	 * Group identifiers are unique in a namespace separate from node identifiers. Use @ref lookupById for lookup and @ref groups for traversal.
	 *
	 * Access is confined to the simulator thread. Returned @ref ns3::Ptr values retain groups independently of the collection's lifetime. The
	 * collection must outlive its generators and must not change structurally during traversal.
	 */
	class IObservableGroups {
	public:
		virtual ~IObservableGroups() = default;

		/// Retain the matching group, or return nullptr for an absent or empty identifier.
		VCLE_NODISCARD virtual ns3::Ptr<const INodeGroup> lookupById(const std::string& id) const = 0;

		/// Yield each group exactly once in unspecified order; call again for a new single-pass traversal.
		VCLE_NODISCARD virtual std::generator<ns3::Ptr<const INodeGroup>> groups() const = 0;
	};

} // namespace vcle::config
