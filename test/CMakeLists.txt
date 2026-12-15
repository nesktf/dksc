include(FetchContent)

find_package(Catch2 3 QUIET)
if(NOT Catch2_FOUND)
  set(CATCH_BUILD_TESTING OFF CACHE BOOL "" FORCE)
  set(CATCH_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(CATCH_INSTALL_DOCS OFF CACHE BOOL "" FORCE)
  set(CATCH_INSTALL_EXTRAS OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG v3.8.1
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(Catch2)
endif()

add_executable(dksc_tests
  api_tests.cpp
  cpp_wrapper_tests.cpp
  fixture_tests.cpp
  parallel_tests.cpp
  reflection_tests.cpp
  test_helpers.cpp
)
target_compile_features(dksc_tests PRIVATE cxx_std_20)
target_compile_definitions(dksc_tests PRIVATE
  "DKSC_FIXTURE_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/fixtures\""
)
target_link_libraries(dksc_tests PRIVATE dksc Catch2::Catch2WithMain)

add_executable(dksc_c_api_test c_api_test.c)
set_target_properties(dksc_c_api_test PROPERTIES
  C_STANDARD 11
  C_STANDARD_REQUIRED YES
  LINKER_LANGUAGE CXX
)
target_link_libraries(dksc_c_api_test PRIVATE dksc)

include(CTest)
include(Catch)
catch_discover_tests(dksc_tests)
add_test(NAME dksc_c_api_test COMMAND dksc_c_api_test)
