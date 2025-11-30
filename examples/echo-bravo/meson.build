echo_bravo = executable('lambda-echo-bravo',
    sources : ['main.c'],
    dependencies : [ libcaramba_dep ],
    c_args: '-static'
)

echo_bravo_zip = custom_target('lambda-echo-bravo-zip',
    output :  ['lambda-echo-bravo.zip'],
    input :   [echo_bravo],
    command : [package_lambda, '@INPUT@'],
    install : not meson.is_subproject(),
    install_dir : 'examples'
)
