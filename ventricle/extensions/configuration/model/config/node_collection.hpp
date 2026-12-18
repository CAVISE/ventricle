#pragma once

#include <ventricle/core/contracts/node.hpp>
#include <ventricle/core/defs.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>

#include <generator>
#include <map>
#include <string>

#include <ns3/ptr.h>

namespace vcle::config {

	/**
	 * @brief Owns an immutable collection of named runtime nodes produced by @ref NodeListHook.
	 *
	 * Names and nodes remain valid independently of the parser. Traversal follows the lifetime contract of @ref IObservableNodes.
	 */
	class NodeCollection final : public IObservableNodes {
	public:
		/// @pre Names are nonempty and each value retains a distinct, non-null node.
		explicit NodeCollection(std::map<std::string, ns3::Ptr<INode>> nodes);

		/* IObservableNodes implementation*/
		VCLE_NODISCARD ns3::Ptr<const INode> lookupById(const std::string& id) const override;
		VCLE_NODISCARD std::generator<ns3::Ptr<const INode>> nodes() const override;

	private:
		std::map<std::string, ns3::Ptr<INode>> nodes_;
	};

} // namespace vcle::config
