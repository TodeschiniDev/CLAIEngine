# Caminhos dos inimigos (navegação)

Decidida no papel em 11/11/2026. Entra no código quando o primeiro jogo tiver inimigos que andam.

- Recast & Detour 1.6 (zlib), padrão da indústria. Custo: médio.
- Ao contrário de animação e som, os caminhos mudam a partida: precisam ser determinísticos.
- O mapa de navegação (navmesh) é gerado por uma ferramenta na compilação e salvo como dado: todas as máquinas leem os mesmos bytes, em vez de cada uma gerar o seu.
- As consultas (achar caminho) rodam dentro do passo da simulação, num núcleo só, em ordem fixa, com o nosso sorteio com semente.
- Risco: o Detour não promete determinismo entre sistemas. Usa contas simples (raiz, arredondamento), que com `-ffp-contract=off` devem repetir, mas isso não está provado. Ao entrar: teste obrigatório Windows × Linux no GitHub, como no protótipo 2.
- Plano B se falhar: o fork "recastnavigation-deterministic" (usado pelo recastnavigation-rs) ou, para fases pequenas, A* próprio em grade com números inteiros.
- Descartado: cada máquina calcular caminhos à parte sem prova (o multijogador dessincronizaria).
