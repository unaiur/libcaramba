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
