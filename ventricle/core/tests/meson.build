identity_provider_test = executable(
  'identity-provider-test',
  'identity_provider_test.cpp',
  dependencies: gtest_main_dep,
  include_directories: ventricle_include,
)

test('core-identity-provider', identity_provider_test,
  suite: light,
  priority: normal)

error_test = executable(
  'error-test',
  'error_test.cpp',
  dependencies: gtest_main_dep,
  include_directories: ventricle_include,
)

test('core-error', error_test,
  suite: light,
  priority: normal)
