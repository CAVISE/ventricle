#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>

#include <memory>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <glaze/json/generic_fwd.hpp>

using namespace vcle;
using namespace vcle::config;

Error ParserContext::initialize(std::vector<std::unique_ptr<IParserDirective>> directives) {
	std::unordered_set<std::string> keys;
	for (const auto& directive : directives) {
		if (!directive) {
			return StringErrorInfo::create("parser directive must be non-null");
		}

		if (auto [_, wasInserted] = keys.insert(directive->key()); !wasInserted) {
			return StringErrorInfo::create("parser directive keys must be unique");
		}
	}

	for (const auto& directive : directives) {
		if (auto error = directive->initialize(); error) {
			return error;
		}
	}

	directives_ = std::move(directives);
	return Error::success();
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

Error ParserContext::entry(const glz::generic& definition) {
	if (auto members = definition.get_if<glz::generic::object_t>(); !members) {
		return StringErrorInfo::create("parser block must be a JSON object");
	} else {
		// Allocate the frame before changing directives so allocation failure cannot leave an untracked scope.
		frames_.push_back(0);
		for (const auto& directive : directives_) {
			const auto found = members->find(directive->key());
			if (auto error = directive->updateOnEntry(found == members->end() ? nullptr : &found->second); error) {
				return Error::join(std::move(error), exit());
			}

			++frames_.back();
		}
	}

	return Error::success();
}

Error ParserContext::exit() {
	for (auto& remaining = frames_.back(); remaining != 0; --remaining) {
		if (auto error = directives_[remaining - 1]->updateOnExit(); error) {
			return error;
		}
	}

	frames_.pop_back();
	return Error::success();
}
