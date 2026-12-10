#pragma once

/**
 * @file
 * @brief Common interface for network nodes in Ventricle.
 */

#include <ventricle/core/contracts/identities.hpp>

#include <ns3/mobility-model.h>

namespace vcle {

	/**
	 * @brief Provides an abstract interface for network nodes.
	 *
	 * Exposes node identities and the associated mobility model.
	 */
	class INode {
	public:
		virtual ~INode() = default;

		virtual IdentityProvider& identities() = 0;
		virtual const IdentityProvider& identities() const = 0;

		virtual ns3::Ptr<ns3::MobilityModel> mobility() = 0;
		virtual ns3::Ptr<const ns3::MobilityModel> mobility() const = 0;
	};

} // namespace vcle
