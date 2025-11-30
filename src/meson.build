libcaramba_src = files(
        'buffer.c',
        'http.c',
        'http_header.c',
        'http_msg.c',
        'iovecs.c',
        'json.c',
        'log.c',
        'mem.c',
        'runtime.c',
        'sigsegv.c',
        'slice.c'
)
libcaramba_incs = include_directories('../include')

libcaramba = static_library('caramba',
    sources : libcaramba_src,
    c_args : ['-D_GNU_SOURCE', '-std=gnu17', '-Wno-pedantic'],
    include_directories : libcaramba_incs)

libcaramba_dep = declare_dependency(include_directories : libcaramba_incs, link_with : libcaramba)
