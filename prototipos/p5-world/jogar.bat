@echo off
rem Abre o prototipo 5 (mundo aberto). WASD anda, Espaco pula, mouse gira a camera, roda aproxima, F3 medicoes, Esc pausa.
rem Com --robot, o robo atravessa a ilha sozinho.
cd /d "%~dp0"
build\Release\p5world.exe %*
