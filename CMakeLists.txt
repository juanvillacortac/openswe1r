cmake_minimum_required(VERSION 3.5)
project(OpenSWE1R)

option(USE_VM "Use hardware virtualization backend for Unicorn-Engine" OFF)
option(OPENSWE1R_GLES "Build with OpenGL ES 3.0 + EGL backend (handhelds, KMS/DRM)" OFF)
option(OPENSWE1R_BUILD_UNICORN "Build Unicorn from 3rdparty/ submodule" OFF)


set(CMAKE_C_STANDARD 11)

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake/")

find_package(ENet)
if(OPENSWE1R_BUILD_UNICORN)
  set(UNICORN_ARCH "x86" CACHE STRING "" FORCE)
  set(UNICORN_BUILD_SAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
  add_subdirectory(3rdparty/unicorn EXCLUDE_FROM_ALL)
  set(LIBUNICORN_FOUND TRUE)
  set(LIBUNICORN_LIBRARY unicorn)
  set(LIBUNICORN_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/3rdparty/unicorn/include)
else()
  find_package(Unicorn REQUIRED)
endif()
if(OPENSWE1R_GLES)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GLESv2 REQUIRED glesv2)
  pkg_check_modules(EGL REQUIRED egl)
else()
  find_package(OpenGL REQUIRED)
  find_package(GLEW REQUIRED)
endif()
find_package(SDL2 REQUIRED)
find_package(OpenAL REQUIRED)

if(ENET_FOUND)
  include_directories(SYSTEM
    ${ENET_INCLUDE_DIR}
  )
endif()

include_directories(SYSTEM
  ${LIBUNICORN_INCLUDE_DIR}
  ${SDL2_INCLUDE_DIR}
  ${OPENAL_INCLUDE_DIR}
)
if(OPENSWE1R_GLES)
  include_directories(SYSTEM
    ${GLESv2_INCLUDE_DIRS}
    ${EGL_INCLUDE_DIRS}
  )
else()
  include_directories(SYSTEM
    ${OPENGL_INCLUDE_DIR}
  )
endif()

add_executable(openswe1r
  main.c
  emulation.c
  export.c
  shader.c
  alloc.c
  linux_display.c
  fs_util.c

  dll/kernel32.c

  com/a3d.c
  com/dplay.c
)

if(OPENSWE1R_GLES)
  target_compile_definitions(openswe1r PUBLIC -DOPENSWE1R_GLES)
endif()

# Determine version information
if(CMAKE_SIZEOF_VOID_P LESS 8)
  set(APP_BUILD_CONFIG x86)
else()
  set(APP_BUILD_CONFIG x64)
endif()
if(WIN32)
  string(APPEND APP_BUILD_CONFIG "-Windows")
  if(MSVC)
    string(APPEND APP_BUILD_CONFIG "-MSVC")
  elseif(MSYS)
    string(APPEND APP_BUILD_CONFIG "-MSYS")
  endif()
elseif(APPLE)
  string(APPEND APP_BUILD_CONFIG "-macOS")
else()
  string(APPEND APP_BUILD_CONFIG "-Linux")
endif()

add_custom_command(
  OUTPUT ${CMAKE_BINARY_DIR}/.generated
         ${CMAKE_BINARY_DIR}/app_version.h
  PRE_BUILD
  COMMAND
    ${CMAKE_COMMAND}
    -D APP_VERSION_DIR=${CMAKE_BINARY_DIR}
    -D APP_BUILD_CONFIG=${APP_BUILD_CONFIG}
    -P cmake/create_app_version.cmake
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
target_sources(openswe1r PUBLIC ${CMAKE_BINARY_DIR}/app_version.h)
target_include_directories(openswe1r PRIVATE ${CMAKE_BINARY_DIR})

include(package.cmake)

if(USE_VM)
  target_compile_definitions(openswe1r PUBLIC -DUC_KVM)
  target_sources(openswe1r PUBLIC
    uc_kvm.c
  )
else()
  target_link_libraries(openswe1r
    ${LIBUNICORN_LIBRARY}
  )
endif()

if(ENET_FOUND)
  target_compile_definitions(openswe1r PUBLIC -DDPLAY_ENET)
  target_link_libraries(openswe1r
    ${ENET_LIBRARIES}
  )
endif()

if(OPENSWE1R_GLES)
  target_link_libraries(openswe1r
    ${GLESv2_LIBRARIES}
    ${EGL_LIBRARIES}
    ${SDL2_LIBRARY}
    ${OPENAL_LIBRARY}
    m
  )
else()
  target_link_libraries(openswe1r
    ${OPENGL_LIBRARIES}
    GLEW::GLEW
    ${SDL2_LIBRARY}
    ${OPENAL_LIBRARY}
  )
endif()

# aarch64 handheld portability: static-libgcc to keep glibc symbol deps low,
# rpath=Origin so the launcher can LD_LIBRARY_PATH=libs.aarch64 for OpenAL.
if(UNIX AND NOT APPLE AND OPENSWE1R_GLES)
  target_link_options(openswe1r PRIVATE -static-libgcc -no-pie
    -Wl,-rpath,'$ORIGIN/libs.aarch64' -Wl,--allow-shlib-undefined)
endif()

if(MSVC)
  # Silence MSVC CRT security warnings
  target_compile_definitions(openswe1r PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()