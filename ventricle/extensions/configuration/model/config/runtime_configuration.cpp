#include <ventricle/extensions/configuration/model/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/observable_nodes.hpp>

#include <utility>

#include <ns3/ptr.h>

using namespace vcle::config;

RuntimeConfiguration::RuntimeConfiguration(ns3::Ptr<const IObservableNodes> nodes)
	: nodes_(std::move(nodes)) {
}

ns3::Ptr<const IObservableNodes> RuntimeConfiguration::nodes() const {
	return nodes_;
}
