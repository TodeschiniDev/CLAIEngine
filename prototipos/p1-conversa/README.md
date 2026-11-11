# Protótipo 1: conversa com o jogo (descartável)

Testa o jeito de trabalhar, sem imagem: C++ + Lua trancado, determinismo, salvar/restaurar e perguntas ao jogo rodando.

No Prompt de Comando (cmd), dentro desta pasta:
- Compilar e testar: `.\compilar.bat` (mostra "15 ok" ou só as falhas).
- Ligar o jogo: `.\jogar.bat` (60 passos/s, porta 7777, só nesta máquina).
- Perguntar, em outro terminal: `python ferramentas\perguntar.py "onde bolinha"`. Comandos: `ajuda`.

No terminal do Claude (bash) há o equivalente `sh compilar.sh`.

Conteúdo do jogo em `jogo/` (fase e comportamentos em Lua). Código em `src/`, um assunto por arquivo.
