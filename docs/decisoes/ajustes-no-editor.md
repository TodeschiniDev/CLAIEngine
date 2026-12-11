# Ajustes do jogo no editor (11/12/2026, `v0.9.36`)

Pedido do dono: mudar ele mesmo os números que dão a sensação do jogo, organizados.

- **O jogo declara** cada número com `tunable { group, name, value, min, max, text }` (Fatia1: no topo de `behaviors.lua`, por grupos como "Jogador: movimento", "Soldados: percepção"). O comportamento lê com `game.tuning("NOME")` a cada passo, então a mudança vale na hora.
- **O editor** mostra o painel **Ajustes do jogo**: um controle deslizante por número, na faixa declarada, com o texto e o número do jogo na dica; amarelo = mudado pelo dono; botão para voltar um, e "Tudo como o jogo". Pela conversa: `edit tune NOME valor`, `edit tune_reset NOME`, `edit tune_reset_all`.
- **Atalho por Ctrl+clique** (dono, `v0.9.37`/`v0.9.38`: só quando o designer pede): Ctrl+clique num personagem no editor abre uma janela flutuante com o que ele faz agora (valor de texto `status`, que o jogo escreve; Fatia1: estado, percepção, se vê ou ouve o jogador) e os números dele (`tunable{ behavior = ... }`: Fatia1 põe os grupos "Soldados" no soldado, o resto no jogador); Ctrl+clique num ponto de patrulha mostra só o que é da patrulha (a espera). Vale para todos os soldados (escolha do dono: mais simples; um soldado diferente dos outros fica para quando fizer falta). Pela conversa: `edit inspect NOME [ponto]`.
- **O que o dono muda** vai para `game/tuning.lua` (dele, fora do git; já existia e entra na impressão da fase), só o que difere do jogo, com comentário. Números do arquivo que o jogo não declara ficam como estão.
- **Testes do jogo** chamam `reset_tuning`: sempre os números do jogo, os ajustes do dono não quebram os testes.
- Custo de voltar: baixo. Números de aparência dos arquétipos (velocidade das animações etc.) seguem no painel Arquétipos.
