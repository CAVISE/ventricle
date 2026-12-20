#pragma once

#include <ventricle/core/contracts/identities.hpp>
#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/defs.hpp>

#include <ns3/mobility-model.h>
#include <ns3/node.h>
#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Retains a simulator node and its protocol identities for a parsed node definition.
	 *
	 * Construction creates an empty @ref ns3::Node. @ref mobility returns its aggregated mobility model, or nullptr when none is installed.
	 * Simulator state follows the ns-3 lifecycle and must be cleaned up with @ref ns3::Simulator::Destroy.
	 */
	class RuntimeNode final : public INode {
	public:
		RuntimeNode();

		/* INode implementation*/
		IdentityProvider* identities() override;
		VCLE_NODISCARD const IdentityProvider* identities() const override;
		ns3::Ptr<ns3::MobilityModel> mobility() override;
		VCLE_NODISCARD ns3::Ptr<const ns3::MobilityModel> mobility() const override;

	private:
		ns3::Ptr<ns3::Node> node_;
		IdentityProvider identities_;
	};

} // namespace vcle::config
