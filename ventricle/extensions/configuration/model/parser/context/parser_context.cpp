#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <cstddef>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <ns3/assert.h>
#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>

using namespace vcle;
using namespace vcle::config;

namespace {

	// The root already supplies the separator between path components.
	std::string resolveLocalPath(const std::string& path, const std::string& identifier) {
		return path == "/" ? "/" + identifier : path + "/" + identifier;
	}

} // namespace

bool ParserContext::active() const noexcept {
	return active_;
}

const std::string& ParserContext::path() const noexcept {
	return paths_.back();
}

std::size_t ParserContext::depth() const noexcept {
	return paths_.size() - 1;
}

Error ParserContext::initialize(std::vector<ns3::Ptr<IParserDirective>> directives) {
	std::unordered_set<std::string> keys;
	for (const auto& directive : directives) {
		if (!directive) {
			return StringErrorInfo::create("parser directive must be non-null");
		}

		if (auto [_, wasInserted] = keys.insert(directive->key()); !wasInserted) {
			return StringErrorInfo::create("parser directive keys must be unique");
		}
	}

	const bool wasActive = active_;
	active_ = true;

	for (const auto& directive : directives) {
		if (auto error = directive->initialize(); error) {
			active_ = wasActive;
			return error;
		}
	}

	directives_ = std::move(directives);
	return Error::success();
}

void ParserContext::deinitialize() noexcept {
	directives_.clear();
	frames_.clear();
	paths_.resize(1);

	active_ = unwinding_ = false;
}

Error ParserContext::updateGlobally(const glz::generic& definition) {
	if (auto members = definition.get_if<glz::generic::object_t>(); !members) {
		return StringErrorInfo::create("global parser configuration must be a JSON object");
	} else {
		for (const auto& directive : directives_) {
			const auto found = members->find(directive->key());
			if (auto error = directive->updateGlobally(found == members->end() ? nullptr : &found->second); error) {
				return error;
			}
		}
	}

	return Error::success();
}

Error ParserContext::entry(const std::string& identifier, const glz::generic& definition) {
	if (identifier.find_first_of("/*") != std::string::npos) {
		return StringErrorInfo::create("invalid parser identifier");
	}

	if (unwinding_) {
		return StringErrorInfo::create("parser context requires unwinding");
	}

	paths_.push_back(resolveLocalPath(path(), identifier));
	frames_.push_back(0);

	const auto* members = definition.get_if<glz::generic::object_t>();
	for (const ns3::Ptr<IParserDirective>& directive : directives_) {
		const glz::generic* value = nullptr;
		if (members) {
			const glz::generic::object_t::const_iterator found = members->find(directive->key());
			value = found == members->end() ? nullptr : &found->second;
		}

		if (Error error = directive->updateOnEntry(value); error) {
			return Error::join(std::move(error), exit());
		}

		++frames_.back();
	}

	return Error::success();
}

Error ParserContext::exit() {
	NS_ASSERT_MSG(depth() > 0, "cannot exit the root parser scope");
	unwinding_ = true;

	for (auto& remaining = frames_.back(); remaining != 0; --remaining) {
		if (auto error = directives_[remaining - 1]->updateOnExit(); error) {
			return error;
		}
	}

	frames_.pop_back();
	paths_.pop_back();
	unwinding_ = false;

	return Error::success();
}
