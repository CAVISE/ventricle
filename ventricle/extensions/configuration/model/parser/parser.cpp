#include <ventricle/core/error.hpp>
#include <ventricle/extensions/configuration/helpers/glaze_error.hpp>
#include <ventricle/extensions/configuration/helpers/hook_result.hpp>
#include <ventricle/extensions/configuration/model/contracts/config/runtime_configuration.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hook.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/hooks_repository.hpp>
#include <ventricle/extensions/configuration/model/contracts/parser/parser_directive.hpp>
#include <ventricle/extensions/configuration/model/parser/context/parser_context.hpp>
#include <ventricle/extensions/configuration/model/parser/parser.hpp>

#include <any>
#include <cstddef>
#include <expected>
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include <ns3/abort.h>
#include <ns3/ptr.h>

#include <glaze/json/generic_fwd.hpp>
#include <glaze/yaml/read.hpp>

using namespace vcle;
using namespace vcle::config;

Parser::Parser(ns3::Ptr<IHookRepository> hooks, std::vector<ns3::Ptr<IParserDirective>> directives)
	: hooks_(std::move(hooks))
	, directives_(std::move(directives)) {
	NS_ABORT_MSG_UNLESS(hooks_, "hook repository must be non-null");
}

Expected<ns3::Ptr<IRuntimeConfiguration>> Parser::parse(const std::filesystem::path& path) {
	if (context_.active()) {
		return makeError("parser is already processing a document");
	}

	if (Error error = context_.initialize(directives_); error) {
		context_.deinitialize();
		return forwardError(error);
	}

	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parse(path, context_);
	context_.deinitialize();
	return result;
}

Expected<ns3::Ptr<IRuntimeConfiguration>> Parser::parse(const std::string& definition) {
	if (context_.active()) {
		return makeError("parser is already processing a document");
	}

	if (Error error = context_.initialize(directives_); error) {
		context_.deinitialize();
		return forwardError(error);
	}

	Expected<ns3::Ptr<IRuntimeConfiguration>> result = parse(definition, context_);
	context_.deinitialize();

	return result;
}

Expected<std::any> Parser::process(const std::string& identifier, const glz::generic& definition) {
	if (!context_.active()) {
		return makeError("no document parse is active");
	}

	const std::size_t parentDepth = context_.depth();
	Expected<std::any> result = process(identifier, definition, context_);

	Error exitError = Error::success();
	while (context_.depth() > parentDepth) {
		exitError = context_.exit();
		if (exitError) {
			break;
		}
	}

	if (!result) {
		return std::unexpected(Error::join(std::move(result.error()), std::move(exitError)));
	} else if (exitError) {
		return forwardError(exitError);
	}

	return std::move(*result);
}

Expected<ns3::Ptr<IRuntimeConfiguration>> Parser::parse(const std::filesystem::path& path, ParserContext& context) {
	glz::generic definition;
	if (Error error = fromGlazeError(glz::read_file_yaml(definition, path.string()), "failed to read configuration file"); error) {
		return forwardError(error);
	}

	return root(definition, context);
}

Expected<ns3::Ptr<IRuntimeConfiguration>> Parser::parse(const std::string& definition, ParserContext& context) {
	glz::generic document;
	if (Error error = fromGlazeError(glz::read_yaml(document, definition), "failed to parse configuration"); error) {
		return forwardError(error);
	}

	return root(document, context);
}

Expected<std::any> Parser::process(const std::string& identifier, const glz::generic& definition, ParserContext& context) {
	if (Error error = context.entry(identifier, definition); error) {
		return forwardError(error);
	}

	Expected<ns3::Ptr<IHook>> hook = hooks_->get(context.path());
	if (!hook) {
		return forwardError(hook.error());
	} else if (Error error = (*hook)->validate(definition); error) {
		return forwardError(error);
	}

	return (*hook)->process(definition, context, this);
}

Expected<ns3::Ptr<IRuntimeConfiguration>> Parser::root(const glz::generic& definition, ParserContext& context) {
	if (auto error = context.updateGlobally(definition); error) {
		return forwardError(error);
	}

	if (auto hook = hooks_->get("/"); !hook) {
		return forwardError(hook.error());
	} else {
		if (auto error = (*hook)->validate(definition); error) {
			return forwardError(error);
		}

		Expected<std::any> result = (*hook)->process(definition, context, this);
		if (result && context.depth() != 0) {
			return makeError("parser context requires unwinding");
		}

		return fromHookResultPtr<IRuntimeConfiguration>(std::move(result));
	}
}
