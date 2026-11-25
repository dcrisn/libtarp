SET(TEST_DIR "${TEST_ROOT_DIR}/c")

# collect all subdirectories in a list and assign it TEST_TARGET_DIRS
SUBDIRLIST(TEST_TARGET_DIRS ${CMAKE_CURRENT_SOURCE_DIR})

add_executable(avl
    avl/avl_tests.c
    avl/tests.c
)
CONFIGURE_TARGET(avl)

add_executable(bitarray
    bitarray/tests.c
)
CONFIGURE_TARGET(bitarray)

add_executable(dllist
    dllist/dllist_tests.c
    dllist/tests.c
)
CONFIGURE_TARGET(dllist)

add_executable(hasht
    hasht/hasht_tests.c
    hasht/tests.c
)
CONFIGURE_TARGET(hasht)

add_executable(heap
    heap/heap_tests.c
    heap/tests.c
)
CONFIGURE_TARGET(heap)

add_executable(misc
    misc/tarputils_tests.c
    misc/tests.c
)
CONFIGURE_TARGET(misc)

add_executable(staq
    staq/staq_tests.c
    staq/tests.c
)
CONFIGURE_TARGET(staq)

add_executable(vector
    vector/tests.c
)
CONFIGURE_TARGET(vector)

