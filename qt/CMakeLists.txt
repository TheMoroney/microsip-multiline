cmake_minimum_required(VERSION 3.25)

project(MicroSIPUniversal VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

if(WIN32)
    if(NOT PJSIP_ROOT)
        message(FATAL_ERROR "PJSIP_ROOT is required for the Windows Qt build.")
    endif()

    find_library(PJSIP_LIBRARY
        NAMES libpjproject-x86_64-x64-vc14-Release-Static.lib
        HINTS "${PJSIP_ROOT}/lib"
        REQUIRED)

    if(NOT PJSIP_DEPENDENCY_DIR)
        message(FATAL_ERROR "PJSIP_DEPENDENCY_DIR is required for the Windows Qt build.")
    endif()

    find_library(OPUS_LIBRARY NAMES opus.lib opus HINTS "${PJSIP_DEPENDENCY_DIR}/lib" REQUIRED)
    find_library(SSL_LIBRARY NAMES libssl.lib libssl HINTS "${PJSIP_DEPENDENCY_DIR}/lib" REQUIRED)
    find_library(CRYPTO_LIBRARY NAMES libcrypto.lib libcrypto HINTS "${PJSIP_DEPENDENCY_DIR}/lib" REQUIRED)
    find_library(SQLITE3_LIBRARY NAMES sqlite3.lib sqlite3 HINTS "${PJSIP_DEPENDENCY_DIR}/lib" REQUIRED)

    set(PJSIP_LINK_LIBRARIES
        "${PJSIP_LIBRARY}"
        "${OPUS_LIBRARY}"
        "${SSL_LIBRARY}"
        "${CRYPTO_LIBRARY}"
        "${SQLITE3_LIBRARY}"
        ws2_32
        winmm
        ole32
        uuid
        crypt32
        bcrypt
        secur32
        iphlpapi
        strmiids
        dmoguids
        wmcodecdspuuid
        msdmo
        Wtsapi32)

    set(PJSIP_INCLUDE_DIRS
        "${PJSIP_ROOT}/pjlib/include"
        "${PJSIP_ROOT}/pjlib-util/include"
        "${PJSIP_ROOT}/pjnath/include"
        "${PJSIP_ROOT}/pjmedia/include"
        "${PJSIP_ROOT}/pjsip/include"
        "${PJSIP_ROOT}/pjsip-apps/include"
        "${PJSIP_ROOT}/third_party/opus/include"
        "${PJSIP_ROOT}/third_party/srtp/include"
        "${PJSIP_ROOT}/third_party/resample/include"
        "${PJSIP_ROOT}/third_party/speex/include"
        "${PJSIP_ROOT}/third_party/gsm/inc"
        "${PJSIP_ROOT}/third_party/ilbc/include"
        "${PJSIP_ROOT}/third_party/milenage/include"
        "${PJSIP_ROOT}/third_party/webrtc/src"
        "${PJSIP_ROOT}/third_party/webrtc/include"
        "${PJSIP_DEPENDENCY_DIR}/include")
else()
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(PJPROJECT REQUIRED IMPORTED_TARGET libpjproject)
    set(PJSIP_LINK_LIBRARIES PkgConfig::PJPROJECT)
    set(PJSIP_INCLUDE_DIRS ${PJPROJECT_INCLUDE_DIRS})
endif()

add_executable(MicroSIPUniversal WIN32
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/SipEngine.cpp
    src/SipEngine.h
    src/Account.h
    src/AccountStore.cpp
    src/AccountStore.h)

target_include_directories(MicroSIPUniversal PRIVATE
    src
    ${PJSIP_INCLUDE_DIRS})

target_link_libraries(MicroSIPUniversal PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    ${PJSIP_LINK_LIBRARIES})

set_target_properties(MicroSIPUniversal PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
