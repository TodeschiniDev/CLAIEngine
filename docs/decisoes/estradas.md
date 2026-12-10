# Estradas (editor)

Decidido com o dono em 09/12/2026: curva Bézier, alças automáticas que ele pode arrastar; pista agora, calçada e meio-fio depois. Feito na `v0.9.8`.

- **Marca:** pontos por onde a estrada passa, alça (só quando arrastada), largura e tipo (`street` rua, `highway` rodovia, `dirt` terra). Um arquivo por estrada em `game/roads/road_NNN.road` (texto; equipe: estradas diferentes, arquivos diferentes). Mover um ponto refaz a estrada inteira.
- **Curva:** Bézier entre pontos vizinhos; alça automática = 1/6 do caminho entre os vizinhos (curva suave, tipo Catmull-Rom). A linha do meio é guardada a cada metro.
- **Chão:** plano de lado (pista + 1 m de acostamento) na altura da estrada; no comprimento, o terreno suavizado (8 m para cada lado) com subida máxima de 8%; barranco até o chão natural (1,5 × a diferença, no máximo 12 m). É uma camada depois do pincel: mexer na estrada não estraga o que foi esculpido; esculpir embaixo dela refaz a estrada. Sem árvores e pedras na pista.
- **Ordem:** estradas feitas pela ordem do nome; cada uma assenta no chão como as anteriores deixaram (num cruzamento, a segunda acompanha a primeira).
- **Desenho:** faixa lisa 4 cm acima do chão, cor por tipo (sem textura ainda); a física é o próprio terreno, que já fica na altura da pista.
- **Editor:** "Estradas" no painel. Clique põe ponto no fim da estrada escolhida (ou começa uma), arrastar move ponto ou alça, Delete tira o ponto; a grade vale para os pontos.
- **Alças (`v0.9.12`, pedido do dono):** pontos (quadrados laranja) e alça do ponto escolhido (linha rosa, pontas redondas) desenhados por cima de tudo, como as setas; escolhidos pelos pixels da tela (12 px) e acendem antes do clique; clique quase em cima (até 26 px) não faz nada, para não criar ponto sem querer. Prévia azul da estrada (meio e beiradas) enquanto arrasta, e fraca antes de pôr o próximo ponto; nada aparece com o mouse sobre os painéis. Conversa: `edit tool road` / `edit tool pick`. Comandos `road_new`, `road_add`, `road_move`, `road_handle`, `road_erase`, `road_delete`, `road_set`, com desfazer.
- **Próximo (combinado em 09/12/2026):** nós de encontro (T e X), depois balão como tipo de nó; viaduto e ponte juntos como "estradas elevadas", mais tarde. Os nós formam a **rede de ruas** que a engine entende (daqui dá para ir ali): o dono quer que ela sirva a mapa e minimapa (interface) e ao trânsito e IA.
- **Depois:** calçada e meio-fio pela curva, faixas pintadas (decalques), textura de asfalto.
