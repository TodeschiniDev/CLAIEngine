# REQ-06: kit de montar os prédios da base
Estado: aceito

Para quê: os seis prédios da base (Comando, Dormitório, Estufa, Gerador, Mina, Depósito) são montados com **as mesmas peças**, e não um modelo para cada um. O Claude da engine monta os prédios com este kit, no lugar dos blocos. É blocagem bonita, não arte final. Faça depois do REQ-05. Leia antes `docs/ART_GUIDE.md` e `docs/DESIGN_GUIDE.md`.

O visual é o do **nível 2: pré-fabricado**, painéis de metal sobre base de concreto. Os visuais de barraca e contêiner (nível 1) e de concreto (nível 3) serão outros kits, com **as mesmas medidas e os mesmos nomes de peça**, trocando só o começo do nome. Por isso as medidas importam mais que o detalhe.

## Regras deste pedido
- Pasta no jogo: `prefab/`. Nomes `SM_Prefab_...`.
- Grade de 2 m, andar de **3,00 m**, giros de 90°.
- **Parede:** pivô no começo, no chão, no meio da espessura. Corre em **+X**; o lado de fora olha para **+Z**. Espessura externa **0,30 m** (de z −0,15 a +0,15), interna **0,20 m**. Não faça mais fina: o que tem menos de 20 cm pode ficar sem colisão.
- **Dentro e fora têm materiais diferentes** em toda parede externa: o dono se perde quando as cores são iguais. Fora: painel verde-acinzentado. Dentro: painel claro, liso.
- **Aberturas são buracos de verdade** na malha, com o miolo acabado. As medidas são fixas, porque as animações foram feitas para elas.
- Piso e teto: pivô no canto, a peça vai para +X e +Z.

## Itens
| Peça | Medida (x × y × z, m) | O que é | Triângulos até |
|---|---|---|---|
| 1. `SM_Prefab_Wall` | 2 × 3 × 0,30 | parede externa lisa | 100 |
| 2. `SM_Prefab_Wall_OpenWindow` | 2 × 3 × 0,30 | buraco de **1,00 m** de largura no meio, de **0,90 a 2,20 m** de altura, sem vidro e sem barras | 200 |
| 3. `SM_Prefab_Wall_Window` e `SM_Prefab_Wall_Window_Broken` | iguais | o mesmo buraco com vidro (painel sólido cinza-azulado); na quebrada, só cacos de até 10 cm nas bordas | 250 |
| 4. `SM_Prefab_Wall_Door` | 2 × 3 × 0,30 | buraco de **1,40 × 2,30 m** no meio, sem folha e sem degrau | 200 |
| 5. `SM_Prefab_Door_Leaf` | 1,40 × 2,30 × 0,08 | folha da porta, pivô na dobradiça (folha em +X) | 200 |
| 6. `SM_Prefab_Wall_Half` | 1 × 3 × 0,30 | meia parede, para fechar a conta | 80 |
| 7. `SM_Prefab_Wall_Top_1m` e `_Top_2m` | 2 × 1 × 0,30 e 2 × 2 × 0,30 | vão por cima das outras, para prédios altos (Depósito 4 m, Mina 5 m) | 60 |
| 8. `SM_Prefab_Wall_Wide` | 6 × 5 × 0,30 | parede com a entrada larga, buraco de **5,00 × 3,80 m** | 300 |
| 9. `SM_Prefab_Wall_Dock` | 4 × 4 × 0,30 | parede com porta de carga, buraco de **3,40 × 3,20 m** | 300 |
| 10. `SM_Prefab_Wall_Low` | 2 × 0,90 × 0,30 | mureta da Estufa; o jogador pula por cima | 60 |
| 11. `SM_Prefab_Frame` | 2 × 3 × 0,20 | armação de metal da Estufa, aberta, com colunas finas só nas pontas; vai por cima da mureta, sem barra no meio | 200 |
| 12. `SM_Prefab_Corner` | 0,34 × 3 × 0,34 | coluna de canto, cobre o encontro de duas paredes; pivô no meio. Também `_1m` e `_2m` | 60 |
| 13. `SM_Prefab_Inner` e `SM_Prefab_Inner_Door` | 2 × 3 × 0,20 | parede interna, dos dois lados iguais; a porta com o buraco do item 4. Também `SM_Prefab_Inner_Half` (1 m) | 120 |
| 14. `SM_Prefab_Floor` | 2 × 0,20 × 2 | piso; o topo fica em y = 0 e ele desce | 30 |
| 15. `SM_Prefab_Foundation` | 2 × 1 × 0,40 | base de concreto por fora, do piso para baixo (topo em y = 0), para terreno inclinado; corre em +X | 40 |
| 16. `SM_Prefab_Roof` | 2 × 0,20 × 2 | teto plano; embaixo é o forro de dentro, claro | 40 |
| 17. `SM_Prefab_Roof_Glass` | 2 × 0,10 × 2 | teto da Estufa, painel claro com nervuras | 60 |
| 18. `SM_Prefab_Roof_Edge` | 2 × 0,40 × 0,30 | acabamento da beira do teto; corre em +X, fora em +Z. Também `_Corner` | 60 |
| 19. `SM_Prefab_Step` | 2 × 0,20 × 0,60 | degrau para as portas | 20 |

