# plasma-iwd — a Plasma 6 widget for iwd (iNet Wireless Daemon)
# SPDX-License-Identifier: GPL-3.0-or-later

cmake_minimum_required(VERSION 3.16)
project(plasma-iwd VERSION 0.1.0 LANGUAGES CXX)

set(QT_MIN_VERSION 6.6.0)
set(KF6_MIN_VERSION 6.0.0)

find_package(ECM ${KF6_MIN_VERSION} REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

# Install QML modules into Qt's own import path (e.g. /usr/lib/qt6/qml) rather
# than KDE's default <prefix>/lib/qml. On distros like Arch the two differ, and
# plasmashell only searches Qt's path — otherwise the backend module loads
# nowhere and the applet shows "module ... is not installed".
set(KDE_INSTALL_USE_QT_SYS_PATHS ON CACHE BOOL "Install plugins/QML into Qt's paths")

include(KDEInstallDirs)
include(KDECMakeSettings)
include(KDECompilerSettings NO_POLICY_SCOPE)
include(ECMQmlModule)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 ${QT_MIN_VERSION} REQUIRED COMPONENTS Core DBus Qml Quick Network)
find_package(Plasma ${KF6_MIN_VERSION} REQUIRED)
find_package(KF6 ${KF6_MIN_VERSION} REQUIRED COMPONENTS I18n)

# Optional AddressSanitizer + UndefinedBehaviorSanitizer build for catching
# leaks, use-after-free and UB in the backend. Enable with:
#   cmake -B build-asan -DENABLE_ASAN=ON && cmake --build build-asan
# then load the module under a sanitized host (see README "Sanitizers").
option(ENABLE_ASAN "Build the backend with Address/UB sanitizers" OFF)
if(ENABLE_ASAN)
    set(IWD_SANITIZER_FLAGS
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
        -fno-sanitize-recover=all)
    add_compile_options(${IWD_SANITIZER_FLAGS})
    add_link_options(${IWD_SANITIZER_FLAGS})
    message(STATUS "plasma-iwd: AddressSanitizer + UBSan enabled")
endif()

add_subdirectory(plugin)

plasma_install_package(package io.github.iwd)
