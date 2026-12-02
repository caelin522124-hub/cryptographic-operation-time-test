cmake_minimum_required(VERSION 3.20)

project("Cryptographic Operation Time Test" LANGUAGES C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(MIRACL_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/external/MIRACL")
set(MIRACL_SOURCE "${MIRACL_ROOT}/source")
set(MIRACL_PAIRING "${MIRACL_SOURCE}/curve/pairing")

file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/generated")
configure_file(
    "${MIRACL_SOURCE}/mrmuldv.w64"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/mrmuldv.c"
    COPYONLY
)

set(MIRACL_C_SOURCES
    ${MIRACL_SOURCE}/mrcore.c
    ${MIRACL_SOURCE}/mrarth0.c
    ${MIRACL_SOURCE}/mrarth1.c
    ${MIRACL_SOURCE}/mrarth2.c
    ${MIRACL_SOURCE}/mralloc.c
    ${MIRACL_SOURCE}/mrsmall.c
    ${MIRACL_SOURCE}/mrio1.c
    ${MIRACL_SOURCE}/mrio2.c
    ${MIRACL_SOURCE}/mrgcd.c
    ${MIRACL_SOURCE}/mrjack.c
    ${MIRACL_SOURCE}/mrxgcd.c
    ${MIRACL_SOURCE}/mrarth3.c
    ${MIRACL_SOURCE}/mrbits.c
    ${MIRACL_SOURCE}/mrrand.c
    ${MIRACL_SOURCE}/mrprime.c
    ${MIRACL_SOURCE}/mrcrt.c
    ${MIRACL_SOURCE}/mrscrt.c
    ${MIRACL_SOURCE}/mrmonty.c
    ${MIRACL_SOURCE}/mrpower.c
    ${MIRACL_SOURCE}/mrsroot.c
    ${MIRACL_SOURCE}/mrcurve.c
    ${MIRACL_SOURCE}/mrfast.c
    ${MIRACL_SOURCE}/mrlucas.c
    ${MIRACL_SOURCE}/mrzzn2.c
    ${MIRACL_SOURCE}/mrzzn2b.c
    ${MIRACL_SOURCE}/mrzzn3.c
    ${MIRACL_SOURCE}/mrzzn4.c
    ${MIRACL_SOURCE}/mrshs.c
    ${MIRACL_SOURCE}/mrshs256.c
    ${MIRACL_SOURCE}/mrshs512.c
    ${MIRACL_SOURCE}/mrsha3.c
    ${MIRACL_SOURCE}/mrfpe.c
    ${MIRACL_SOURCE}/mraes.c
    ${MIRACL_SOURCE}/mrgcm.c
    ${MIRACL_SOURCE}/mrstrong.c
    ${MIRACL_SOURCE}/mrbrick.c
    ${MIRACL_SOURCE}/mrebrick.c
    ${MIRACL_SOURCE}/mrgf2m.c
    ${MIRACL_SOURCE}/mrec2m.c
    ${MIRACL_SOURCE}/mrecn2.c
    ${MIRACL_SOURCE}/mrflash.c
    ${MIRACL_SOURCE}/mrfrnd.c
    ${MIRACL_SOURCE}/mrdouble.c
    ${MIRACL_SOURCE}/mrround.c
    ${MIRACL_SOURCE}/mrbuild.c
    ${MIRACL_SOURCE}/mrflsh1.c
    ${MIRACL_SOURCE}/mrpi.c
    ${MIRACL_SOURCE}/mrflsh2.c
    ${MIRACL_SOURCE}/mrflsh3.c
    ${MIRACL_SOURCE}/mrflsh4.c
    ${CMAKE_CURRENT_BINARY_DIR}/generated/mrmuldv.c
)

add_library(miracl_classic STATIC
    ${MIRACL_C_SOURCES}
    ${MIRACL_SOURCE}/big.cpp
    ${MIRACL_SOURCE}/zzn.cpp
    ${MIRACL_SOURCE}/ecn.cpp
    ${MIRACL_PAIRING}/zzn2.cpp
    ${MIRACL_PAIRING}/ssp_pair.cpp
)

target_include_directories(miracl_classic PUBLIC
    "${MIRACL_ROOT}/include"
    "${MIRACL_PAIRING}"
)
target_compile_definitions(miracl_classic PUBLIC MR_PAIRING_SSP)

if(MSVC)
    target_compile_options(miracl_classic PRIVATE
        /O2 /W3 /utf-8
        /wd4018 /wd4244 /wd4267 /wd4996
    )
    target_compile_definitions(miracl_classic PRIVATE
        _CRT_SECURE_NO_WARNINGS
    )
endif()

add_executable(Cryptographic_Operation_Time_Test
    main.cpp
    benchmark.cpp
    benchmark.h
    operations.cpp
    operations.h
)

target_link_libraries(Cryptographic_Operation_Time_Test PRIVATE
    miracl_classic
    Advapi32
)
target_compile_definitions(Cryptographic_Operation_Time_Test PRIVATE
    BENCHMARK_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    _CRT_SECURE_NO_WARNINGS
    NOMINMAX
    WIN32_LEAN_AND_MEAN
)
if(MSVC)
    target_compile_options(Cryptographic_Operation_Time_Test PRIVATE
        /O2 /W4 /permissive- /utf-8
    )
endif()

set_property(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" PROPERTY
    VS_STARTUP_PROJECT Cryptographic_Operation_Time_Test
)
set_target_properties(Cryptographic_Operation_Time_Test PROPERTIES
    OUTPUT_NAME "${PROJECT_NAME}"
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)