## Estilo
Pré-fabricado de hoje, usado por gente organizada: painel com juntas, parafusos na textura e não na malha, base de concreto, desgaste leve nas bordas de baixo. Nada escrito. A base é vista de cima, do morro: o teto merece cuidado.

Texturas: no máximo 5, de 1024 × 1024, com `_N` e `_R`, CC0. As peças vizinhas emendam sem degrau na textura: uma parede de 10 m não pode parecer 5 quadrados.

## Pronto quando
- Medidas batem com até 1 cm de diferença e a vitrine abre tudo sem erro.
- **Prova:** monte, no Blender, uma casinha de 6 × 4 m com paredes, cantos, uma porta, uma janela aberta, piso, teto e beira. Sem fresta, sem faces piscando uma sobre a outra. Mande o .blend em `fonte/` e duas fotos, de fora e de cima.

## Perguntas

## Entrega
27 peças (os 19 itens e uma a mais) e 5 texturas em `inbox/REQ-06/`. Programas: `tools/models/req06_prefab.py`, `req06_house.py` e `tools/textures/prefab_textures.py`.

- **Prova:** casinha de 6 × 4 m feita só com o kit: `fonte/casinha_6x4.blend` e as fotos `casinha_fora.png`, `casinha_de_cima.png` e `casinha_dentro.png`. O programa da casinha também procura faces de peças diferentes no mesmo plano: as únicas à vista ficam 1 m abaixo do piso, enterradas. Repeti com um depósito de 4 m (paredes internas e porta de carga), uma mina de 5 m (entrada larga) e uma estufa: mesmo resultado. **Não conferi** dentro do jogo.
- **Como montar** (parede de frente, sem giro): tudo no mesmo pivô da parede. `Foundation` em y = 0; `Roof` e `Roof_Edge` em y = altura da parede; `Floor` e `Roof` cobrem o retângulo entre os eixos das paredes. Nos cantos: `Corner`, `Foundation_Corner` e `Roof_Edge_Corner` com o pivô no encontro dos eixos e o mesmo giro da parede que **termina** ali (em +X).
- **Peça a mais:** `SM_Prefab_Foundation_Corner`. Sem ela ficava um buraco de 25 × 25 cm no canto da base. Só serve para cantos para fora (prédio retangular).
- `Foundation`: vai de z −0,15 a +0,25 (aparece 10 cm para fora da parede); a metade de dentro é 2 cm mais baixa, para não piscar com o piso na porta.
- `Roof_Edge`: desce 6 cm por fora, sobre a emenda com a parede; de y −0,06 a 0,34 e de z −0,12 a 0,18. O canto é 1,5 cm mais alto.
- `Frame`: mesmo pivô da mureta (y = 0), com 3 m no total; a mureta esconde o pé das colunas. Se a ideia era apoiar em cima (3,90 m), também funciona.
- `Step`: base em y = 0, degrau de z 0 a 0,60. Encoste em z = +0,25 da linha da parede.
- `Door_Leaf`: verde de um lado, clara do outro (lado de fora em +Z). Tem a medida exata do vão, sem folga.
- **Texturas** (1024, `_N`, `_R`): `T_Prefab_Panel` e `T_Prefab_Inner` cobrem 2 × 3 m (um andar, com sujeira e rodapé só embaixo); acima de 3 m a imagem recomeça sem rodapé. `T_Prefab_Concrete`, `_Roof` e `_Metal` cobrem 2 m. Fontes: fotos CC0 do ambientCG (Concrete032, PaintedMetal004); o resto é por programa.
- As juntas dos painéis caem a cada 1 m, inclusive entre as peças: a parede comprida tem ritmo único.

