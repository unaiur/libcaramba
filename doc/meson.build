doxygen = find_program('doxygen', required : false)
if doxygen.found()

  cdata = configuration_data({
    'VERSION':             meson.project_version(),
    'HAVE_DOT':            find_program('dot', required : false).found() ? 'YES' : 'NO',
    'PROJECT_NAME':        meson.project_name(),
    'PROJECT_SRCDIR':      meson.project_source_root() / 'src',
    'PROJECT_INCDIR':      meson.project_source_root() / 'include',
    'PROJECT_EXAMPLESDIR': meson.project_source_root() / 'examples',
    'PROJECT_DOCDIR':      meson.project_source_root() / 'doc',
    'PROJECT_TESTDIR':     meson.project_source_root() / 'test',
    'PROJECT_README':      meson.project_source_root() / 'README.md',
    'PROJECT_BUILDDIR':    meson.build_root(),
  })

  doxyfile = configure_file(input: 'Doxyfile.in',
                            output: 'Doxyfile',
                            configuration: cdata,
                            install: false)

  html_target = custom_target('doc',
	                          build_always_stale : not meson.is_subproject(),
                              input: doxyfile,
                              output: 'html',
                              command: [doxygen, doxyfile],
                              install: not meson.is_subproject(),
                              install_dir: get_option('datadir') / 'doc' / meson.project_name())
endif
