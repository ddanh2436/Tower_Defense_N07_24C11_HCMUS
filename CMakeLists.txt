cmake_minimum_required(VERSION 3.16)
project(HoiChuong CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()

# SFML 2.6.2, liên kết tĩnh. Thư mục include/ và lib/ của repo chỉ dành cho Tower.sln.
set(BUILD_SHARED_LIBS OFF)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 2.6.2
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(SFML)

if(MSVC)
    add_compile_options(/utf-8)
else()
    add_link_options(-static) # exe không cần DLL của MinGW
endif()

# Toàn bộ game trừ main(), dùng chung cho Tower và harness.
file(GLOB SOURCES CONFIGURE_DEPENDS Tower/*.cpp)
list(FILTER SOURCES EXCLUDE REGEX "MainPrg.cpp$")
add_library(core STATIC ${SOURCES})
target_include_directories(core PUBLIC Tower)
target_link_libraries(core PUBLIC sfml-graphics sfml-window sfml-audio sfml-system)

add_executable(Tower Tower/MainPrg.cpp)
target_link_libraries(Tower PRIVATE core)
set_target_properties(Tower PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Tower")

# Game đọc assets/ và data/ theo thư mục làm việc: cmake --build build --target run
add_custom_target(run COMMAND Tower WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Tower" USES_TERMINAL)

# SFML nạp openal32.dll lúc chạy: đặt cạnh exe.
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x64/openal32.dll")
else()
    set(OPENAL_DLL "${sfml_SOURCE_DIR}/extlibs/bin/x86/openal32.dll")
endif()
add_custom_command(TARGET Tower POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${OPENAL_DLL}" "$<TARGET_FILE_DIR:Tower>")

include(CTest)
if(BUILD_TESTING)
    add_executable(h tests/harness.cpp)
    target_link_libraries(h PRIVATE core opengl32)
    add_dependencies(h Tower) # Tower chép openal32.dll vào cùng thư mục
    foreach(mode test audit app)
        add_test(NAME ${mode} COMMAND h ${mode} WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Tower")
    endforeach()
    add_executable(spec tests/spec.cpp)
    target_link_libraries(spec PRIVATE core)
    add_dependencies(spec Tower)
    add_test(NAME spec COMMAND spec WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}/Tower")
endif()
