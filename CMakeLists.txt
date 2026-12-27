cmake_minimum_required(VERSION 3.12)
project(Lua C)

option(STATIC_BUILD "Build static version of Lua, default is OFF" OFF)
option(LTESTS "Build Lua's internal tests (ltests), default is OFF" OFF)

if (STATIC_BUILD)
    message(STATUS "STATIC library build enabled")
else()
    message(STATUS "DYNAMIC library build enabled")
endif()

get_property(MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if (NOT MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_C_STANDARD 99)

if (MSVC)
    # Disable warnings about the security of standard C functions
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra)
endif()

# These must apply to lua.c as well as the library
if (APPLE)
    add_compile_definitions(LUA_USE_MACOSX)
elseif (UNIX)
    add_compile_definitions(LUA_USE_LINUX)
endif()

include_directories("${PROJECT_SOURCE_DIR}")

# define the lua core source files
set(LUA_CORE_SRCS lapi.c lcode.c lctype.c ldebug.c ldo.c ldump.c
        lfunc.c lgc.c llex.c lmem.c lobject.c lopcodes.c
        lparser.c lstate.c lstring.c ltable.c ltm.c lundump.c
        lvm.c lzio.c)
if (LTESTS)
    message(STATUS "Enabling Lua extended test harness 'ltests'")
    add_compile_definitions(LUA_USER_H="ltests.h")
    list(APPEND LUA_CORE_SRCS ltests.c)
endif()

# define the lua lib source files
set(LUA_LIB_SRCS lauxlib.c lbaselib.c lcorolib.c ldblib.c liolib.c
        lmathlib.c loslib.c ltablib.c lstrlib.c loadlib.c linit.c lutf8lib.c)

file(GLOB ALL_HEADERS "${PROJECT_SOURCE_DIR}/*.h")
set(LUA_HEADERS lua.h luaconf.h lualib.h lauxlib.h)

if (APPLE)
    set(EXTRA_LIBRARIES m)
elseif (NOT WIN32)
    # On Linux we need to link libdl to get access to functions like dlopen()
    set(EXTRA_LIBRARIES m dl)
endif()

# readline is used by lua.c only, and is optional
if (NOT WIN32)
    find_path(READLINE_INCLUDE_DIR readline/readline.h)
    find_library(READLINE_LIBRARY readline)
    if (READLINE_INCLUDE_DIR AND READLINE_LIBRARY)
        set(USE_READLINE ON)
    else()
        message(STATUS "readline not found, building lua without line editing")
    endif()
endif()

if (NOT STATIC_BUILD)
    set(LIBLUA_BUILD_TYPE SHARED)
else()
    set(LIBLUA_BUILD_TYPE STATIC)
endif()

set(LIB_NAME lua54)
set(STATIC_LIB_NAME lua54_static)
# Main library
add_library(${LIB_NAME} ${LIBLUA_BUILD_TYPE}
        ${ALL_HEADERS}
        ${LUA_LIB_SRCS}
        ${LUA_CORE_SRCS}
        )
target_link_libraries(${LIB_NAME} ${EXTRA_LIBRARIES})

add_library(${STATIC_LIB_NAME} STATIC
        ${ALL_HEADERS}
        ${LUA_LIB_SRCS}
        ${LUA_CORE_SRCS}
        )
target_link_libraries(${STATIC_LIB_NAME} ${EXTRA_LIBRARIES})

# Lua executable
add_executable(lua lua.c)
target_link_libraries(lua ${LIB_NAME})

# Statically linked Lua executable. It exports the Lua API so that C modules can use it.
add_executable(lua_s lua.c)
target_link_libraries(lua_s ${STATIC_LIB_NAME})
set_target_properties(lua_s PROPERTIES ENABLE_EXPORTS ON)

if (USE_READLINE)
    foreach (EXE lua lua_s)
        target_compile_definitions(${EXE} PRIVATE LUA_USE_READLINE)
        target_include_directories(${EXE} PRIVATE ${READLINE_INCLUDE_DIR})
        target_link_libraries(${EXE} ${READLINE_LIBRARY})
    endforeach()
endif()

if (WIN32 AND NOT STATIC_BUILD)
    # enable DLL export, and import in the executable
    target_compile_definitions(${LIB_NAME} PRIVATE LUA_BUILD_AS_DLL)
    target_compile_definitions(lua PRIVATE LUA_BUILD_AS_DLL)
endif()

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
install(TARGETS ${LIB_NAME} lua lua_s
        RUNTIME DESTINATION bin
        ARCHIVE DESTINATION lib
        LIBRARY DESTINATION lib)
install(FILES ${LUA_SCRIPTS}
        DESTINATION bin)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/lua-config.cmake
        DESTINATION cmake)