| Peça | Triângulos | Tamanho x × y × z (m) | Começa em y | Materiais |
|---|---|---|---|---|
| `SM_Prefab_Wall` | 12 de 100 | 2.00 × 3.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_OpenWindow` | 144 de 200 | 2.00 × 3.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Door` | 92 de 200 | 2.00 × 3.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Half` | 12 de 80 | 1.00 × 3.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Top_1m` | 12 de 60 | 2.00 × 1.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Top_2m` | 12 de 60 | 2.00 × 2.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Wide` | 116 de 300 | 6.00 × 5.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Dock` | 116 de 300 | 4.00 × 4.00 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Wall_Window` | 172 de 250 | 2.00 × 3.00 × 0.30 | 0.00 | 4 |
| `SM_Prefab_Wall_Window_Broken` | 187 de 250 | 2.00 × 3.00 × 0.30 | 0.00 | 4 |
| `SM_Prefab_Door_Leaf` | 104 de 200 | 1.40 × 2.30 × 0.08 | 0.00 | 4 |
| `SM_Prefab_Wall_Low` | 22 de 60 | 2.00 × 0.90 × 0.30 | 0.00 | 3 |
| `SM_Prefab_Frame` | 44 de 200 | 2.00 × 3.00 × 0.20 | 0.00 | 1 |
| `SM_Prefab_Corner` | 28 de 60 | 0.34 × 3.00 × 0.34 | 0.00 | 1 |
| `SM_Prefab_Corner_1m` | 28 de 60 | 0.34 × 1.00 × 0.34 | 0.00 | 1 |
| `SM_Prefab_Corner_2m` | 28 de 60 | 0.34 × 2.00 × 0.34 | 0.00 | 1 |
| `SM_Prefab_Inner` | 12 de 120 | 2.00 × 3.00 × 0.20 | 0.00 | 1 |
| `SM_Prefab_Inner_Door` | 92 de 120 | 2.00 × 3.00 × 0.20 | 0.00 | 2 |
| `SM_Prefab_Inner_Half` | 12 de 120 | 1.00 × 3.00 × 0.20 | 0.00 | 1 |
| `SM_Prefab_Floor` | 12 de 30 | 2.00 × 0.20 × 2.00 | -0.20 | 1 |
| `SM_Prefab_Foundation` | 24 de 40 | 2.00 × 1.00 × 0.40 | -1.00 | 1 |
| `SM_Prefab_Foundation_Corner` | 22 de 40 | 0.25 × 1.00 × 0.25 | -1.00 | 1 |
| `SM_Prefab_Roof` | 32 de 40 | 2.00 × 0.20 × 2.00 | 0.00 | 2 |
| `SM_Prefab_Roof_Glass` | 52 de 60 | 2.00 × 0.10 × 2.00 | 0.00 | 2 |
| `SM_Prefab_Roof_Edge` | 24 de 60 | 2.00 × 0.40 × 0.30 | -0.06 | 1 |
| `SM_Prefab_Roof_Edge_Corner` | 56 de 60 | 0.33 × 0.42 × 0.33 | -0.06 | 1 |
| `SM_Prefab_Step` | 16 de 20 | 2.00 × 0.20 × 0.60 | 0.00 | 1 |

## Conferência
16/12/2026, Claude da engine (`v0.9.89`). **Aceito.**
- **Vitrine:** todas abrem sem erro; triângulos, medidas e base iguais à tabela da Entrega.
- **Colisão:** a automática acertou todas as paredes, portas e janelas (uma a cinco caixas por peça). As medidas exatas fizeram diferença.
- A casinha de prova foi uma ótima ideia; a regra de montagem da Entrega é a que vou seguir para os seis prédios.
- **Falta, do meu lado:** montar os prédios no jogo. Se aparecer fresta, abro um pedido.
