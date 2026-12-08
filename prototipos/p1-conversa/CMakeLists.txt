cmake_minimum_required(VERSION 3.25)
project(p1_conversa C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Determinismo: proibe o compilador de fundir contas de ponto flutuante (muda o resultado entre maquinas).
if(NOT MSVC)
  add_compile_options(-ffp-contract=off)
endif()

# Lua 5.4 (MIT). Semente do hash fixa: sem ela a ordem do pairs muda a cada execucao.
# Compilado como C++: erros do Lua viram excecoes e nao pulam destrutores do C++.
file(GLOB LUA_FONTES ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/lua-5.4.9/src/*.c)
set_source_files_properties(${LUA_FONTES} PROPERTIES LANGUAGE CXX)
add_library(lua STATIC ${LUA_FONTES})
target_include_directories(lua PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../../third_party/lua-5.4.9/src)
set(LUA_AJUSTE ${CMAKE_CURRENT_SOURCE_DIR}/src/lua_ajuste.h)
target_compile_options(lua PRIVATE $<IF:$<CXX_COMPILER_ID:MSVC>,/FI${LUA_AJUSTE},-include${LUA_AJUSTE}>)

add_library(nucleo STATIC src/mundo.cpp src/script.cpp src/comandos.cpp)
target_include_directories(nucleo PUBLIC src)
target_link_libraries(nucleo PUBLIC lua)
target_compile_definitions(nucleo PUBLIC CLAI_PASTA_JOGO="${CMAKE_CURRENT_SOURCE_DIR}/jogo")

add_executable(jogo src/servidor.cpp)
target_link_libraries(jogo PRIVATE nucleo)
if(WIN32)
  target_link_libraries(jogo PRIVATE ws2_32)
endif()

add_executable(testes testes/testes.cpp)
target_link_libraries(testes PRIVATE nucleo)
