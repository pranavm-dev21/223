cmake_minimum_required(VERSION 3.22)

project(FlowDictate VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Quick Qml QuickControls2)
find_package(SQLite3 REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(spdlog REQUIRED)
# miniaudio is handled below as a header-only library
# find_package(miniaudio CONFIG REQUIRED)
find_package(Threads REQUIRED)

set(THIRD_PARTY_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party")

# miniaudio is a single-header library; include it directly
if(EXISTS "${THIRD_PARTY_DIR}/miniaudio/miniaudio.h")
    message(STATUS "Found miniaudio in third_party")
    add_library(miniaudio INTERFACE)
    target_include_directories(miniaudio INTERFACE "${THIRD_PARTY_DIR}/miniaudio")
else()
    message(WARNING "miniaudio not found. Clone it into third_party/miniaudio")
endif()

if(EXISTS "${THIRD_PARTY_DIR}/whisper.cpp/CMakeLists.txt")
    add_subdirectory("${THIRD_PARTY_DIR}/whisper.cpp" "${CMAKE_CURRENT_BINARY_DIR}/whisper.cpp")
else()
    message(WARNING "whisper.cpp submodule is missing. Run: git submodule update --init --recursive")
endif()

if(EXISTS "${THIRD_PARTY_DIR}/llama.cpp/CMakeLists.txt")
    add_subdirectory("${THIRD_PARTY_DIR}/llama.cpp" "${CMAKE_CURRENT_BINARY_DIR}/llama.cpp")
else()
    message(WARNING "llama.cpp submodule is missing. Run: git submodule update --init --recursive")
endif()

set(FLOWDICTATE_SOURCES
    main.cpp
    src/app.cpp
    src/core/audio_engine.cpp
    src/core/whisper_engine.cpp
    src/core/llama_engine.cpp
    src/core/prompt_cache.cpp
    src/adaptive/user_profile_manager.cpp
    src/adaptive/edit_detector.cpp
    src/adaptive/adaptive_prompt_builder.cpp
    src/utils/input_sanitizer.cpp
    src/utils/integrity_checker.cpp
    src/utils/model_verifier.cpp
    src/utils/performance_profiler.cpp
)

if(WIN32)
    list(APPEND FLOWDICTATE_SOURCES
        src/core/hotkey_manager_win32.cpp
        src/core/text_typer_win32.cpp
    )
elseif(APPLE)
    list(APPEND FLOWDICTATE_SOURCES
        src/core/hotkey_manager_macos.mm
        src/core/text_typer_macos.mm
    )
elseif(UNIX AND NOT APPLE)
    list(APPEND FLOWDICTATE_SOURCES
        src/core/hotkey_manager_linux.cpp
        src/core/text_typer_linux.cpp
    )
endif()

add_executable(FlowDictate ${FLOWDICTATE_SOURCES})

target_include_directories(FlowDictate PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/whisper.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/llama.cpp
)

target_link_libraries(FlowDictate PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Quick
    Qt6::Qml
    Qt6::QuickControls2
    SQLite::SQLite3
    nlohmann_json::nlohmann_json
    spdlog::spdlog
    Threads::Threads
)

if(TARGET whisper)
    target_link_libraries(FlowDictate PRIVATE whisper)
endif()

if(TARGET llama)
    target_link_libraries(FlowDictate PRIVATE llama)
endif()

if(WIN32)
    set_target_properties(FlowDictate PROPERTIES
        WIN32_EXECUTABLE TRUE
    )

    set_target_properties(FlowDictate PROPERTIES
        LINK_FLAGS "/SUBSYSTEM:WINDOWS /ENTRY:wWinMainCRTStartup"
    )

    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} /NXCOMPAT /DYNAMICBASE")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} /guard:cf")

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.rc")
        target_sources(FlowDictate PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/assets/app_icon.rc")
    endif()

    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/FlowDictate.manifest")
        target_sources(FlowDictate PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/FlowDictate.manifest")
    endif()

    target_link_libraries(FlowDictate PRIVATE user32)
elseif(APPLE)
    find_library(COCOA_LIBRARY Cocoa REQUIRED)
    find_library(CARBON_LIBRARY Carbon REQUIRED)
    target_link_libraries(FlowDictate PRIVATE ${COCOA_LIBRARY} ${CARBON_LIBRARY})
elseif(UNIX)
    find_package(X11 REQUIRED)
    target_link_libraries(FlowDictate PRIVATE X11::X11)
endif()

# Keep the project ready for Qt QML assets and runtime model storage.
file(GLOB_RECURSE FLOWDICTATE_QML_FILES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/ui_qml/*.qml"
)

if(FLOWDICTATE_QML_FILES)
    qt_add_qml_module(FlowDictate
        URI FlowDictate
        VERSION 1.0
        RESOURCE_PREFIX "/"
        QML_FILES ${FLOWDICTATE_QML_FILES}
    )
endif()

set_target_properties(FlowDictate PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)
