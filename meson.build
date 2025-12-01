project('libcaramba',
  'c', 'cpp',
  version : '1.0',
  license: 'GPL-2.0-or-later',
  default_options : ['warning_level=3', 'b_ndebug=if-release', 'b_lto=true']
)

libunwind_dep = dependency('libunwind-generic', required : get_option('sigcatch'))
if libunwind_dep.found()
    add_project_dependencies(libunwind_dep, language: ['c', 'cpp'])
    add_project_arguments('-DSIGCATCH_ENABLED', language: ['c', 'cpp'])
endif

if not get_option('buildtype').startswith('debug')
    add_project_arguments('-DNDEBUG', language: ['c', 'cpp'])
endif

if get_option('b_coverage')
    add_project_arguments('-DCOVERAGE_ENABLED', language: ['c', 'cpp'])
endif

package_lambda = files('scripts/package-lambda')

subdir('src')
subdir('test')
subdir('examples')
#subdir('doc')

# Code formatting targets using clang-format
clang_format = find_program('clang-format', required: false)
if clang_format.found()
    all_source_files = files(
        'src/buffer.c',
        'src/http.c',
        'src/http_header.c',
        'src/http_header.h',
        'src/http_msg.c',
        'src/http_msg.h',
        'src/iovecs.c',
        'src/json.c',
        'src/log.c',
        'src/mem.c',
        'src/runtime.c',
        'src/sigsegv.c',
        'src/slice.c',
        'include/caramba/buffer.h',
        'include/caramba/http.h',
        'include/caramba/iovecs.h',
        'include/caramba/json.h',
        'include/caramba/log.h',
        'include/caramba/macros.h',
        'include/caramba/mem.h',
        'include/caramba/runtime.h',
        'include/caramba/slice.h',
        'test/test_buffer.cpp',
        'test/test_http_header.cpp',
        'test/test_http_msg.cpp',
        'test/test_json.cpp',
        'test/test_mem.cpp',
        'test/test_runtime.cpp',
        'test/test_slice.cpp',
        'test/slice_matchers.h',
    )

    run_target('format',
        command: [clang_format, '-i', all_source_files]
    )

    run_target('format-check',
        command: [clang_format, '--dry-run', '--Werror', all_source_files]
    )
endif
