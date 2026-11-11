cmake_minimum_required(VERSION 3.25)
project(p4_visualizador C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Determinismo: proibe o compilador de fundir contas de ponto flutuante (muda o resultado entre maquinas).
if(NOT MSVC)
  add_compile_options(-ffp-contract=off)
endif()
set(RAIZ ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(TERCEIROS ${RAIZ}/terceiros)
set(BAIXADOS ${RAIZ}/.baixados)
if(NOT EXISTS ${BAIXADOS}/SDL3-3.4.18)
  message(FATAL_ERROR "Falta baixar as dependencias: python ferramentas/baixar.py (na raiz do projeto)")
endif()

# Jolt 5.6.0 (MIT), modo deterministico entre plataformas (como no prototipo 2).
foreach(op CROSS_PLATFORM_DETERMINISTIC)
  set(${op} ON CACHE BOOL "" FORCE)
endforeach()
foreach(op USE_STATIC_MSVC_RUNTIME_LIBRARY INTERPROCEDURAL_OPTIMIZATION GENERATE_DEBUG_SYMBOLS
           DEBUG_RENDERER_IN_DEBUG_AND_RELEASE PROFILER_IN_DEBUG_AND_RELEASE ENABLE_OBJECT_STREAM ENABLE_INSTALL
           JPH_USE_DX12 JPH_USE_VK JPH_USE_MTL)
  set(${op} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory(${TERCEIROS}/JoltPhysics-5.6.0/Build ${CMAKE_BINARY_DIR}/jolt)

# SDL 3.4.18 (zlib), estatico (como no prototipo 3).
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(${BAIXADOS}/SDL3-3.4.18/SDL3-3.4.18 ${CMAKE_BINARY_DIR}/sdl EXCLUDE_FROM_ALL)

# Lua 5.4 (MIT) compilado como C++, com semente fixa e ^ pela matematica propria.
file(GLOB LUA_FONTES ${TERCEIROS}/lua-5.4.9/src/*.c)
set_source_files_properties(${LUA_FONTES} PROPERTIES LANGUAGE CXX)
add_library(lua STATIC ${LUA_FONTES} src/matematica.cpp)
target_include_directories(lua PUBLIC ${TERCEIROS}/lua-5.4.9/src src)
set(LUA_AJUSTE ${CMAKE_CURRENT_SOURCE_DIR}/src/lua_ajuste.h)
set_source_files_properties(${LUA_FONTES} PROPERTIES COMPILE_OPTIONS
  $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${LUA_AJUSTE},-include${LUA_AJUSTE}>)

# Placa simulada e compilador de shaders (como no prototipo 3).
if(WIN32)
  set(LAVAPIPE ${BAIXADOS}/mesa/x64/lvp_icd.x86_64.json)
  set(GLSLANG ${BAIXADOS}/glslang/bin/glslang.exe)
else()
  file(GLOB LAVAPIPE /usr/share/vulkan/icd.d/lvp_icd*.json)
  if(NOT LAVAPIPE)
    message(FATAL_ERROR "Falta o lavapipe: sudo apt-get install mesa-vulkan-drivers")
  endif()
  list(GET LAVAPIPE 0 LAVAPIPE)
  set(GLSLANG ${BAIXADOS}/glslang/bin/glslang)
endif()
set(SHADERS_BIN ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADERS_BIN})
foreach(s cena.vert cena.frag)
  add_custom_command(OUTPUT ${SHADERS_BIN}/${s}.spv
    COMMAND ${GLSLANG} -V ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${s} -o ${SHADERS_BIN}/${s}.spv
    DEPENDS shaders/${s} VERBATIM)
  list(APPEND SPV ${SHADERS_BIN}/${s}.spv)
endforeach()
add_custom_target(shaders ALL DEPENDS ${SPV})

add_library(nucleo STATIC src/fisica.cpp src/mundo.cpp src/script.cpp src/lua_matematica.cpp src/replay.cpp src/comandos.cpp
                          src/foto.cpp src/video.cpp src/cena.cpp src/conversa.cpp)
target_include_directories(nucleo PUBLIC src ${TERCEIROS}/stb)
target_link_libraries(nucleo PUBLIC lua Jolt SDL3::SDL3-static)
if(WIN32)
  target_link_libraries(nucleo PUBLIC ws2_32)
endif()
target_compile_definitions(nucleo PUBLIC
  CLAI_PASTA_JOGO="${CMAKE_CURRENT_SOURCE_DIR}/jogo"
  CLAI_PASTA_FOTOS="${CMAKE_CURRENT_SOURCE_DIR}/fotos"
  CLAI_PASTA_FOTOS_TIRADAS="${CMAKE_CURRENT_SOURCE_DIR}/fotos_tiradas"
  CLAI_FOTOS_FALHAS="${CMAKE_BINARY_DIR}/fotos_falhas"
  CLAI_SHADERS_BIN="${SHADERS_BIN}"
  CLAI_LAVAPIPE="${LAVAPIPE}")
add_dependencies(nucleo shaders)

add_executable(jogo src/principal.cpp)
target_link_libraries(jogo PRIVATE nucleo)

add_executable(testes testes/testes.cpp)
target_link_libraries(testes PRIVATE nucleo)
