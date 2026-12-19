# CLAIEngine. Standalone: builds the library and its tests.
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
set(THIRD_PARTY ${CLAI_RAIZ}/third_party)
if(NOT DEFINED DOWNLOADS)  # a collaborator's copy points at the main one (tools/worker.py): no links to delete by mistake
  set(DOWNLOADS ${CLAI_RAIZ}/.downloads)
endif()
if(NOT EXISTS ${DOWNLOADS}/SDL3-3.4.18 OR NOT EXISTS ${DOWNLOADS}/imgui-1.93.0-docking OR NOT EXISTS ${DOWNLOADS}/lucide-font-1.89.0)
  message(FATAL_ERROR "Falta baixar as dependencias: python ${CLAI_RAIZ}/tools/download.py")
endif()

# Jolt 5.6.0 (MIT), modo deterministico entre plataformas.
set(CROSS_PLATFORM_DETERMINISTIC ON CACHE BOOL "" FORCE)
foreach(op USE_STATIC_MSVC_RUNTIME_LIBRARY INTERPROCEDURAL_OPTIMIZATION GENERATE_DEBUG_SYMBOLS
           DEBUG_RENDERER_IN_DEBUG_AND_RELEASE PROFILER_IN_DEBUG_AND_RELEASE ENABLE_OBJECT_STREAM ENABLE_INSTALL
           JPH_USE_DX12 JPH_USE_VK JPH_USE_MTL)
  set(${op} OFF CACHE BOOL "" FORCE)
endforeach()
add_subdirectory(${THIRD_PARTY}/JoltPhysics-5.6.0/Build ${CMAKE_CURRENT_BINARY_DIR}/jolt)

# SDL 3.4.18 (zlib), estatico.
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
add_subdirectory(${DOWNLOADS}/SDL3-3.4.18/SDL3-3.4.18 ${CMAKE_CURRENT_BINARY_DIR}/sdl EXCLUDE_FROM_ALL)

