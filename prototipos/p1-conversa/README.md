# Protótipo 1: conversa com o jogo (descartável)

Testa o jeito de trabalhar, sem imagem: C++ + Lua trancado, determinismo, salvar/restaurar e perguntas ao jogo rodando.

- Compilar e testar: `sh compilar.sh` (mostra "15 ok" ou só as falhas).
- Rodar o jogo: `./build/Release/jogo.exe` (60 passos/s, porta 7777, só nesta máquina).
- Perguntar: `python ferramentas/perguntar.py "onde bolinha"`. A lista de comandos aparece com `ajuda`.

Conteúdo do jogo em `jogo/` (fase e comportamentos em Lua). Código em `src/`, um assunto por arquivo.
