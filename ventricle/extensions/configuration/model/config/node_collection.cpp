#include <ventricle/core/contracts/node.hpp>
#include <ventricle/extensions/configuration/model/config/node_collection.hpp>

#include <generator>
#include <map>
#include <string>
#include <utility>

#include <ns3/ptr.h>

using namespace vcle;
using namespace vcle::config;

NodeCollection::NodeCollection(std::map<std::string, ns3::Ptr<INode>> nodes)
	: nodes_(std::move(nodes)) {
}

ns3::Ptr<const INode> NodeCollection::lookupById(const std::string& id) const {
	// NOLINTNEXTLINE(modernize-use-auto) Explicit iterator types follow project style.
	const std::map<std::string, ns3::Ptr<INode>>::const_iterator found = nodes_.find(id);
	return found == nodes_.end() ? nullptr : ns3::Ptr<const INode>(found->second);
}

std::generator<ns3::Ptr<const INode>> NodeCollection::nodes() const {
	for (const auto& [id, node] : nodes_) {
		co_yield node;
	}
}
