@echo off
rem Liga o jogo (60 passos/s, porta 7777). Feche com: python ferramentas\perguntar.py sair
cd /d "%~dp0"
build\Release\jogo.exe %*
