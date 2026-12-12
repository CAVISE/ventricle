#pragma once

/**
 * @file
 * @brief Common network node interface shared by simulator components and extensions.
 *
 * Allows components to interact with network nodes without depending on a specific
 * implementation. The interface provides access to node identities through
 * @ref vcle::IdentityProvider and the associated mobility model through
 * @ref ns3::MobilityModel.
 */

#include <ventricle/core/contracts/identities.hpp>
#include <ventricle/core/defs.hpp>

#include <ns3/mobility-model.h>
#include <ns3/ptr.h>
#include <ns3/simple-ref-count.h>

namespace vcle {

	/**
	 * @brief Provides a reference-counted interface for network nodes.
	 *
	 * Construct derived instances with @ref ns3::Create and retain them with @ref ns3::Ptr. Derived implementations share this reference count.
	 */
	class INode : public ns3::SimpleRefCount<INode> {
	public:
		virtual ~INode() = default;

		virtual IdentityProvider* identities() = 0;
		VCLE_NODISCARD virtual const IdentityProvider* identities() const = 0;

		virtual ns3::Ptr<ns3::MobilityModel> mobility() = 0;
		VCLE_NODISCARD virtual ns3::Ptr<const ns3::MobilityModel> mobility() const = 0;
	};

} // namespace vcle
