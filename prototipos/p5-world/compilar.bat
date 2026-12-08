@echo off
rem Baixa o que falta, compila e roda os testes do prototipo 5 (Prompt de Comando). Saida curta.
setlocal
cd /d "%~dp0"
set "CMAKE=C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
python ..\..\tools\download.py
if errorlevel 1 exit /b 1
if exist build\CMakeCache.txt goto compilar
"%CMAKE%" -S . -B build > build.log 2>&1
if errorlevel 1 goto erro_config
:compilar
"%CMAKE%" --build build --config Release --parallel > build.log 2>&1
if errorlevel 1 goto erro_build
build\Release\tests.exe
exit /b %errorlevel%
:erro_config
type build.log
exit /b 1
:erro_build
findstr /i "error" build.log
exit /b 1
