
gtest_dep = dependency('gtest_main', required: false)
test_src = files(
    'test_buffer.cpp',
    'test_http_header.cpp',
    'test_http_msg.cpp',
    'test_json.cpp',
    'test_mem.cpp',
    'test_runtime.cpp',
    'test_slice.cpp',
)

if gtest_dep.found()
    test_exe = executable('gtests',
        sources: test_src,
        dependencies: [ gtest_dep, dependency('gmock_main'), libcaramba_dep],
        cpp_args : ['-g', '-D_GNU_SOURCE', '-Wno-pedantic'],
    )
    test('All Tests', test_exe, protocol: 'gtest')
endif