# Lua 5.4 (MIT) compilado como C++, com semente fixa e ^ pela matematica propria.
set(SIM ${CMAKE_CURRENT_SOURCE_DIR}/src/simulation)
file(GLOB LUA_SOURCES ${THIRD_PARTY}/lua-5.4.9/src/*.c)
set_source_files_properties(${LUA_SOURCES} PROPERTIES LANGUAGE CXX)
add_library(claie_lua STATIC ${LUA_SOURCES} ${SIM}/detmath.cpp)
target_include_directories(claie_lua PUBLIC ${THIRD_PARTY}/lua-5.4.9/src ${SIM})
set(LUA_CONFIG ${SIM}/lua_config.h)
set_source_files_properties(${LUA_SOURCES} PROPERTIES COMPILE_OPTIONS
  $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${LUA_CONFIG},-include${LUA_CONFIG}>)

# Recast & Detour 1.6.0 (zlib): caminhos. qsort trocado por ordenacao estavel (determinismo).
set(RECAST ${THIRD_PARTY}/recastnavigation-1.6.0)
file(GLOB RECAST_SOURCES ${RECAST}/Recast/Source/*.cpp ${RECAST}/Detour/Source/*.cpp)
add_library(claie_recast STATIC ${RECAST_SOURCES})
target_include_directories(claie_recast PUBLIC ${RECAST}/Recast/Include ${RECAST}/Detour/Include)
set(RECAST_CONFIG ${SIM}/recast_config.h)
target_compile_options(claie_recast PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${RECAST_CONFIG},-include${RECAST_CONFIG}>)

# ozz-animation 0.17.0 (MIT): skeleton animation (playback, blending). Only the runtime, the offline
# builders (to build skeletons and animations from the FBX at load time) and base.
set(OZZ ${THIRD_PARTY}/ozz-animation-0.17.0)
file(GLOB_RECURSE OZZ_SOURCES ${OZZ}/src/base/*.cc ${OZZ}/src/animation/runtime/*.cc ${OZZ}/src/animation/offline/*.cc)
add_library(claie_ozz STATIC ${OZZ_SOURCES})
target_include_directories(claie_ozz PUBLIC ${OZZ}/include PRIVATE ${OZZ}/src)
if(MSVC)
  target_compile_options(claie_ozz PRIVATE /W0)
else()
  target_compile_options(claie_ozz PRIVATE -w)
endif()

# ufbx v0.24.0 (public domain or MIT): reads FBX files (models, skeletons, animations, textures).
set(UFBX ${THIRD_PARTY}/ufbx-0.24.0)
add_library(claie_ufbx STATIC ${UFBX}/ufbx.c)
target_include_directories(claie_ufbx PUBLIC ${UFBX})

# Placa simulada (fotos de teste) e compilador de shaders.
if(WIN32)
  set(LAVAPIPE ${DOWNLOADS}/mesa/x64/lvp_icd.x86_64.json)
  set(GLSLANG ${DOWNLOADS}/glslang/bin/glslang.exe)
else()
  file(GLOB LAVAPIPE /usr/share/vulkan/icd.d/lvp_icd*.json)
  if(NOT LAVAPIPE)
    message(FATAL_ERROR "Falta o lavapipe: sudo apt-get install mesa-vulkan-drivers")
  endif()
  list(GET LAVAPIPE 0 LAVAPIPE)
  set(GLSLANG ${DOWNLOADS}/glslang/bin/glslang)
endif()
set(SHADERS_BIN ${CMAKE_CURRENT_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${SHADERS_BIN})
foreach(s scene.vert scene.frag overlay.vert overlay.frag skinned.vert skinned.frag shadow.frag veil.vert veil.frag picture.frag post.vert post.frag)
  add_custom_command(OUTPUT ${SHADERS_BIN}/${s}.spv
    COMMAND ${GLSLANG} -V ${CMAKE_CURRENT_SOURCE_DIR}/shaders/${s} -o ${SHADERS_BIN}/${s}.spv
    DEPENDS shaders/${s} shaders/lighting.glsl shaders/relief.glsl shaders/wet.glsl shaders/smooth.glsl shaders/beam.glsl VERBATIM)
  list(APPEND SPV ${SHADERS_BIN}/${s}.spv)
endforeach()
add_custom_target(claie_shaders ALL DEPENDS ${SPV})

# Dear ImGui (MIT, baixado): paineis do editor. Fica numa biblioteca a parte; so src/editor o ve.
set(IMGUI ${DOWNLOADS}/imgui-1.93.0-docking/imgui-1.93.0-docking)
add_library(claie_imgui STATIC ${IMGUI}/imgui.cpp ${IMGUI}/imgui_draw.cpp ${IMGUI}/imgui_tables.cpp
  ${IMGUI}/imgui_widgets.cpp ${IMGUI}/backends/imgui_impl_sdl3.cpp ${IMGUI}/backends/imgui_impl_sdlgpu3.cpp)
target_include_directories(claie_imgui PUBLIC ${IMGUI} ${IMGUI}/backends)
target_link_libraries(claie_imgui PUBLIC SDL3::SDL3-static)
target_compile_features(claie_imgui PUBLIC cxx_std_20)

file(GLOB CLAIE_SOURCES CONFIGURE_DEPENDS src/simulation/*.cpp src/graphics/*.cpp src/audio/*.cpp src/app/*.cpp src/editor/*.cpp)
list(REMOVE_ITEM CLAIE_SOURCES ${SIM}/detmath.cpp)
add_library(claie STATIC ${CLAIE_SOURCES})
target_include_directories(claie PUBLIC src/simulation src/graphics src/audio src/app src/editor ${THIRD_PARTY}/stb ${THIRD_PARTY}/miniaudio-0.11.25 ${THIRD_PARTY}/cgltf-1.15)
target_link_libraries(claie PUBLIC claie_lua claie_recast claie_ozz claie_ufbx Jolt SDL3::SDL3-static)
target_link_libraries(claie PRIVATE claie_imgui)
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
  CLAI_FONT="${THIRD_PARTY}/fonts/atkinson-hyperlegible/AtkinsonHyperlegible-Regular.ttf"
  CLAI_ICON_FONT="${DOWNLOADS}/lucide-font-1.89.0/lucide-font/lucide.ttf")
add_dependencies(claie claie_shaders)

# For the game: no black console window behind it (Windows). Messages go to ultima_sessao.txt, errors to a box.
function(claie_no_console target)
  if(MSVC)
    target_link_options(${target} PRIVATE /SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup)
  endif()
endfunction()

# Testes da engine (so quando compilada sozinha).
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
  # asset_info: describes a model file in text (for Claude, who does not see the screen).
  add_executable(asset_info tools/asset_info.cpp)
  target_link_libraries(asset_info PRIVATE claie_ufbx)
  # crossing_fit: where a piece falls in a crossing's animation, from the skin itself (tools/clip_paths.py).
  add_executable(crossing_fit tools/crossing_fit.cpp)
  target_link_libraries(crossing_fit PRIVATE claie)
  # vitrine: photos without a window of road textures or a model, for the modeler (pedido ENG-01).
  add_executable(vitrine tools/vitrine.cpp)
  target_link_libraries(vitrine PRIVATE claie)
  file(GLOB TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)
  add_executable(tests ${TEST_SOURCES})
  target_link_libraries(tests PRIVATE claie claie_imgui)  # test_notebook: the real panel, without a window
  target_compile_definitions(tests PRIVATE
    CLAI_TEST_DATA="${CMAKE_CURRENT_SOURCE_DIR}/tests/data"
    CLAI_TEST_PHOTOS="${CMAKE_CURRENT_SOURCE_DIR}/tests/photos"
    CLAI_FAILED_PHOTOS="${CMAKE_CURRENT_BINARY_DIR}/failed_photos")
endif()
