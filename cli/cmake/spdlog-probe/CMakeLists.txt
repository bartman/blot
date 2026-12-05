# Probe for cli/CMakeLists.txt: does the system spdlog (and the fmt it was
# built against) compile with this compiler?  A project of its own, built
# by try_compile, so its find_package targets don't leak into the real
# build when the answer is no and the cli falls back to FetchContent.
CMAKE_MINIMUM_REQUIRED(VERSION 3.10)
PROJECT(blot_spdlog_probe LANGUAGES CXX)

# not REQUIRED: a configure error here is fatal to the parent build, a
# compile error is just "no"
find_package(spdlog QUIET)

IF (spdlog_FOUND)
    # compile only: the failure being probed is in the headers
    ADD_LIBRARY(probe STATIC probe.cpp)
    TARGET_LINK_LIBRARIES(probe PRIVATE spdlog::spdlog)
ELSE()
    FILE(WRITE ${CMAKE_CURRENT_BINARY_DIR}/no-spdlog.cpp "#error spdlog not found\n")
    ADD_LIBRARY(probe STATIC ${CMAKE_CURRENT_BINARY_DIR}/no-spdlog.cpp)
ENDIF()
