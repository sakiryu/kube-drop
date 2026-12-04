cmake_minimum_required(VERSION 3.21)

project(KubeDrop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Qml Quick)
find_package(Felgo REQUIRED)

if(COMMAND qt_policy AND Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
    qt_policy(SET QTP0004 NEW)
endif()

# Felgo 4 product metadata (replaces legacy qml/config.json)
set(PRODUCT_TITLE "KubeDrop")
set(PRODUCT_IDENTIFIER "com.kubedrop.app")
set(PRODUCT_VERSION_NAME "${PROJECT_VERSION}")
set(PRODUCT_VERSION_CODE 1)
set(PRODUCT_STAGE "test")
set(PRODUCT_LICENSE_KEY "")
set(FELGO_PLUGINS)

function(kubedrop_enable_warnings target)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
    )
endfunction()

# Pure C++ core library (no Qt dependency)
add_library(KubeDropCore STATIC
    src/core/Tetromino.h
    src/core/Board.h
    src/core/Board.cpp
)
target_include_directories(KubeDropCore PUBLIC src)
kubedrop_enable_warnings(KubeDropCore)

set(ENGINE_SOURCES
    src/model/BoardModel.h
    src/model/BoardModel.cpp
    src/engine/Engine.h
    src/engine/Engine.cpp
)

set(QML_FILES
    qml/Main.qml
)

# Felgo application executable
qt_add_executable(appKubeDrop
    src/main.cpp
)

felgo_configure_executable(appKubeDrop)

qt_add_qml_module(appKubeDrop
    URI KubeDrop
    VERSION 1.0
    SOURCES ${ENGINE_SOURCES}
    QML_FILES ${QML_FILES}
    NO_RESOURCE_TARGET_PATH
)

target_compile_definitions(appKubeDrop
    PRIVATE $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
kubedrop_enable_warnings(appKubeDrop)

target_include_directories(appKubeDrop PRIVATE
    src
    src/model
    src/engine
)

target_link_libraries(appKubeDrop PRIVATE
    KubeDropCore
    Felgo
    Qt6::Core
    Qt6::Qml
    Qt6::Quick
)

# Unit tests
include(CTest)
if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    add_executable(TestCore tests/TestCore.cpp)
    target_link_libraries(TestCore PRIVATE KubeDropCore Qt6::Test)
    kubedrop_enable_warnings(TestCore)
    add_test(NAME TestCore COMMAND TestCore)

    add_executable(TestEngine
        tests/TestEngine.cpp
        ${ENGINE_SOURCES}
    )
    target_link_libraries(TestEngine PRIVATE KubeDropCore Qt6::Qml Qt6::Test)
    kubedrop_enable_warnings(TestEngine)
    add_test(NAME TestEngine COMMAND TestEngine)
endif()
