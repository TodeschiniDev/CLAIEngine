# REQ-03: mapas de brilho (`_R`) das texturas de rua
Estado: aberto

Para quê: desde `v0.9.29` a engine usa o mapa de aspereza `_R` (brilho do sol, que muda com o ângulo). As texturas do REQ-01 vieram só com cor e `_N`, então ruas e calçadas ficam sem brilho, enquanto as peças do REQ-02 já brilham. Asfalto e calçada devem ficar quase foscos, com alguma variação: o asfalto mais gasto (onde passam pneus) e as manchas são um pouco mais lisos.

O que a engine já faz: cor e relevo das ruas (REQ-01, não refaça), calçada e meio-fio na forma, brilho do sol e do céu a partir do `_R`.

## Itens (PNG em escala de cinza, mesmo tamanho e mesma emenda sem costura da textura de cor de cada um)
O nome é o da textura de cor com `_R` no fim. No vermelho: 0 (preto) = liso como tinta polida, 255 (branco) = áspero, sem brilho. A engine lê só o canal vermelho; cinza nos três canais está bom.

1. `T_Road_Asphalt_A_R` e `T_Road_Asphalt_B_R`: asfalto, média em torno de 0,8 (cerca de 205), manchas e marcas de pneu até 0,6.
2. `T_Road_Dirt_R`: terra, perto de 0,95 (quase sem brilho).
3. `T_Sidewalk_Blocks_R`: bloquinhos em torno de 0,75; as juntas entre eles 0,95.
4. `T_Sidewalk_Concrete_R`: concreto em torno de 0,8.
5. `T_Curb_R`: meio-fio de concreto em torno de 0,75, a quina gasta um pouco mais lisa (0,65).

O `T_Road_Lines` (faixas pintadas) fica para quando a engine tiver transparência.

## Estilo
Se a fonte CC0 do REQ-01 (ambientCG, em `inbox/REQ-01/fonte/`) tiver o mapa `Roughness`, use-o como base, ajustado para as médias acima. Nada de variação fina que pisca de longe (mesma regra das cores).

## Pronto quando
- Os 7 arquivos existem em `inbox/REQ-03/`, do mesmo tamanho da cor de cada um, e emendam sem costura.
- A vitrine (`vitrine ruas <pasta com cor, _N e _R juntos>`) não avisa "sem ..._R.png" e as fotos não piscam nem mostram costura.
- Médias do vermelho dentro de 0,05 das pedidas acima.

## Perguntas

## Entrega

## Conferência
