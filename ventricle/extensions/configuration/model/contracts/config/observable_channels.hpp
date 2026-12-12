#pragma once

/**
 * @file
 * @brief Shared read-only ns-3 channel lookup and traversal contract.
 */

#include <ventricle/core/defs.hpp>

#include <generator>
#include <string>

#include <ns3/channel.h>
#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Provides lookup and traversal of runtime ns-3 channels.
	 *
	 * Channels have stable, nonempty string identifiers unique in a namespace separate from node and group identifiers. Use @ref lookupById for
	 * lookup and @ref channels for traversal.
	 *
	 * Access is confined to the simulator thread. Returned @ref ns3::Ptr values retain channels independently of the collection's lifetime. The
	 * collection must outlive its generators and must not change structurally during traversal.
	 */
	class IObservableChannels {
	public:
		virtual ~IObservableChannels() = default;

		/// Retain the matching channel, or return nullptr for an absent or empty identifier.
		VCLE_NODISCARD virtual ns3::Ptr<const ns3::Channel> lookupById(const std::string& id) const = 0;

		/// Yield each channel exactly once in unspecified order; call again for a new single-pass traversal.
		VCLE_NODISCARD virtual std::generator<ns3::Ptr<const ns3::Channel>> channels() const = 0;
	};

} // namespace vcle::config
