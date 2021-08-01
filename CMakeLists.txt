cmake_minimum_required(VERSION 3.12)
project(Lua)

enable_language(C)

option(STATIC_BUILD "Build static version of Lua, default is OFF" OFF)
option(LTESTS "Controls whether ltests are enabled in Debug mode" OFF)

if (STATIC_BUILD)
    message(STATUS "STATIC library build enabled")
else()
    message(STATUS "DYNAMIC library build enabled")
endif()


include_directories("${PROJECT_SOURCE_DIR}")
if (CMAKE_BUILD_TYPE STREQUAL "DEBUG" AND LTESTS)
    message(STATUS "Enabling Lua extended test harness 'ltests'")
    add_definitions(-DLUA_USER_H="ltests.h")
endif ()

# define the lua core source files
set(LUA_CORE_SRCS lapi.c lcode.c lctype.c ldebug.c ldo.c ldump.c
        lfunc.c lgc.c llex.c lmem.c lobject.c lopcodes.c
        lparser.c lstate.c lstring.c ltable.c ltm.c lundump.c
        lvm.c lzio.c)
if (LTESTS)
    append(LUA_CORE_SRCS ltests.c)
endif()
# define the lua lib source files
set(LUA_LIB_SRCS lauxlib.c lbaselib.c lcorolib.c ldblib.c liolib.c
        lmathlib.c loslib.c ltablib.c lstrlib.c loadlib.c linit.c lutf8lib.c)
file(GLOB ALL_HEADERS "${PROJECT_SOURCE_DIR}/*.h")
set(LUA_HEADERS lua.h luaconf.h lualib.h lauxlib.h)

if (MSVC OR APPLE)
    source_group("Lua Headers" FILES ${ALL_HEADERS})
    source_group("Lua Source Files" FILES ${LUA_CORE_SRCS} ${LUA_LIB_SRCS})
    if (APPLE)
        set(EXTRA_LIBRARIES m readline)
    endif ()
elseif (NOT WIN32)
    # On Linux we need to link libdl to get access to
    # functions like dlopen()
    # ubsan can be added to get -fsanitize=undefined
    set(EXTRA_LIBRARIES m dl readline)
endif ()

if (NOT STATIC_BUILD)
    set(LIBLUA_BUILD_TYPE SHARED)
endif()

set(LIB_NAME lua54)
#Main library
add_library(${LIB_NAME} ${LIBLUA_BUILD_TYPE} 
        ${ALL_HEADERS}
        ${LUA_LIB_SRCS} 
        ${LUA_CORE_SRCS}
        )
target_link_libraries(${LIB_NAME} ${EXTRA_LIBRARIES})
if (NOT STATIC_BUILD)
    if (WIN32)
            # enable DLL export
        set_property(
                TARGET ${LIB_NAME}
                APPEND
                PROPERTY COMPILE_DEFINITIONS LUA_BUILD_AS_DLL)
    else ()
        set_target_properties(${LIBRAVI_NAME} PROPERTIES PREFIX "")
    endif ()
else ()
    set_target_properties(${LIBRAVI_NAME} PROPERTIES PREFIX "")
endif ()
if (APPLE)
    set_property(
            TARGET ${LIB_NAME}
            APPEND
            PROPERTY COMPILE_DEFINITIONS "LUA_USE_MACOSX=1")
elseif (UNIX)
    set_property(
            TARGET ${LIB_NAME}
            APPEND
            PROPERTY COMPILE_DEFINITIONS "LUA_USE_LINUX=1")
endif ()

# Lua executable
add_executable(lua lua.c)
target_link_libraries(lua ${LIB_NAME})

configure_file(lua-config.cmake.in lua-config.cmake @ONLY)
if (WIN32)
    configure_file(lua-env.bat.in lua-env.bat @ONLY)
    set(LUA_SCRIPTS ${CMAKE_CURRENT_BINARY_DIR}/lua-env.bat)
elseif (APPLE)
    configure_file(lua-env.osx.sh.in lua-env.sh @ONLY)
    set(LUA_SCRIPTS ${CMAKE_CURRENT_BINARY_DIR}/lua-env.sh)
else()
    configure_file(lua-env.linux.sh.in lua-env.sh @ONLY)
    set(LUA_SCRIPTS ${CMAKE_CURRENT_BINARY_DIR}/lua-env.sh)
endif()
install(FILES ${LUA_HEADERS}
        DESTINATION include)
install(TARGETS ${LIB_NAME} lua
        RUNTIME DESTINATION bin
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib)
install(FILES ${LUA_SCRIPTS}
        DESTINATION bin)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/lua-config.cmake
        DESTINATION cmake)