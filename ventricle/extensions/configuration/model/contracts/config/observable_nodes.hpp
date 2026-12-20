#pragma once

/**
 * @file
 * @brief Shared read-only node lookup and traversal contract for runtimes and groups.
 */

#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/defs.hpp>

#include <generator>
#include <string>

#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

namespace vcle::config {

	/**
	 * @brief Provides lookup and traversal of a collection of runtime nodes.
	 *
	 * Nodes have stable, nonempty, runtime-wide string identifiers independent of mutable protocol identities. A collection contains each node at
	 * most once. Use @ref lookupById for lookup and @ref nodes for traversal.
	 *
	 * Access is confined to the simulator thread. Returned @ref ns3::Ptr values retain nodes independently of the collection's lifetime. The
	 * collection must outlive its generators and must not change structurally during traversal.
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class IObservableNodes : public ns3::SimpleRefCount<IObservableNodes> {
	public:
		virtual ~IObservableNodes() = default;

		/// Retain the matching node in this collection, or return nullptr for an absent or empty identifier.
		VCLE_NODISCARD virtual ns3::Ptr<const INode> lookupById(const std::string& id) const = 0;

		/// Yield each node exactly once in unspecified order; call again for a new single-pass traversal.
		VCLE_NODISCARD virtual std::generator<ns3::Ptr<const INode>> nodes() const = 0;
	};

} // namespace vcle::config
