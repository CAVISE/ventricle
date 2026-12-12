#pragma once

/**
 * @file
 * @brief Common node group interface shared by simulator components and extensions.
 */

#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/defs.hpp>

#include <generator>
#include <string>

#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

namespace vcle {

	/**
	 * @brief Represents a reference-counted, named group of runtime nodes.
	 *
	 * Use @ref lookupById and @ref nodes to access only this group's members, using the same identifiers and objects as the runtime collection.
	 * Groups may be empty or overlap; returned @ref ns3::Ptr values retain nodes independently of group membership and lifetime.
	 *
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 * Access is confined to the simulator thread; the group must outlive its generators and must not change membership during traversal.
	 */
	class INodeGroup : public ns3::SimpleRefCount<INodeGroup> {
	public:
		virtual ~INodeGroup() = default;

		/// Borrow the stable, nonempty identifier, unique in the runtime's group namespace, for this group's lifetime.
		VCLE_NODISCARD virtual const std::string& id() const = 0;

		/// Retain the matching member, or return nullptr for an absent or empty identifier.
		VCLE_NODISCARD virtual ns3::Ptr<const INode> lookupById(const std::string& id) const = 0;

		/// Yield each member exactly once in unspecified order; call again for a new single-pass traversal.
		VCLE_NODISCARD virtual std::generator<ns3::Ptr<const INode>> nodes() const = 0;
	};

} // namespace vcle
