cmake_minimum_required(VERSION 3.25)
project(p3_imagem C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(RAIZ ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(BAIXADOS ${RAIZ}/.downloads)
if(NOT EXISTS ${BAIXADOS}/SDL3-3.4.18)
  message(FATAL_ERROR "Falta baixar as dependencias: python tools/download.py (na raiz do projeto)")
endif()

# SDL 3.4.18 (zlib), estatico. So video.cpp o inclui.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(${BAIXADOS}/SDL3-3.4.18/SDL3-3.4.18 ${CMAKE_BINARY_DIR}/sdl EXCLUDE_FROM_ALL)

# Placa simulada (lavapipe) e compilador de shaders.
if(WIN32)
  set(LAVAPIPE ${BAIXADOS}/mesa/x64/lvp_icd.x86_64.json)
  set(GLSLANG ${BAIXADOS}/glslang/bin/glslang.exe)
else()
  # O nome muda entre distribuicoes (lvp_icd.json, lvp_icd.x86_64.json): procura.
  file(GLOB LAVAPIPE /usr/share/vulkan/icd.d/lvp_icd*.json)
  if(NOT LAVAPIPE)
    message(FATAL_ERROR "Falta o lavapipe: sudo apt-get install mesa-vulkan-drivers")
  endif()
  list(GET LAVAPIPE 0 LAVAPIPE)
  set(GLSLANG ${BAIXADOS}/glslang/bin/glslang)
endif()

# Shaders GLSL -> SPIR-V na compilacao (e de novo pelo jogo, quando mudam com ele aberto).
set(SHADERS_BIN ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADERS_BIN})
foreach(s cena.vert cena.frag)
  add_custom_command(OUTPUT ${SHADERS_BIN}/${s}.spv
    COMMAND ${GLSLANG} -V ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${s} -o ${SHADERS_BIN}/${s}.spv
    DEPENDS shaders/${s} VERBATIM)
  list(APPEND SPV ${SHADERS_BIN}/${s}.spv)
endforeach()
add_custom_target(shaders ALL DEPENDS ${SPV})

add_library(nucleo STATIC src/modelo.cpp src/foto.cpp src/video.cpp)
target_include_directories(nucleo PUBLIC src ${RAIZ}/third_party/cgltf-1.15 ${RAIZ}/third_party/stb)
target_link_libraries(nucleo PUBLIC SDL3::SDL3-static)
target_compile_definitions(nucleo PUBLIC
  CLAI_PASTA_JOGO="${CMAKE_CURRENT_SOURCE_DIR}/jogo"
  CLAI_PASTA_FOTOS="${CMAKE_CURRENT_SOURCE_DIR}/fotos"
  CLAI_FOTOS_FALHAS="${CMAKE_BINARY_DIR}/fotos_falhas"
  CLAI_SHADERS="${CMAKE_CURRENT_SOURCE_DIR}/shaders"
  CLAI_SHADERS_BIN="${SHADERS_BIN}"
  CLAI_LAVAPIPE="${LAVAPIPE}"
  CLAI_GLSLANG="${GLSLANG}")
add_dependencies(nucleo shaders)

add_executable(jogo src/principal.cpp)
target_link_libraries(jogo PRIVATE nucleo)

add_executable(testes testes/testes.cpp)
target_link_libraries(testes PRIVATE nucleo)
