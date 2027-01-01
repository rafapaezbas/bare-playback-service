cmake_minimum_required(VERSION 4.0)

find_package(cmake-bare REQUIRED PATHS node_modules/cmake-bare)
find_package(cmake-android REQUIRED PATHS node_modules/cmake-android)

project(bare_playback_service C CXX)

use_java()

add_bare_module(bare_playback_service)

target_sources(
  ${bare_playback_service}
  PRIVATE
    binding.cc
)

target_compile_features(${bare_playback_service} PRIVATE cxx_std_17)

# bare_native_activity comes from the Bare runtime that bare-ndk links into the app
target_link_libraries(
  ${bare_playback_service}
  PRIVATE
    android
)

# The service calls APIs up to Android 13, so this needs an ANDROID_PLATFORM of android-33 or
# later, as the workflows give it: -D ANDROID_PLATFORM=android-34
find_android_jar(android_jar)

add_dex(
  bare_playback_service_classes
  SOURCES
    lib/PlaybackService.java
  INCLUDE_JARS
    ${android_jar}
)

bare_target(target)

bare_module_target("." module NAME name)

# bare-build puts every addon's classes.dex in the app, next to bare-ndk's
install(
  FILES $<TARGET_PROPERTY:bare_playback_service_classes,DEX_FILE>
  DESTINATION ${target}/${name}
  RENAME classes.dex
)
