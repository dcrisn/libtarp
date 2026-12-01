SET(TEST_DIR "${TEST_ROOT_DIR}/cxx")

# collect all subdirectories in a list and assign it TEST_TARGET_DIRS
SUBDIRLIST(TEST_TARGET_DIRS ${CMAKE_CURRENT_SOURCE_DIR})

# inside the test output directory.
SET(test_scripts_dir "${CMAKE_SOURCE_DIR}/tests/cxx/scripts/")

# create a symbolic link to the test scripts
file(CREATE_LINK "${test_scripts_dir}" "${TEST_DIR}/scripts" SYMBOLIC)

add_executable(evchan
    evchan/evchan_test.cxx
    evchan/event_aggregator_test.cxx
    evchan/event_broadcaster_test.cxx
    evchan/event_rstream.cxx
    evchan/event_wstream.cxx
    evchan/trunk_test.cxx
    evchan/main.cxx
)
CONFIGURE_TARGET(evchan)

add_executable(bits
    bits/bits.cxx
)
CONFIGURE_TARGET(bits)

add_executable(hash.fletcher
    hash/fletcher.cxx
)
CONFIGURE_TARGET(hash.fletcher)

add_executable(hash.adler32
    hash/adler32.cxx
)
CONFIGURE_TARGET(hash.adler32)

add_executable(hash.crc
    hash/crc.cxx
)
CONFIGURE_TARGET(hash.crc)

add_executable(hash.inet
    hash/inet_checksum.cxx
)
CONFIGURE_TARGET(hash.inet)

add_executable(hash.sha256
    hash/sha256.cxx
)
CONFIGURE_TARGET(hash.sha256)

add_executable(hash.sha256_hmac
    hash/sha256_hmac.cxx
)
CONFIGURE_TARGET(hash.sha256_hmac)

add_executable(math
    math/tests.cxx
)
CONFIGURE_TARGET(math)

add_executable(random
    random/tests.cxx
)
CONFIGURE_TARGET(random)

add_executable(range
    range/tests.cxx
)
CONFIGURE_TARGET(range)

add_executable(callback
    callback/main.cxx
)
CONFIGURE_TARGET(callback)

add_executable(pipeline
    pipeline/pipeline.cxx
)
CONFIGURE_TARGET(pipeline)

add_executable(signals
    signals/tests.cxx
)
CONFIGURE_TARGET(signals)

add_executable(word_iterator
    word_iterator/main.cxx
)
CONFIGURE_TARGET(word_iterator)

