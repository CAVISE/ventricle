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

#include <ns3/mobility-model.h>

namespace vcle {

	/// @brief Provides a common interface for network nodes.
	class INode {
	public:
		virtual ~INode() = default;

		virtual IdentityProvider* identities() = 0;
		virtual const IdentityProvider* identities() const = 0;

		virtual ns3::Ptr<ns3::MobilityModel> mobility() = 0;
		virtual ns3::Ptr<const ns3::MobilityModel> mobility() const = 0;
	};

} // namespace vcle
