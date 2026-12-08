cmake_minimum_required(VERSION 3.22)

project(KubeDrop VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Qml Quick Widgets)
find_package(Felgo REQUIRED)

if(COMMAND qt_policy)
    if(Qt6_VERSION VERSION_GREATER_EQUAL "6.5.0")
        qt_policy(SET QTP0001 NEW)
    endif()
    if(Qt6_VERSION VERSION_GREATER_EQUAL "6.8.0")
        qt_policy(SET QTP0004 NEW)
    endif()
endif()

# Felgo 4 product metadata (preserves any -DPRODUCT_* CLI overrides)
if(NOT PRODUCT_TITLE)
    set(PRODUCT_TITLE "KubeDrop")
endif()
if(NOT PRODUCT_IDENTIFIER)
    set(PRODUCT_IDENTIFIER "com.kubedrop.app")
endif()
if(NOT PRODUCT_VERSION_NAME)
    set(PRODUCT_VERSION_NAME "${PROJECT_VERSION}")
endif()
if(NOT PRODUCT_VERSION_CODE)
    set(PRODUCT_VERSION_CODE 1)
endif()
if(NOT PRODUCT_STAGE)
    set(PRODUCT_STAGE "test")
endif()
set(FELGO_PLUGINS)

option(KUBEDROP_ENABLE_ASAN "Enable AddressSanitizer (and UBSan on Unix) for C++ targets" OFF)
option(KUBEDROP_ENABLE_HOT_RELOAD "Connect appKubeDrop to Felgo QML Hot Reload for live QML iteration" OFF)

