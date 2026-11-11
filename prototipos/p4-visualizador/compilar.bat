@echo off
rem Compila e roda os testes (Prompt de Comando). Saida curta: so erros e o resultado.
setlocal
cd /d "%~dp0"
set "CMAKE=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
if exist build goto compilar
"%CMAKE%" -S . -B build > build.log 2>&1
if errorlevel 1 goto erro_config
:compilar
"%CMAKE%" --build build --config Release > build.log 2>&1
if errorlevel 1 goto erro_build
build\Release\testes.exe
exit /b %errorlevel%
:erro_config
type build.log
exit /b 1
:erro_build
findstr /i "error" build.log
exit /b 1
