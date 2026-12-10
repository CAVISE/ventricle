#include <ventricle/core/contracts/identities.hpp>
#include <ventricle/core/contracts/node.hpp>

#include <string>
#include <type_traits>
#include <utility>

#include <ns3/constant-position-mobility-model.h>
#include <ns3/mobility-model.h>
#include <ns3/object.h>
#include <ns3/ptr.h>

#include <gtest/gtest.h>

namespace vcle {

	struct TestIdentity {
		using Value = std::string;
	};

	class TestNode final : public INode {
	public:
		explicit TestNode(ns3::Ptr<ns3::MobilityModel> mobility = nullptr)
			: mobility_(std::move(mobility)) {
		}

		IdentityProvider& identities() override {
			return identities_;
		}

		const IdentityProvider& identities() const override {
			return identities_;
		}

		ns3::Ptr<ns3::MobilityModel> mobility() override {
			return mobility_;
		}

		ns3::Ptr<const ns3::MobilityModel> mobility() const override {
			return mobility_;
		}

	private:
		IdentityProvider identities_;
		ns3::Ptr<ns3::MobilityModel> mobility_;
	};

} // namespace vcle

static_assert(std::is_abstract_v<vcle::INode>);

TEST(Node, ProvidesIdentityProvider) {
	vcle::TestNode node;
	vcle::INode& interface = node;

	interface.identities().set<vcle::TestIdentity>("test-node");

	const vcle::INode& constInterface = node;
	const auto* identity = constInterface.identities().find<vcle::TestIdentity>();

	ASSERT_NE(identity, nullptr);
	EXPECT_EQ(*identity, "test-node");
}

TEST(Node, ProvidesMobilityModel) {
	auto mobility = ns3::CreateObject<ns3::ConstantPositionMobilityModel>();
	vcle::TestNode node(mobility);

	vcle::INode& interface = node;
	EXPECT_EQ(interface.mobility(), mobility);

	const vcle::INode& constInterface = node;
	EXPECT_EQ(constInterface.mobility(), mobility);
}
