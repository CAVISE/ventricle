root_hook_test = executable(
    'root-hook-test',
    'root_hook_test.cpp',
    dependencies: [configuration_dep, gtest_main_dep],
)

test('configuration-root-hook', root_hook_test,
    suite: medium,
    priority: critical)

node_hooks_test = executable(
    'node-hooks-test',
    'node_hooks_test.cpp',
    dependencies: [configuration_dep, configuration_schema_dep, gtest_main_dep],
)

test('configuration-node-hooks', node_hooks_test,
    suite: medium,
    priority: critical)
