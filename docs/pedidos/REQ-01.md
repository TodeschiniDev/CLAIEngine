# REQ-01: superfícies das ruas (asfalto, terra, calçada, meio-fio, faixas)
Estado: aberto

Para quê: as ruas do jogo estão lisas e de uma cor só, e parecem irreais. Este pedido traz o material delas. Os objetos de rua (postes, placas, bueiros) vêm num pedido seguinte, depois de decidido o estilo da cidade.

O que a engine já faz (não modele): a forma das ruas. O dono desenha a linha da rua no editor, e a engine faz a pista, as curvas, os cruzamentos com esquinas arredondadas (raio de 3 m), as rotatórias, a calçada (até 2,5 m de largura, 15 cm acima da pista) e o meio-fio. Ela vai **repetir** as texturas abaixo pela superfície, em metros do mundo: na pista, a imagem corre ao longo da rua; na calçada, também.

## Itens (texturas PNG de 1024 × 1024, emendando nos quatro lados)
1. `T_Road_Asphalt_A`: asfalto de rua da cidade, usado, cinza-escuro. Cobre **4 × 4 m**.
2. `T_Road_Asphalt_B`: o mesmo asfalto, mais gasto: remendos, rachaduras, manchas de óleo. Cobre 4 × 4 m e emenda com o A (a engine mistura os dois para não repetir).
3. `T_Road_Dirt`: estrada de terra batida, com marcas de pneu leves no sentido da rua (vertical na imagem). Cobre 4 × 4 m.
4. `T_Sidewalk_Concrete`: calçada de placas de concreto de 1 × 1 m, com juntas. Cobre **2 × 2 m**.
5. `T_Sidewalk_Blocks`: calçada de bloquinhos intertravados. Cobre 2 × 2 m. A cidade vai escolher entre o 4 e o 5.
6. `T_Curb`: a face e o topo do meio-fio, de concreto ou pedra, com junta a cada 1 m. A imagem cobre **1 m de comprimento** (horizontal) × **0,3 m** (vertical: 15 cm de face em pé embaixo e 15 cm de topo em cima, numa imagem de 1024 × 512 px).
7. `T_Road_Lines`: faixas pintadas, com **transparência** (fundo transparente), com desgaste e falhas na tinta. Imagem de 1024 × 1024 cobrindo 4 × 4 m, em colunas:
   - linha amarela dupla contínua (duas de 10 cm, 10 cm entre elas);
   - linha branca tracejada (10 cm de largura, 2 m pintado e 2 m vazio);
   - linha branca contínua de borda (10 cm);
   - faixa de pedestre: uma barra branca de 40 cm × 3 m (a engine repete a barra lado a lado).

Mapas `_N` e `_R` de cada um são opcionais (ver o LEIAME).

## Estilo
Cidade contemporânea comum, sem país definido ainda. Estilizado e não fotográfico: manchas e rachaduras grandes e legíveis, nada de granulado fino. A cor média de cada textura deve ficar perto da cor de hoje no jogo, para o mundo não mudar de tom: asfalto cinza-escuro levemente azulado, calçada cinza-claro, terra marrom.

## Pronto quando
- Os 7 PNG existem com os nomes e tamanhos acima. O 7 tem transparência.
- O Claude repete cada textura 3 × 3 numa imagem, e não aparece costura nem um padrão que salte aos olhos.
- Vistos no jogo a 5 m e a 50 m, não piscam nem viram ruído.

## Perguntas

## Entrega

## Conferência
