# DokoCount -- a trainer for counting the points and the cards at Doppelkopf, for Windows and Android.
# C++20 on raylib 5.5 (its sources in third_party/raylib). The rules and the trainer are libraries without raylib, so
# they are tested without a window; the app is a Windows program or, for Android, the library libmain.so that
# tools/android_apk.py packs into an APK.
cmake_minimum_required( VERSION 3.22 )

# raylib 5.5 and its GLFW still ask for old CMake versions; CMake 4 refuses those without this floor.
set( CMAKE_POLICY_VERSION_MINIMUM 3.5 )
set( CMAKE_POLICY_DEFAULT_CMP0091 NEW )
set( CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" )

project( DokoCount VERSION 1.5.0 LANGUAGES C CXX )

set( CMAKE_CXX_STANDARD 20 )
set( CMAKE_CXX_STANDARD_REQUIRED ON )
set( CMAKE_CXX_EXTENSIONS OFF )

set( DOKO_BIN_DIR "" CACHE PATH "where the program is copied after each build (bin/<preset>)" )
option( DOKO_BUILD_APP "build the app (needs raylib)" ON )

if( ANDROID )
    set( DOKO_BUILD_TESTS OFF )
else()
    option( DOKO_BUILD_TESTS "build the tests and the tools" ON )
endif()

# Warnings for our own code only.
function( doko_warnings target )
    if( MSVC )
        # /MP4: the files of one target four at a time (the targets themselves run side by side as well).
        target_compile_options( ${target} PRIVATE /W4 /permissive- /utf-8 /MP4 /wd4244 /wd4267 /wd4305 )
        target_compile_definitions( ${target} PRIVATE _CRT_SECURE_NO_WARNINGS )
    else()
        target_compile_options( ${target} PRIVATE -Wall -Wextra -Wno-missing-field-initializers -fwrapv )
    endif()
endfunction()

# The rules of the game: cards, deals, tricks, scoring, bots.
file( GLOB DOKO_CORE_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/doko_core/*.cpp
                                               ${CMAKE_SOURCE_DIR}/src/doko_core/*.h )
if( DOKO_CORE_SOURCES )
    add_library( doko_core STATIC ${DOKO_CORE_SOURCES} )
    target_include_directories( doko_core PUBLIC ${CMAKE_SOURCE_DIR}/src )
    doko_warnings( doko_core )
endif()

# The trainer: skills, tasks, difficulty, repetition, progress.
file( GLOB DOKO_TRAINER_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/trainer_core/*.cpp
                                                  ${CMAKE_SOURCE_DIR}/src/trainer_core/*.h )
if( DOKO_TRAINER_SOURCES )
    add_library( trainer_core STATIC ${DOKO_TRAINER_SOURCES} )
    target_include_directories( trainer_core PUBLIC ${CMAKE_SOURCE_DIR}/src )
    target_include_directories( trainer_core SYSTEM PUBLIC ${CMAKE_SOURCE_DIR}/third_party/json )
    target_link_libraries( trainer_core PUBLIC doko_core )
    doko_warnings( trainer_core )
endif()

if( DOKO_BUILD_APP )
    set( BUILD_EXAMPLES OFF CACHE BOOL "" FORCE )
    set( BUILD_GAMES OFF CACHE BOOL "" FORCE )
    set( BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE )
    set( CUSTOMIZE_BUILD OFF CACHE BOOL "" FORCE )
    if( ANDROID )
        set( PLATFORM "Android" CACHE STRING "" FORCE )
    endif()
    add_subdirectory( third_party/raylib EXCLUDE_FROM_ALL )

    file( GLOB DOKO_APP_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/src/app/*.cpp ${CMAKE_SOURCE_DIR}/src/app/*.h )
    if( ANDROID )
        # NativeActivity loads libmain.so; raylib's android_main calls main().
        add_library( DokoCount SHARED ${DOKO_APP_SOURCES} )
        set_target_properties( DokoCount PROPERTIES OUTPUT_NAME main )
        # android_main lives in raylib's static library and must not be dropped by the linker.
        target_link_options( DokoCount PRIVATE "-Wl,-u,ANativeActivity_onCreate" "-Wl,-u,android_main" )
        target_link_libraries( DokoCount PRIVATE raylib android log EGL GLESv2 OpenSLES m )
        # The app's folder for the progress file comes from raylib's android_app.
        target_include_directories( DokoCount PRIVATE ${ANDROID_NDK}/sources/android/native_app_glue )
    else()
        add_executable( DokoCount WIN32 ${DOKO_APP_SOURCES} )
        if( WIN32 )
            # The program's icon in the Explorer and the taskbar (tools/make_icon.py draws it).
            target_sources( DokoCount PRIVATE ${CMAKE_SOURCE_DIR}/src/app/DokoCount.rc )
        endif()
        target_link_libraries( DokoCount PRIVATE raylib )
        target_compile_definitions( DokoCount PRIVATE DOKO_ASSETS="${CMAKE_SOURCE_DIR}/assets" )
        if( MSVC )
            # A window program without a console that still starts in main().
            target_link_options( DokoCount PRIVATE /ENTRY:mainCRTStartup )
        else()
            # Linux and the Steam Deck: no dependence on the system's C++ library version.
            target_link_options( DokoCount PRIVATE -static-libstdc++ -static-libgcc )
        endif()
    endif()
    target_include_directories( DokoCount PRIVATE ${CMAKE_SOURCE_DIR}/src )
    if( TARGET trainer_core )
        target_link_libraries( DokoCount PRIVATE trainer_core )
    elseif( TARGET doko_core )
        target_link_libraries( DokoCount PRIVATE doko_core )
    endif()
    target_compile_definitions( DokoCount PRIVATE DOKO_VERSION="${PROJECT_VERSION}" )
    doko_warnings( DokoCount )

    if( DOKO_BIN_DIR )
        add_custom_command( TARGET DokoCount POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory "${DOKO_BIN_DIR}"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:DokoCount> "${DOKO_BIN_DIR}" )
    endif()
endif()

if( DOKO_BUILD_TESTS )
    enable_testing()
    file( GLOB DOKO_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tests/*.cpp )
    if( DOKO_TEST_SOURCES AND TARGET doko_core )
        # The gamepad's focus is a part of the app without raylib, and tested here.
        # So are the canvas' fit and the layouts' rectangles (Canvas.cpp) and the pure parts of the input (Input.cpp);
        # the layouts' header and Input.cpp only need raylib's header for its types and keys, not the library.
        add_executable( doko_tests ${DOKO_TEST_SOURCES} ${CMAKE_SOURCE_DIR}/src/app/Focus.cpp
                                   ${CMAKE_SOURCE_DIR}/src/app/Input.cpp ${CMAKE_SOURCE_DIR}/src/app/Canvas.cpp )
        target_include_directories( doko_tests SYSTEM PRIVATE ${CMAKE_SOURCE_DIR}/third_party/doctest
                                                              ${CMAKE_SOURCE_DIR}/third_party/raylib/src )
        if( TARGET trainer_core )
            target_link_libraries( doko_tests PRIVATE trainer_core )
        else()
            target_link_libraries( doko_tests PRIVATE doko_core )
        endif()
        doko_warnings( doko_tests )
        # All tests, in independent parts that ctest runs at once: the two slowest cases come in eight parts, marked
        # [slow1] to [slow8] in their names; "unit" is everything else, so each case runs exactly once.
        # The two longest of the others run beside them; the filters leave no test out.
        set( DOKO_LONG_TESTS "*the tasks of S4*,*the levels and the rating*" )
        add_test( NAME unit COMMAND doko_tests "-tce=*[slow?]*,${DOKO_LONG_TESTS}" )
        add_test( NAME unit_long COMMAND doko_tests "-tc=${DOKO_LONG_TESTS}" )
        foreach( part RANGE 1 8 )
            add_test( NAME unit_slow${part} COMMAND doko_tests "-tc=*[slow${part}]*" )
        endforeach()
    endif()

    # Command-line tools: one program per file in tools/*.cpp.
    file( GLOB DOKO_TOOL_SOURCES CONFIGURE_DEPENDS ${CMAKE_SOURCE_DIR}/tools/*.cpp )
    foreach( tool_source ${DOKO_TOOL_SOURCES} )
        get_filename_component( tool_name ${tool_source} NAME_WE )
        add_executable( ${tool_name} ${tool_source} )
        if( TARGET trainer_core )
            target_link_libraries( ${tool_name} PRIVATE trainer_core )
        else()
            target_link_libraries( ${tool_name} PRIVATE doko_core )
        endif()
        doko_warnings( ${tool_name} )
        if( DOKO_BIN_DIR )
            add_custom_command( TARGET ${tool_name} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E make_directory "${DOKO_BIN_DIR}"
                COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:${tool_name}> "${DOKO_BIN_DIR}" )
        endif()
    endforeach()

    include( cmake/Doccheck.cmake )
    doko_doccheck()
endif()
