# Ajustes do jogo no editor (11/12/2026, `v0.9.36`)

Pedido do dono: mudar ele mesmo os números que dão a sensação do jogo, organizados.

- **O jogo declara** cada número com `tunable { group, name, value, min, max, text }` (Fatia1: no topo de `behaviors.lua`, por grupos como "Jogador: movimento", "Soldados: percepção"). O comportamento lê com `game.tuning("NOME")` a cada passo, então a mudança vale na hora.
- **O editor** mostra o painel **Ajustes do jogo**: um controle deslizante por número, na faixa declarada, com o texto e o número do jogo na dica; amarelo = mudado pelo dono; botão para voltar um, e "Tudo como o jogo". Pela conversa: `edit tune NOME valor`, `edit tune_reset NOME`, `edit tune_reset_all`.
- **Atalho por clique** (dono, `v0.9.37`): clicar num personagem no editor (ou num ponto de patrulha) abre uma janela flutuante com os números dele (`tunable{ behavior = ... }`: Fatia1 põe os grupos "Soldados" no soldado, o resto no jogador); no ponto, também a espera. Vale para todos os soldados (escolha do dono: mais simples; um soldado diferente dos outros fica para quando fizer falta). Pela conversa: `edit inspect NOME [ponto]`.
- **O que o dono muda** vai para `game/tuning.lua` (dele, fora do git; já existia e entra na impressão da fase), só o que difere do jogo, com comentário. Números do arquivo que o jogo não declara ficam como estão.
- **Testes do jogo** chamam `reset_tuning`: sempre os números do jogo, os ajustes do dono não quebram os testes.
- Custo de voltar: baixo. Números de aparência dos arquétipos (velocidade das animações etc.) seguem no painel Arquétipos.
