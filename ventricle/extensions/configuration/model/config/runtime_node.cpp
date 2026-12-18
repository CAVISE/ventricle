#include <ventricle/core/contracts/identities.hpp>
#include <ventricle/extensions/configuration/model/config/runtime_node.hpp>

#include <ns3/mobility-model.h>
#include <ns3/node.h>
#include <ns3/object.h>
#include <ns3/ptr.h>

using namespace vcle;
using namespace vcle::config;

RuntimeNode::RuntimeNode()
	: node_(ns3::CreateObject<ns3::Node>()) {
}

IdentityProvider* RuntimeNode::identities() {
	return &identities_;
}

const IdentityProvider* RuntimeNode::identities() const {
	return &identities_;
}

ns3::Ptr<ns3::MobilityModel> RuntimeNode::mobility() {
	return node_->GetObject<ns3::MobilityModel>();
}

ns3::Ptr<const ns3::MobilityModel> RuntimeNode::mobility() const {
	return node_->GetObject<ns3::MobilityModel>();
}
