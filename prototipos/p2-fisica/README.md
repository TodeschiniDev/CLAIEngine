# Protótipo 2: física 3D e matemática própria (descartável)

Testa, sem imagem: física 3D com Jolt em modo determinístico, matemática própria (seno, exp, potência...) igual em qualquer sistema, a fronteira C++/Lua e quanto ela custa.

No Prompt de Comando (cmd), dentro desta pasta:
- Compilar e testar: `.\compilar.bat` (mostra "15 ok" ou só as falhas).
- Medir custo: `build\Release\testes.exe --medir`.
- Ligar o jogo: `.\jogar.bat`; perguntar em outro terminal: `python ferramentas\perguntar.py "onde pulador"`.

Fase em `jogo/fase.lua` (pilha de 45 caixas, 12 bolas, uma bola que pula). Nada fora de `src/fisica.cpp` vê o Jolt.

Entradas e replay (pela conversa): `entrada 1 pular`, `entrada 1 mover 1 0`, `registros 5`, `gravar_replay nome`, `replay nome`. Replays ficam em `jogo/replays/`.
