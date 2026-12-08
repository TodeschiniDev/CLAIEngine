# Conversa com o jogo, registros e replay

Provado nos protótipos 1 e 2 (11/11/2026).

- Conversa: TCP só nesta máquina (127.0.0.1, porta 7777), uma linha de pergunta e uma de resposta, uma pergunta por conexão (`ferramentas/perguntar.py`). Comandos: `onde`, `objetos`, `passo`, `entrada`, `registros`, `pausar`, `continuar`, `salvar`, `restaurar`, `impressao`, `gravar_replay`, `replay`, `sair`. Erro de script pausa o jogo e explica. Custo: baixo.
- Impressão digital: um número que resume o mundo inteiro (inclui o estado do Jolt), para comparar partidas sem despejar o estado. Custo: baixo.
- Entradas dos jogadores (até 8) entram numa fila e valem no passo seguinte; só entradas + fase + semente decidem a partida. Era o caminho do multijogador (descartado em 07/12/2026); continua o caminho dos replays e dos robôs que jogam. Custo: alto.
- Toda partida é gravada desde o início. Replay em texto legível: versão, impressão da fase, entradas, marca (impressão do mundo) a cada 60 passos, fim. Ao reproduzir: "ok", "divergiu entre os passos X e Y" ou "a fase mudou". Restaurar uma foto corta a gravação naquele passo. Custo: médio.
- Uso pelo dono: viu algo estranho, `gravar_replay nome` e passa o nome ao Claude. Na engine: atalho no controle.
- Registros (log) em memória, últimas 1000 linhas com o número do passo; o Lua anota com `jogo.registrar`; consulta com `registros 5`. Não fazem parte do estado. Custo: baixo.
- Limites conhecidos: registros só em memória (somem se o jogo travar); na engine, entradas serão o estado do controle a cada passo, então o replay deve gravar só as mudanças.
