Cmake
cmake_minimum_required(VERSION 3.18)
project(selfoop LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(dobby)

add_library(selfoop SHARED
    jni/selfoop_hook.cpp
)

target_include_directories(selfoop PRIVATE
    dobby/include
    jni
)

find_library(log-lib log)
find_library(dl-lib dl)
find_library(android-lib android)
find_library(egl-lib EGL)
find_library(gles-lib GLESv2)
find_library(z-lib z)

target_link_libraries(selfoop PRIVATE
    dobby
    ${log-lib}
    ${dl-lib}
    ${android-lib}
    ${egl-lib}
    ${gles-lib}
    ${z-lib}
)
