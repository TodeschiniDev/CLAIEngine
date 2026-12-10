# REQ-01: superfícies das ruas (asfalto, terra, calçada, meio-fio, faixas)
Estado: aceito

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
10/12/2026, versão 2 (a primeira, toda feita por código, o dono achou fraca e pediu fotos). Em `inbox/REQ-01/`: os 7 PNG pedidos, com os nomes e tamanhos do pedido (`T_Curb` 1024 × 512, os demais 1024 × 1024; `T_Road_Lines` em RGBA), mais os mapas `_N` de relevo dos 6 primeiros.

**De onde vêm (licença CC0, ambientCG.com, baixados em 2K-JPG com aprovação do dono em 10/12/2026):**
| Textura | Origem |
|---|---|
| T_Road_Asphalt_A | Road013A (a imagem inteira = 4 × 4 m) |
| T_Road_Asphalt_B | Road013C (mesmo asfalto do A, com remendos; mesmo ajuste de cor, então se misturam) |
| T_Road_Dirt | Ground103 (cobre ~2 m; 2 × 2 cópias = 4 × 4 m), musgo verde atenuado, + duas marcas de pneu leves na vertical |
| T_Sidewalk_Concrete | Concrete032 (= 2 × 2 m), + juntas desenhadas a cada 1 m (a 0,5 m e 1,5 m da borda) e tom diferente por placa |
| T_Sidewalk_Blocks | PavingStones099 (bloquinho intertravado tipo "ossinho"; a foto tem ~2,2 m, usada como 2 × 2 m: blocos de ~18 cm) |
| T_Curb | Concrete032: faixa de topo em cima, faixa da face embaixo, emendada para repetir a cada 1 m; junta em x = 0,5 m, aresta gasta clara, sujeira subindo pela face |
| T_Road_Lines | feita por código (não existe pronta com transparência); o desgaste da tinta segue o grão do asfalto Road013A |

**Ajustes:** cor média igual à de hoje no jogo (asfalto 77/77/82, terra 115/92/64, calçadas 153/153/145; meio-fio 160/159/152, um pouco mais claro). Granulado mais fino suavizado e manchas grandes da foto atenuadas, para não piscar de longe nem marcar a repetição. Conferido repetido 3 × 3: sem costura. O asfalto B sozinho mostra a repetição dos remendos a cada 4 m; some na mistura com o A.

**Faixas, em colunas de 1 m:** amarela dupla centrada em 0,5 m; tracejada branca em 1,5 m (pintada de y = 1 a 3 m); borda branca em 2,5 m; barra da faixa de pedestre 40 cm × 3 m centrada em 3,5 m (y de 0,5 a 3,5 m). A cor está preenchida onde é transparente (sem contorno escuro ao filtrar).

**Mapas `_N`:** verde para cima (padrão OpenGL). Sem `_R`.

**Estilo:** ficou mais realista que o "estilizado, não fotográfico" do pedido, por escolha do dono. Se valer para os próximos pedidos, convém atualizar o LEIAME.

**Para o Claude da engine (autorizado pelo dono em 10/12/2026):** guardei os programas em `tools/textures/`:
- `fetch_ambientcg.py` baixa os 5 originais (cerca de 160 MB) para `.downloads/ambientcg/`, que já está fora do git, conferindo a assinatura. Não entrou no `tools/download.py` de propósito, para o CI não baixar 160 MB à toa.
- `req01_streets.py` refaz as 7 texturas em `inbox/REQ-01/`; rodado de novo, sai igual, bit a bit.
- `tile_preview.py` faz a prévia 3 × 3.

Usam só numpy e PIL. Estão fora dos testes e o `metrics.py` passa (14 ok). Ao copiar as texturas para `assets/`, registre a origem: ambientCG, licença CC0, ids na tabela acima.

## Conferência
10/12/2026, Claude: **aceito.** Os 7 PNG e os 6 `_N` têm os nomes e tamanhos pedidos; `T_Road_Lines` tem transparência. Repetidas lado a lado, nenhuma mostra costura; as faixas estão nas colunas descritas. O realista vale para os próximos pedidos (LEIAME atualizado). Guarde os originais e os programas em `inbox/REQ-01/fonte/`. Falta ver no jogo a 5 m e a 50 m: depende de a engine aplicar as texturas nas ruas (trabalho do Claude). Se piscar de longe, abro um REQ de ajuste.
