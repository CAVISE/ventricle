configuration_identifier_values = {
    'REFERENCE': 'x-ventricle-reference',
    'TYPE_ID': 'x-ventricle-type',
    'OVERRIDES': 'overrides',
    'DEVICES': 'devices',
    'NET_DEVICES': 'net-devices',
    'CHANNELS': 'channels',
    'OBJECTS': 'objects',
    'MOBILITY_MODELS': 'mobilityModels',
    'NETWORK_STACKS': 'networkStacks',
    'APPLICATIONS': 'applications',
    'NODE_POLICIES': 'nodePolicies',
    'NODES': 'nodes',
    'DEFAULTS': 'defaults',
}
configuration_identifier_data = configuration_data()
foreach name, value : configuration_identifier_values
    configuration_identifier_data.set_quoted(name, value)
endforeach
configuration_identifiers = configure_file(
    input: 'identifiers.hpp.in',
    output: 'identifiers.hpp',
    configuration: configuration_identifier_data,
)

glaze_dep = dependency(
    'glaze',
    version: '=9.0.0',
    method: 'cmake',
    required: false,
)
if not glaze_dep.found()
    glaze_options = cmake.subproject_options()
    glaze_options.add_cmake_defines({'glaze_DEVELOPER_MODE': false})
    glaze_project = cmake.subproject('glaze', options: glaze_options)
    glaze_dep = glaze_project.dependency('glaze_glaze', include_type: 'system')
endif

configuration_schema = static_library(
    'ventricle-configuration-schema',
    [
        configuration_identifiers,
        'model/schema.cpp',
        'model/schema_context.cpp',
        'model/schema_values.cpp',
    ],
    install: true,
    override_options: ['cpp_std=c++23'],
    dependencies: [ventricle_core_dep, glaze_dep],
)
configuration_schema_dep = declare_dependency(
    link_with: configuration_schema,
    dependencies: ventricle_core_dep,
)

configuration = static_library(
    'ventricle-configuration',
    [
        configuration_identifiers,
        'helpers/glaze_error.hpp',
        'helpers/hook_result.hpp',
        'model/config/node_collection.cpp',
        'model/config/runtime_configuration.cpp',
        'model/config/runtime_node.cpp',
        'model/contracts/config/observable_channels.hpp',
        'model/contracts/config/observable_groups.hpp',
        'model/contracts/config/observable_nodes.hpp',
        'model/contracts/config/runtime_configuration.hpp',
        'model/contracts/parser/hook.hpp',
        'model/contracts/parser/hooks_repository.hpp',
        'model/contracts/parser/identifiers_repository.hpp',
        'model/contracts/parser/parser.hpp',
        'model/contracts/parser/parser_directive.hpp',
        'model/contracts/parser/parser_proxy.hpp',
        'model/parser/context/parser_context.cpp',
        'model/parser/hooks/base/root.cpp',
        'model/parser/hooks/nodes/node.cpp',
        'model/parser/hooks/nodes/node_list.cpp',
        'model/parser/memory_identifiers_repository.cpp',
        'model/parser/nearest_scope_selection_policy.cpp',
        'model/parser/object_factory.cpp',
        'model/parser/parser.cpp',
    ],
    install: true,
    dependencies: [ventricle_core_dep, glaze_dep],
)
configuration_dep = declare_dependency(
    link_with: configuration,
    dependencies: [ventricle_core_dep, glaze_dep],
)

subdir('tests')
