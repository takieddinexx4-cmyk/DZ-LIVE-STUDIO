cmake_minimum_required(VERSION 3.28)

file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" DZ_VERSION_RAW)
string(STRIP "${DZ_VERSION_RAW}" DZ_VERSION)

project(DZLiveStudio VERSION ${DZ_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(DZ_WITH_QT "Build the Qt 6 / QML desktop application" ON)
option(DZ_WITH_LIBOBS "Enable runtime libobs engine loading (dynamic, Windows)" ON)
option(DZ_BUILD_TESTS "Build unit tests" ON)

if(MSVC)
  add_compile_options(/W4 /permissive- /utf-8 /EHsc)
  add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN UNICODE _UNICODE)
else()
  add_compile_options(-Wall -Wextra)
endif()

# ---------------------------------------------------------------- core ----
file(GLOB DZ_CORE_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/core/src/*.cpp")
file(GLOB DZ_CORE_HEADERS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/core/include/dz/*.hpp")

add_library(dz_core STATIC ${DZ_CORE_SOURCES} ${DZ_CORE_HEADERS})
target_include_directories(dz_core PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/core/include")
target_compile_definitions(dz_core PUBLIC
  DZ_VERSION_STRING="${DZ_VERSION}")

# --------------------------------------------------------------- tests ----
if(DZ_BUILD_TESTS)
  enable_testing()

  add_executable(dz_core_tests tests/test_main.cpp)
  target_link_libraries(dz_core_tests PRIVATE dz_core)
  add_test(NAME dz_core_tests COMMAND dz_core_tests)

  add_executable(dz_selftest tests/selftest_main.cpp)
  target_link_libraries(dz_selftest PRIVATE dz_core)
  add_test(NAME dz_selftest COMMAND dz_selftest)
endif()

# ----------------------------------------------------------------- app ----
if(DZ_WITH_QT)
  find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Network)
  qt_standard_project_setup(REQUIRES 6.5)

  file(GLOB_RECURSE DZ_APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/*.cpp")
  file(GLOB_RECURSE DZ_APP_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/*.hpp")

  qt_add_executable(DZLiveStudio
    ${DZ_APP_SOURCES}
    ${DZ_APP_HEADERS}
    ui/resources.qrc
  )

  target_include_directories(DZLiveStudio PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/app")
  target_link_libraries(DZLiveStudio PRIVATE
    dz_core
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::Network)

  if(DZ_WITH_LIBOBS)
    target_compile_definitions(DZLiveStudio PRIVATE DZ_WITH_LIBOBS=1)
  endif()

  if(WIN32)
    # Credential Manager (advapi32) for stream key / token storage.
    target_link_libraries(DZLiveStudio PRIVATE advapi32)
    set_target_properties(DZLiveStudio PROPERTIES WIN32_EXECUTABLE TRUE)
  endif()

  install(TARGETS DZLiveStudio RUNTIME DESTINATION .)
endif()
