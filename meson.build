# SPDX-FileCopyrightText: 2026 JCL's Contributors
# SPDX-License-Identifier: GPL-2.0-only WITH Classpath-exception-2.0

project('JCL', 'cpp', version: files('VERSION'), meson_version: '>=1.2.0',
        default_options: ['cpp_std=c++14', 'warning_level=3'])

inc = include_directories('include')
sources = files('src/Boolean.cpp', 'src/Character.cpp', 'src/Numbers.cpp', 'src/Object.cpp')
static_name = 'JCL'
platform_args = []
if host_machine.system() == 'windows'
  static_name = 'staticJCL'
  platform_args = ['-D_WIN32_WINNT=0x0A00']
elif host_machine.system() == 'darwin'
  platform_args = ['-mmacosx-version-min=14.0']
  add_project_link_arguments(platform_args, language: 'cpp')
endif
add_project_arguments(platform_args, language: 'cpp')

jcl_static = static_library(static_name, sources, include_directories: inc,
                            gnu_symbol_visibility: 'hidden', pic: true, install: true)
jcl_shared = shared_library('JCL', sources, include_directories: inc,
                            gnu_symbol_visibility: 'hidden', install: true,
                            cpp_args: ['-DJCL_BUILD_SHARED'])

jcl_static_dep = declare_dependency(link_with: jcl_static, include_directories: inc)
jcl_shared_dep = declare_dependency(link_with: jcl_shared, include_directories: inc,
                                    compile_args: ['-DJCL_USE_SHARED'])
meson.override_dependency('jcl-static', jcl_static_dep)
meson.override_dependency('jcl-shared', jcl_shared_dep)

if get_option('tests')
  catch3_inc = include_directories('third_party/catch3/extras', is_system: true)
  threads = dependency('threads')
  test_options = ['cpp_std=c++17']
  catch3 = static_library('jcl-catch3', 'third_party/catch3/extras/catch_amalgamated.cpp',
                          dependencies: threads, override_options: test_options)
  catch3_dep = declare_dependency(link_with: catch3, include_directories: catch3_inc, dependencies: threads)
  foreach linkage, dep : {'static': jcl_static_dep, 'shared': jcl_shared_dep}
    test('lang-' + linkage, executable('test-' + linkage, 'tests/lang.cpp',
         dependencies: [dep, catch3_dep], override_options: test_options))
  endforeach
endif

if get_option('benchmarks')
  nanobench_inc = include_directories('third_party/nanobench/src/include', is_system: true)
  benchmark_exe = executable('bench-lang', 'benchmarks/lang.cpp',
                             dependencies: jcl_static_dep, include_directories: nanobench_inc)
  benchmark('lang', benchmark_exe)
endif

install_subdir('include/jcl', install_dir: get_option('includedir'))
install_data('README.md', 'VERSION', install_dir: get_option('datadir') / 'JCL')
install_subdir('LICENSES', install_dir: get_option('datadir') / 'JCL')
