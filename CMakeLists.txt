cmake_minimum_required(VERSION 3.21)

project(KubeDrop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Quick)
find_package(Felgo REQUIRED)

if(COMMAND qt_policy)
    if(POLICY QTP0004)
        qt_policy(SET QTP0004 NEW)
    endif()
endif()

# Felgo 4 product metadata (replaces legacy qml/config.json)
set(PRODUCT_TITLE "KubeDrop")
set(PRODUCT_IDENTIFIER "com.kubedrop.app")
set(PRODUCT_VERSION_NAME "${PROJECT_VERSION}")
set(PRODUCT_VERSION_CODE 1)
set(PRODUCT_STAGE "test")
set(PRODUCT_LICENSE_KEY "")
set(FELGO_PLUGINS)

set(QML_FILES
    qml/Main.qml
)

qt_add_executable(appKubeDrop
    src/main.cpp
)

felgo_configure_executable(appKubeDrop)

qt_add_qml_module(appKubeDrop
    URI KubeDrop
    VERSION 1.0
    QML_FILES ${QML_FILES}
    NO_RESOURCE_TARGET_PATH
)

target_compile_definitions(appKubeDrop
    PRIVATE $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)

target_compile_options(appKubeDrop PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

target_link_libraries(appKubeDrop PRIVATE
    Felgo
    Qt6::Core
    Qt6::Quick
)