function(kubedrop_configure_target target)
    target_compile_options(${target} PRIVATE
        $<$<BOOL:${MSVC}>:/W4>
        $<$<AND:$<CXX_COMPILER_ID:GNU,Clang,AppleClang>,$<NOT:$<BOOL:${MSVC}>>>:-Wall -Wextra -Wpedantic>
    )
    if(KUBEDROP_ENABLE_ASAN)
        if(MSVC)
            target_compile_options(${target} PRIVATE /fsanitize=address)
        elseif(NOT MINGW AND CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
            target_compile_options(${target} PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
            target_link_options(${target} PRIVATE -fsanitize=address,undefined)
        else()
            message(WARNING "KUBEDROP_ENABLE_ASAN is not supported on MinGW; ignoring.")
        endif()
    endif()
endfunction()

# 1. Pure C++ core library (zero Qt dependencies)
add_library(KubeDropCore STATIC
    src/core/Tetromino.h
    src/core/Board.h
    src/core/Board.cpp
)
target_include_directories(KubeDropCore PUBLIC src/core)
kubedrop_configure_target(KubeDropCore)

# 2. Qt/QML engine module (compiled once, shared by app and tests)
qt_add_qml_module(KubeDropEngine
    STATIC
    URI KubeDrop
    VERSION 1.0
    OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/KubeDrop"
    SOURCES
        src/model/BoardModel.h
        src/model/BoardModel.cpp
        src/engine/Engine.h
        src/engine/Engine.cpp
)
target_include_directories(KubeDropEngine PUBLIC
    src/model
    src/engine
)
target_link_libraries(KubeDropEngine PUBLIC
    KubeDropCore
    Qt6::Core
    Qt6::Qml
)
kubedrop_configure_target(KubeDropEngine)

# 3. Felgo application executable
set_source_files_properties(qml/common/Style.qml
    PROPERTIES QT_QML_SINGLETON_TYPE TRUE
)

set(QML_FILES
    qml/Main.qml
    qml/common/Style.qml
    qml/components/ActionButton.qml
    qml/components/ArcadeBackdrop.qml
    qml/components/BlockCell.qml
    qml/components/BoardView.qml
    qml/components/PiecePreview.qml
    qml/components/PlayKeyboardController.qml
    qml/components/PlayTouchController.qml
    qml/components/StatReadout.qml
    qml/components/StatusOverlay.qml
    qml/scenes/MenuScene.qml
    qml/scenes/PlayScene.qml
)

set(ASSET_FILES
    assets/audio/clear.wav
    assets/audio/levelup.wav
    assets/audio/lock.wav
    assets/audio/move.wav
    assets/audio/over.wav
    assets/audio/pulse.wav
    assets/audio/rotate.wav
    assets/fonts/PressStart2P-Regular.ttf
    assets/fonts/Silkscreen-Bold.ttf
    assets/fonts/Silkscreen-Regular.ttf
    assets/icons/app_icon.png
)

qt_add_executable(appKubeDrop
    src/main.cpp
    src/ui/BlockImageProvider.h
    src/ui/BlockImageProvider.cpp
)
target_include_directories(appKubeDrop PRIVATE src/ui)

felgo_configure_executable(appKubeDrop)

if(KUBEDROP_ENABLE_HOT_RELOAD)
    find_package(FelgoHotReload REQUIRED)
    felgohotreload_configure_executable(appKubeDrop)

    # Embed runtime assets (fonts, audio, icon) but omit QML_FILES and qmlcachegen so
    # Felgo's FhrUrlInterceptor redirects every QML load to live files on disk without QRC shadowing.
    qt_add_resources(appKubeDrop KubeDropAssets
        PREFIX "/"
        FILES ${ASSET_FILES}
    )

    set(_hotreload_qmldir_dir "${CMAKE_CURRENT_BINARY_DIR}/hotreload_KubeDropUI")
    set(_hotreload_qmldir "${_hotreload_qmldir_dir}/qmldir")
    set(_hotreload_qmldir_content "module KubeDropUI\nprefer :/\n")
    foreach(_qml_file IN LISTS QML_FILES)
        get_filename_component(_qml_type "${_qml_file}" NAME_WE)
        get_source_file_property(_is_singleton "${_qml_file}" QT_QML_SINGLETON_TYPE)
        if(_is_singleton)
            string(APPEND _hotreload_qmldir_content "singleton ${_qml_type} 1.0 ${_qml_file}\n")
        else()
            string(APPEND _hotreload_qmldir_content "${_qml_type} 1.0 ${_qml_file}\n")
        endif()
    endforeach()
    file(MAKE_DIRECTORY "${_hotreload_qmldir_dir}")
    file(CONFIGURE
        OUTPUT "${_hotreload_qmldir}"
        CONTENT "${_hotreload_qmldir_content}"
        @ONLY
    )

    qt_add_resources(appKubeDrop KubeDropHotReloadQmldir
        PREFIX "/KubeDropUI"
        BASE "${_hotreload_qmldir_dir}"
        FILES "${_hotreload_qmldir}"
    )
else()
    qt_add_qml_module(appKubeDrop
        URI KubeDropUI
        VERSION 1.0
        QML_FILES ${QML_FILES}
        RESOURCES ${ASSET_FILES}
        NO_RESOURCE_TARGET_PATH
    )
endif()

target_compile_definitions(appKubeDrop
    PRIVATE $<$<OR:$<CONFIG:Debug>,$<CONFIG:RelWithDebInfo>>:QT_QML_DEBUG>
)
kubedrop_configure_target(appKubeDrop)

target_link_libraries(appKubeDrop PRIVATE
    KubeDropEngine
    KubeDropEngineplugin
    Felgo
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::Widgets
)

# 4. Headless unit tests (desktop builds)
include(CTest)
if(BUILD_TESTING AND NOT ANDROID AND NOT IOS)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    function(kubedrop_add_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE ${ARGN} Qt6::Test)
        kubedrop_configure_target(${name})
        add_test(NAME ${name} COMMAND ${name})
        if(WIN32)
            set_tests_properties(${name} PROPERTIES
                ENVIRONMENT_MODIFICATION
                    "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>"
            )
        endif()
    endfunction()

    kubedrop_add_test(TestCore tests/TestCore.cpp KubeDropCore)
    kubedrop_add_test(TestEngine tests/TestEngine.cpp KubeDropEngine KubeDropEngineplugin)
endif()

# 5. QDoc documentation target (generates docs/html from docs/kubedrop.qdoc and C++ comments)
find_program(QDOC_EXECUTABLE
    NAMES qdoc
    HINTS "${Qt6_DIR}/../../../bin"
)
if(QDOC_EXECUTABLE)
    get_target_property(_qt_core_inc Qt6::Core INTERFACE_INCLUDE_DIRECTORIES)
    get_target_property(_qt_qml_inc Qt6::Qml INTERFACE_INCLUDE_DIRECTORIES)
    set(_qdoc_includes)
    foreach(_inc IN LISTS _qt_core_inc _qt_qml_inc)
        list(APPEND _qdoc_includes "-I${_inc}")
    endforeach()
    list(REMOVE_DUPLICATES _qdoc_includes)

    add_custom_target(docs
        COMMAND "${CMAKE_COMMAND}" -E rm -rf "${CMAKE_CURRENT_SOURCE_DIR}/docs/html"
        COMMAND "${QDOC_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/docs/kubedrop.qdocconf"
            ${_qdoc_includes}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "Generating KubeDrop HTML tutorial & API reference with QDoc"
        VERBATIM
    )
endif()
