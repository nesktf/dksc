cmake_minimum_required(VERSION 3.20)

project(dksc VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(DKSC_BUILD_SHARED "Build dksc as a shared library" OFF)
option(DKSC_BUILD_TESTS "Build dksc tests" OFF)
option(DKSC_INSTALL "Generate install rules" OFF)

set(DKSC_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/src")
set(DKSC_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include")

find_package(Threads REQUIRED)
add_subdirectory(src EXCLUDE_FROM_ALL)

if(DKSC_BUILD_SHARED)
  set(DKSC_LIBRARY_TYPE SHARED)
else()
  set(DKSC_LIBRARY_TYPE STATIC)
endif()

add_library(${PROJECT_NAME} ${DKSC_LIBRARY_TYPE}
  "${DKSC_SOURCE_DIR}/allocator.cpp"
  "${DKSC_SOURCE_DIR}/compiler.cpp"
  "${DKSC_SOURCE_DIR}/diagnostics.cpp"
  "${DKSC_SOURCE_DIR}/reflection.cpp"
)

target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_20)
set_target_properties(${PROJECT_NAME} PROPERTIES
  LINKER_LANGUAGE CXX
  CXX_STANDARD 20
  CXX_EXTENSIONS OFF
)
target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
set_source_files_properties("${DKSC_SOURCE_DIR}/reflection.cpp"
  PROPERTIES COMPILE_OPTIONS "-Wno-pedantic"
)
set_source_files_properties("${DKSC_SOURCE_DIR}/reflection.cpp"
  PROPERTIES COMPILE_DEFINITIONS "NDEBUG"
)

target_include_directories(${PROJECT_NAME}
  PUBLIC
    "$<BUILD_INTERFACE:${DKSC_INCLUDE_DIR}>"
    "$<INSTALL_INTERFACE:include>"
  PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src/mesa-imported"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/uam/"
)

add_dependencies(${PROJECT_NAME} uam_mesa_c uam_mesa_cxx)
target_sources(${PROJECT_NAME} PRIVATE
  $<TARGET_OBJECTS:uam_mesa_c>
  $<TARGET_OBJECTS:uam_mesa_cxx>
)
target_link_libraries(${PROJECT_NAME} PUBLIC Threads::Threads)

if(NOT WIN32)
  target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

if(NOT MINGW)
  target_compile_definitions(${PROJECT_NAME} PRIVATE DESKTOP _GNU_SOURCE _USE_MATH_DEFINES)
else()
  target_compile_definitions(${PROJECT_NAME}
    PRIVATE DESKTOP _USE_MATH_DEFINES __STDC_FORMAT_MACROS __USE_MINGW_ANSI_STDIO=1
  )
  target_compile_options(${PROJECT_NAME} PRIVATE -mno-ms-bitfields)
endif()

if(DKSC_BUILD_SHARED)
  target_compile_definitions(${PROJECT_NAME} PRIVATE DKSC_BUILDING)
  target_compile_definitions(${PROJECT_NAME} PUBLIC DKSC_SHARED)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
if(DKSC_BUILD_SHARED)
  set_target_properties(${PROJECT_NAME} PROPERTIES
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
  )
endif()

if(DKSC_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if(DKSC_INSTALL)
  include(GNUInstallDirs)
  include(CMakePackageConfigHelpers)

  install(TARGETS dksc EXPORT dkscTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
  )
  install(DIRECTORY include/dksc DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
  install(EXPORT dkscTargets
    FILE dkscTargets.cmake
    NAMESPACE dksc::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/dksc
  )

  configure_package_config_file(
    cmake/dkscConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/dkscConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/dksc
  )
  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/dkscConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
  )
  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/dkscConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/dkscConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/dksc
  )

  install(FILES LICENSE
    DESTINATION ${CMAKE_INSTALL_DATADIR}/licenses/dksc
  )
endif()

add_library(dksc::dksc ALIAS dksc)
