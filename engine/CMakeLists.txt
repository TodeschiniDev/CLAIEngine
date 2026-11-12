# CLAIEngine. Sozinha: compila a biblioteca e os testes dela.
# Dentro de um jogo: add_subdirectory(motor/engine) e target_link_libraries(jogo PRIVATE claie).
cmake_minimum_required(VERSION 3.25)
project(claiengine C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Determinismo: proibe o compilador de fundir contas de ponto flutuante (muda o resultado entre maquinas).
if(NOT MSVC)
  add_compile_options(-ffp-contract=off)
endif()
# Codigo-fonte em UTF-8 (textos com acento, como "Óleo"), tambem no MSVC.
if(MSVC)
  add_compile_options(/utf-8)
endif()
set(CLAI_RAIZ ${CMAKE_CURRENT_SOURCE_DIR}/..)
set(TERCEIROS ${CLAI_RAIZ}/terceiros)
set(BAIXADOS ${CLAI_RAIZ}/.baixados)
if(NOT EXISTS ${BAIXADOS}/SDL3-3.4.18)
  message(FATAL_ERROR "Falta baixar as dependencias: python ${CLAI_RAIZ}/ferramentas/baixar.py")
endif()

# Jolt 5.6.0 (MIT), modo deterministico entre plataformas.
set(CROSS_PLATFORM_DETERMINISTIC ON CACHE BOOL "" FORCE)
foreach(op USE_STATIC_MSVC_RUNTIME_LIBRARY INTERPROCEDURAL_OPTIMIZATION GENERATE_DEBUG_SYMBOLS
           DEBUG_RENDERER_IN_DEBUG_AND_RELEASE PROFILER_IN_DEBUG_AND_RELEASE ENABLE_OBJECT_STREAM ENABLE_INSTALL
           JPH_USE_DX12 JPH_USE_VK JPH_USE_MTL)
  set(${op} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory(${TERCEIROS}/JoltPhysics-5.6.0/Build ${CMAKE_CURRENT_BINARY_DIR}/jolt)

# SDL 3.4.18 (zlib), estatico.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(${BAIXADOS}/SDL3-3.4.18/SDL3-3.4.18 ${CMAKE_CURRENT_BINARY_DIR}/sdl EXCLUDE_FROM_ALL)

# Lua 5.4 (MIT) compilado como C++, com semente fixa e ^ pela matematica propria.
set(SIM ${CMAKE_CURRENT_SOURCE_DIR}/src/simulacao)
file(GLOB LUA_FONTES ${TERCEIROS}/lua-5.4.9/src/*.c)
set_source_files_properties(${LUA_FONTES} PROPERTIES LANGUAGE CXX)
add_library(claie_lua STATIC ${LUA_FONTES} ${SIM}/matematica.cpp)
target_include_directories(claie_lua PUBLIC ${TERCEIROS}/lua-5.4.9/src ${SIM})
set(LUA_AJUSTE ${SIM}/lua_ajuste.h)
set_source_files_properties(${LUA_FONTES} PROPERTIES COMPILE_OPTIONS
  $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${LUA_AJUSTE},-include${LUA_AJUSTE}>)

# Recast & Detour 1.6.0 (zlib): caminhos. qsort trocado por ordenacao estavel (determinismo).
set(RECAST ${TERCEIROS}/recastnavigation-1.6.0)
file(GLOB RECAST_FONTES ${RECAST}/Recast/Source/*.cpp ${RECAST}/Detour/Source/*.cpp)
add_library(claie_recast STATIC ${RECAST_FONTES})
target_include_directories(claie_recast PUBLIC ${RECAST}/Recast/Include ${RECAST}/Detour/Include)
set(RECAST_AJUSTE ${SIM}/recast_ajuste.h)
target_compile_options(claie_recast PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${RECAST_AJUSTE},-include${RECAST_AJUSTE}>)

# Placa simulada (fotos de teste) e compilador de shaders.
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
set(SHADERS_BIN ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADERS_BIN})
foreach(s cena.vert cena.frag tela.vert tela.frag)
  add_custom_command(OUTPUT ${SHADERS_BIN}/${s}.spv
    COMMAND ${GLSLANG} -V ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${s} -o ${SHADERS_BIN}/${s}.spv
    DEPENDS shaders/${s} VERBATIM)
  list(APPEND SPV ${SHADERS_BIN}/${s}.spv)
endforeach()
add_custom_target(claie_shaders ALL DEPENDS ${SPV})

file(GLOB CLAIE_FONTES CONFIGURE_DEPENDS src/simulacao/*.cpp src/imagem/*.cpp src/som/*.cpp src/aplicacao/*.cpp)
list(REMOVE_ITEM CLAIE_FONTES ${SIM}/matematica.cpp)
add_library(claie STATIC ${CLAIE_FONTES})
target_include_directories(claie PUBLIC src/simulacao src/imagem src/som src/aplicacao ${TERCEIROS}/stb ${TERCEIROS}/miniaudio-0.11.25)
target_link_libraries(claie PUBLIC claie_lua claie_recast Jolt SDL3::SDL3-static)
# Passa adiante para quem usa a engine (o jogo): C++20 e nada de fundir contas (determinismo).
target_compile_features(claie PUBLIC cxx_std_20)
if(NOT MSVC)
  target_compile_options(claie PUBLIC -ffp-contract=off)
else()
  target_compile_options(claie PUBLIC /utf-8)
endif()
if(WIN32)
  target_link_libraries(claie PUBLIC ws2_32)
endif()
# miniaudio no Linux: abre o sistema de som em tempo de execucao (dlopen) e usa linhas de execucao.
find_package(Threads REQUIRED)
target_link_libraries(claie PUBLIC Threads::Threads ${CMAKE_DL_LIBS})
if(NOT WIN32)
  target_link_libraries(claie PUBLIC m)
endif()
target_compile_definitions(claie PUBLIC CLAI_SHADERS_BIN="${SHADERS_BIN}" CLAI_LAVAPIPE="${LAVAPIPE}"
  CLAI_FONTE="${TERCEIROS}/fontes/atkinson-hyperlegible/AtkinsonHyperlegible-Regular.ttf")
add_dependencies(claie claie_shaders)

# Testes da engine (so quando compilada sozinha).
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  file(GLOB TESTES_FONTES CONFIGURE_DEPENDS testes/*.cpp)
  add_executable(testes ${TESTES_FONTES})
  target_link_libraries(testes PRIVATE claie)
  target_compile_definitions(testes PRIVATE
    CLAI_TESTES_DADOS="${CMAKE_CURRENT_SOURCE_DIR}/testes/dados"
    CLAI_TESTES_FOTOS="${CMAKE_CURRENT_SOURCE_DIR}/testes/fotos"
    CLAI_FOTOS_FALHAS="${CMAKE_CURRENT_BINARY_DIR}/fotos_falhas")
endif()
