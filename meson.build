project(
  'niriqs',
  'cpp',
  version: '0.1',
  meson_version: '>= 1.7.0',
  default_options: ['warning_level=3', 'cpp_std=c++23'],
)

qtdep = dependency('qt6', modules: ['Core', 'Qml'])
deps = [dependency('nlohmann_json'), dependency('asio')]

qt = import('qt6')

metadata = configure_file(
  output: 'metadata.json',
  input: 'metadata.json.in',
  configuration: {'version': meson.project_version()},
)

sources = [
  'niriqs.cpp',
]

header = configure_file(
  output: 'niriqs.hpp',
  input: 'niriqs.hpp',
  configuration: {'metadata_file': metadata.full_path()},
)

headers = qt.compile_moc(headers: header, dependencies: qtdep, output_json: true)

shared_library(
  'niriqs',
  sources + headers,
  install: true,
  dependencies: deps + qtdep,
)

test_exe = executable(
  'niriqs_test',
  'niriqs_test.cpp',
  dependencies: deps,
)

test('niriqs', test_exe)