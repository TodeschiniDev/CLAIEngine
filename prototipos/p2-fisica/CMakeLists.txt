cmake_minimum_required(VERSION 3.25)
project(p2_fisica C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Determinismo: proibe o compilador de fundir contas de ponto flutuante (muda o resultado entre maquinas).
if(NOT MSVC)
  add_compile_options(-ffp-contract=off)
endif()
set(TERCEIROS ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party)

# Jolt 5.6.0 (MIT), modo deterministico entre plataformas (desliga FMA, /fp:precise).
set(CROSS_PLATFORM_DETERMINISTIC ON CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(GENERATE_DEBUG_SYMBOLS OFF CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(ENABLE_OBJECT_STREAM OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
set(JPH_USE_DX12 OFF CACHE BOOL "" FORCE)
set(JPH_USE_VK OFF CACHE BOOL "" FORCE)
set(JPH_USE_MTL OFF CACHE BOOL "" FORCE)
add_subdirectory(${TERCEIROS}/JoltPhysics-5.6.0/Build ${CMAKE_BINARY_DIR}/jolt)

# Lua 5.4 (MIT) compilado como C++, com semente fixa e ^ pela matematica propria (lua_ajuste.h).
file(GLOB LUA_FONTES ${TERCEIROS}/lua-5.4.9/src/*.c)
set_source_files_properties(${LUA_FONTES} PROPERTIES LANGUAGE CXX)
add_library(lua STATIC ${LUA_FONTES} src/matematica.cpp)
target_include_directories(lua PUBLIC ${TERCEIROS}/lua-5.4.9/src src)
set(LUA_AJUSTE ${CMAKE_CURRENT_SOURCE_DIR}/src/lua_ajuste.h)
set_source_files_properties(${LUA_FONTES} PROPERTIES COMPILE_OPTIONS
  $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${LUA_AJUSTE},-include${LUA_AJUSTE}>)

add_library(nucleo STATIC src/fisica.cpp src/mundo.cpp src/script.cpp src/replay.cpp src/comandos.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC lua Jolt)
target_compile_definitions(nucleo PUBLIC CLAI_PASTA_JOGO="${CMAKE_CURRENT_SOURCE_DIR}/jogo")

add_executable(jogo src/servidor.cpp)
target_link_libraries(jogo PRIVATE nucleo)
if(WIN32)
  target_link_libraries(jogo PRIVATE ws2_32)
endif()

add_executable(testes testes/testes.cpp testes/testes_replay.cpp)
target_link_libraries(testes PRIVATE nucleo)
