ventricle_core_dep = declare_dependency(
	compile_args: ['-DVENTRICLE_VERSION="' + meson.project_version() + '"'],
	dependencies: ns3_dep,
	include_directories: ventricle_include,
	sources: files(
		'contracts/identities.hpp',
		'contracts/node.hpp',
		'contracts/node_group.hpp',
		'defs.hpp',
		'error.hpp',
		'type_glue.hpp',
		'version.hpp',
	),
)

executable(
	'ventricle',
	'cmd/ventricle/main.cpp',
	dependencies: ventricle_core_dep,
)

subdir('tests')
