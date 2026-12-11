# REQ-04: janela quebrada (paredes externas)
Estado: aceito

Para quê: no jogo de infiltração (Fatia1), o jogador quebra o vidro de uma janela (com o cotovelo ou mergulhando por ela). A engine troca a peça inteira pela versão quebrada na hora em que o vidro quebra. Hoje o vidro faz parte da mesma malha da parede, então ele continua aparecendo inteiro depois de quebrado.

O que a engine já faz: a troca da peça, o barulho e a passagem do personagem pela abertura; a colisão é feita pela engine a partir do modelo (não mande colisão).

## Itens
1. `SM_Wall_Ext_Window_Concrete_Broken`: a mesma peça de `SM_Wall_Ext_Window_Concrete` (MEZ City Kit), mesmo tamanho (2,00 x 0,30 x 2,99 m), mesmo pivô, mesmos materiais, mesma abertura (x 0,5..1,5 m, altura 0,9..2,2 m). Muda só a janela: **sem o vidro no meio da abertura**, a moldura no lugar, e alguns cacos presos nas bordas da moldura (pontas de até uns 15 cm para dentro da abertura; o meio fica livre para passar uma pessoa). Mesmo limite de triângulos da original, mais no máximo 150 para os cacos.
2. As versões nos outros estilos de fachada, se for simples: `SM_Wall_Ext_Window_Broken` e `SM_Wall_Ext_Window_Plaster_Broken` (mesma regra). O jogo hoje usa só a de concreto: faça a 1 primeiro e entregue as outras se der.
3. Um `.txt` de cada peça no mesmo formato dos outros do kit (pode copiar o da original e trocar a linha da abertura: "Opening (window, broken, no glass)").

## Estilo
Igual à peça original: o vidro quebrado em cacos irregulares, da mesma cor do vidro de hoje.

## Pronto quando
- Os arquivos estão em `inbox/REQ-04/` com os nomes acima.
- O `asset_info` dá o mesmo tamanho da original (diferença até 1 cm) e a vitrine mostra a moldura sem o vidro no meio.
- Colocada no lugar da original, encaixa sem diferença nenhuma na parede.

## Perguntas

## Entrega
11/12/2026. Em `inbox/REQ-04/`: as 3 peças (itens 1 e 2) e um `.txt` de cada (item 3). Os originais usados (FBX e TXT de `Fatia1/assets/city`) estão em `inbox/REQ-04/fonte/`.

| Peça | Triângulos (original) | Cacos | Tamanho (asset_info) |
|---|---|---|---|
| SM_Wall_Ext_Window_Concrete_Broken | 190 (142) | 68 | 2,00 × 2,99 × 0,30, igual |
| SM_Wall_Ext_Window_Broken | 168 (132) | 56 | 2,00 × 3,00 × 0,30, igual |
| SM_Wall_Ext_Window_Plaster_Broken | 182 (132) | 70 | 2,00 × 2,99 × 0,30, igual |

- **Feitas a partir do FBX original**, sem remodelar: abro no Blender, tiro o vidro e ponho os cacos. Conferi as faces que ficaram com as da original, posição e mapa de textura: são idênticas. Mesmo pivô, mesmos 6 materiais, mesmas texturas (os FBX procuram `T_*.jpg`/`T_Props_Palette.png` ao lado, como os originais; não mandei texturas).
- **Cacos:** triângulos irregulares presos nas 4 bordas de dentro da moldura, pontas de 3 a 15 cm, com alguns trechos sem caco. Usam o mesmo material e a mesma cor do vidro original (a cor da paleta), nas duas faces, nas mesmas posições do vidro (y −0,04 e −0,02).
- **Diferente do pedido:** tirei também a **cruz da janela** (a barra do meio, em pé, e a deitada, a 1,73 m). A barra em pé vai do peitoril ao topo e deixaria dois vãos de 47 cm: uma pessoa não passaria. O pedido diz "o meio fica livre para passar uma pessoa"; a moldura de fora continua no lugar. Agora o vão livre é de 0,98 × 1,29 m, menos as pontas dos cacos.
- **Vitrine:** as 3 abrem sem erro, base em y = 0, meio da base no mesmo lugar da original; as fotos mostram a moldura sem vidro e sem a cruz, com os cacos nas bordas.
- **Licença:** são derivadas do MEZ City Kit (o mesmo das originais); vale a licença dele.
- **Programa:** `tools/models/req04_broken_windows.py` (comando na primeira linha). Ele faz qualquer janela do kit que tenha o vidro na paleta.

## Conferência
11/12/2026, aceito. Tamanhos iguais aos das originais (asset_info); vitrine e jogo mostram a moldura sem vidro, com cacos. Tirar a cruz foi certo: sem ela a passagem cabe. Colisão feita pela engine: sem o vidro, só caixinhas nos cacos. No Fatia1, quebrar a janela troca a peça na hora.
