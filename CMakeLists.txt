cmake_minimum_required(VERSION 3.20)
project(NFSMWChallengeCarSelect CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

# Win32 only (speed.exe is 32-bit). Build: cmake -A Win32

add_subdirectory(vendor/minhook EXCLUDE_FROM_ALL)
# The default INI written on first start is NFSMWChallengeCarSelect.ini of this tree, embedded as a raw string.
set(CCS_INI "${CMAKE_CURRENT_SOURCE_DIR}/NFSMWChallengeCarSelect.ini")
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${CCS_INI}")
file(READ "${CCS_INI}" CCS_INI_TEXT)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/gen/default_ini.inc" "R\"CCSINI(${CCS_INI_TEXT})CCSINI\"
")

add_library(NFSMWChallengeCarSelect SHARED src/challengecarselect.cpp)
target_include_directories(NFSMWChallengeCarSelect PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/gen")
set_target_properties(NFSMWChallengeCarSelect PROPERTIES SUFFIX ".asi")
target_link_libraries(NFSMWChallengeCarSelect minhook)
target_compile_definitions(NFSMWChallengeCarSelect PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
if(MSVC)
  target_compile_options(NFSMWChallengeCarSelect PRIVATE /W4 /utf-8)
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(challenge_selection_memory_tests tests/challenge_selection_memory_tests.cpp)
  target_include_directories(challenge_selection_memory_tests PRIVATE src)
  add_test(NAME challenge_selection_memory COMMAND challenge_selection_memory_tests)
endif()
