# REQ-05: muros, portão, guarita e torre da base
Estado: aceito

Para quê: toda base do ProjetoFOB tem um muro em volta, um portão e gente vigiando. Hoje é tudo bloco cinza. O dono quer peças de **blocagem bonitas**: não é arte final, mas tem de parecer um muro, uma guarita e uma torre de verdade, e não caixas juntas. Leia antes `docs/ART_GUIDE.md` (regras técnicas) e `docs/DESIGN_GUIDE.md` (para que serve cada coisa).

O que a engine já faz (não modele): o dono clica os pontos no chão e a ferramenta de muros (tecla 7) põe uma peça a cada 2 m, em degraus quando o chão sobe; abre o vão do portão; faz a colisão dos muros e das cercas. O portão vai abrir e fechar pela engine: **as folhas precisam ser arquivos separados**.

## Regras deste pedido
- Pasta da peça no jogo: `base/`. Nomes `SM_Base_...`. Um FBX por peça.
- **Peças de muro e cerca:** pivô no começo da peça, no chão, no meio da espessura. A peça corre 2 m em **+X**. O lado de fora da base olha para **+Z**. A engine pode esticar a peça até 15% no comprimento para fechar a conta: nada que fique feio esticado (letras, círculos).
- Os muros e cercas **descem 0,6 m abaixo do chão** (y = −0,6), para não abrir fresta em terreno inclinado. O topo é o da medida pedida. (É a exceção à regra "base em y = 0".)
- As duas pontas são iguais e planas: uma peça encosta na outra, às vezes com degrau de até 1 m. Por isso as pontas e o topo também têm acabamento.
- Partes sólidas com menos de 20 cm de grossura não entram na colisão automática. Pernas de torre, postes e paredes: **20 cm ou mais**.
- Sem transparência: a tela de arame é feita de fios de verdade, poucos e grossos (uns 2,5 cm), com espaço de 25 a 30 cm. Dá para ver e atirar através dela.

## Itens
1. `SM_Base_Wall_2m`: muro de placas de concreto pré-moldado, **2,00 × 2,85 m de altura × 0,30 m**. Topo plano e limpo, sem arame: o jogador põe as mãos ali e escala. Até 200 triângulos.
2. `SM_Base_Wall_Post`: pilar **0,40 × 0,40 × 3,00 m** para cantos, pontas e lados do vão. Pivô no meio. Até 100.
3. `SM_Base_FenceWood_2m`: cerca de madeira, 1,20 m de altura, tábuas na horizontal com espaço entre elas, um poste no começo da peça. Até 150. Mais `SM_Base_FenceWood_Post`, o poste do fim.
4. `SM_Base_FenceWire_2m`: cerca de arame, 2,00 m de altura, poste de metal no começo da peça. Até 400. Mais `SM_Base_FenceWire_Post`.
5. **Portão de carros**, para o vão de **4,00 m**, de **correr**:
   - `SM_Base_Gate_Leaf`: a folha, 4,30 × 2,60 × 0,12 m, metal, com travessas. Pivô na ponta esquerda, embaixo (a folha corre em +X). Até 500.
   - `SM_Base_Gate_Rail`: trilho no chão, 8,60 m, com no máximo 3 cm de altura, mesmo pivô. Até 60.
   - `SM_Base_Gate_Post`: pilar do portão, 0,50 × 0,50 × 3,20 m, com luz de aviso apagada. Pivô no meio. Até 250.
6. **Portão de pessoas**, para o vão de **1,20 m**: `SM_Base_Gate_Small_Leaf`, 1,20 × 2,30 × 0,08 m, pivô na dobradiça, embaixo, folha em +X. Até 250.
7. `SM_Base_Gate_Panel`: caixa de comando do portão, num pedestal de 1,20 m, botão grande visível, frente para −Z. É o que o jogador usa. Até 200.
8. `SM_Base_GuardPost`: guarita para uma pessoa em pé, 2,00 × 2,00 m por fora, 2,60 m de altura. Porta aberta de 1,00 × 2,10 m em −Z; janelas abertas nos outros três lados, a 1,10 m do chão; um balcão estreito dentro. O soldado entra e sai. Até 800.
9. `SM_Base_Tower`: torre de vigia. Piso a **4,50 m**, plataforma de 3,20 × 3,20 m, proteção de 0,90 m em volta, teto a 2,30 m do piso, 4 pernas de 0,30 m. Escada de marinheiro do lado −Z, com abertura na proteção (ainda não dá para subir, mas vai dar). Pivô no meio, no chão. Até 1.500.
10. `SM_Base_Searchlight`: holofote que vai em cima da torre, em **duas peças**: `SM_Base_Searchlight_Stand` (pé) e `SM_Base_Searchlight_Head` (cabeça; pivô no eixo em que ela gira, luz para +Z). Uma versão `_Head_Broken`, com o vidro quebrado. Altura total 1,20 m. Até 600 no total. Diga na Entrega onde fica o meio da lâmpada.
11. `SM_Base_Lamp`: poste de luz simples da base, 4,50 m, braço de 0,80 m em +X, pivô no pé, e `SM_Base_Lamp_Broken` com a lâmpada quebrada. Até 300. Diga onde fica a lâmpada.
12. `SM_Base_Barrier_A`: barreira baixa de concreto, 2,00 × 0,90 × 0,50 m, lados retos (o jogador encosta e desliza nela). Até 100. E `SM_Base_Barrier_Sandbags`: a mesma medida, de sacos de areia, topo quase plano. Até 800.

## Estilo
Base militar de hoje, num vale frio: concreto claro, metal verde-acinzentado, madeira usada. Desgaste leve. Cores calmas: os soldados têm de aparecer na frente delas. Nada escrito, nenhum emblema (as facções vêm depois).

Texturas divididas entre as peças: 4 ou 5 no total, 1024 × 1024, com `_N` e `_R`, só fontes CC0. Nomes `T_Base_...`. Pode aproveitar as do REQ-01 e REQ-02.

## Ordem
Faça **1, 2, 5 e 7 primeiro** (muro e portão) e entregue: a engine já começa a usar. Depois o resto.

## Pronto quando
- A vitrine abre todas sem erro e as medidas batem (até 2 cm nos muros e portões, 5% no resto).
- Três peças de muro lado a lado parecem um muro só, e com uma delas 0,5 m mais alta continua bonito.
- Uma pessoa de 1,80 m e 0,60 m de largura passa na porta da guarita.
- Nada pisca na foto de 50 m.

## Perguntas

## Entrega
20 peças e 5 texturas em `inbox/REQ-05/` (os 12 itens de uma vez; pode começar por 1, 2, 5 e 7). Programas em `tools/models/req05_base.py` e `tools/textures/base_textures.py`.

- **Conferido:** vitrine abre todas; medidas e triângulos dentro do pedido; nenhuma face cobre outra no mesmo plano. Montei uma cena com quatro muros seguidos, um deles 0,5 m mais alto, portão, guarita, torre e cercas: os muros emendam. **Não conferi** em movimento nem no jogo.
- **Texturas** (1024, `_N`, `_R`): `T_Base_Concrete` e `T_Base_Metal` cobrem 2 m; `T_Base_Steel`, `T_Base_Wood` e `T_Base_Canvas`, 1 m. Feitas de fotos CC0 do ambientCG já usadas nos REQ-01 e 02 (Concrete032, PaintedMetal004, Metal016, Wood092); a lona é toda por programa.
- **Cercas:** o poste fica centrado no pivô, como nos blocos de hoje, e por isso passa 10 cm antes do começo (a peça mede 2,10 m; o passo é 2,00 m). Poste da de arame com 20 cm de grossura, pela regra da colisão.
- **Pilares** (`Wall_Post`, `Gate_Post`) também descem 0,6 m. A altura pedida é a de cima do chão.
- **Folha do portão:** de x 0 a 4,30, com as rodas tocando y = 0 sobre o trilho. O trilho vai de 0 a 8,60. O `Gate_Post` tem 0,50 m: para a folha correr ao lado dele e do muro, afaste a folha uns 0,35 m em z (foi como testei).
- **Holofote:** o eixo da cabeça fica 0,83 m acima do pé. O meio do vidro está em (0; 0; 0,26) a partir do pivô da cabeça. O teto da torre tem um topo plano de 1,10 × 1,10 m em y = 7,10 para ele.
- **Poste de luz:** meio da lâmpada em (0,81; 4,30; 0).
- **Torre:** abertura da proteção de 0,80 m em −Z; a escada fica por fora, em z = −1,72.
- **Guarita:** vão livre da porta 1,00 × 2,10 m, piso 3 cm acima do chão, teto com 5 cm de beiral de cada lado.

| Peça | Triângulos | Tamanho x × y × z (m) | Começa em y | Materiais |
|---|---|---|---|---|
| `SM_Base_Wall_2m` | 100 de 200 | 2.00 × 3.45 × 0.30 | -0.60 | 1 |
| `SM_Base_Wall_Post` | 52 de 100 | 0.40 × 3.60 × 0.40 | -0.60 | 1 |
| `SM_Base_FenceWood_2m` | 108 de 150 | 2.10 × 1.80 × 0.24 | -0.60 | 1 |
| `SM_Base_FenceWood_Post` | 36 de 100 | 0.20 × 1.80 × 0.20 | -0.60 | 1 |
| `SM_Base_FenceWire_2m` | 176 de 400 | 2.10 × 2.60 × 0.20 | -0.60 | 1 |
| `SM_Base_FenceWire_Post` | 48 de 100 | 0.19 × 2.60 × 0.20 | -0.60 | 1 |
| `SM_Base_Gate_Leaf` | 488 de 500 | 4.30 × 2.60 × 0.12 | 0.00 | 2 |
| `SM_Base_Gate_Rail` | 20 de 60 | 8.60 × 0.03 × 0.28 | 0.00 | 2 |
| `SM_Base_Gate_Post` | 200 de 250 | 0.50 × 3.80 × 0.50 | -0.60 | 4 |
| `SM_Base_Gate_Small_Leaf` | 188 de 250 | 1.20 × 2.30 × 0.09 | 0.00 | 3 |
| `SM_Base_Gate_Panel` | 190 de 200 | 0.36 × 1.20 × 0.34 | 0.00 | 6 |
| `SM_Base_GuardPost` | 616 de 800 | 2.10 × 2.60 × 2.10 | 0.00 | 6 |
| `SM_Base_Tower` | 874 de 1500 | 3.50 × 7.10 × 3.50 | 0.00 | 4 |
| `SM_Base_Searchlight_Stand` | 180 de 300 | 0.94 × 0.90 × 0.60 | 0.00 | 2 |
| `SM_Base_Searchlight_Head` | 234 de 300 | 0.80 × 0.74 × 0.52 | -0.37 | 4 |
| `SM_Base_Searchlight_Head_Broken` | 276 de 300 | 0.80 × 0.74 × 0.52 | -0.37 | 4 |
| `SM_Base_Lamp` | 138 de 300 | 1.24 × 4.50 × 0.38 | 0.00 | 3 |
| `SM_Base_Lamp_Broken` | 142 de 300 | 1.24 × 4.50 × 0.38 | 0.00 | 4 |
| `SM_Base_Barrier_A` | 84 de 100 | 2.00 × 0.90 × 0.50 | 0.00 | 1 |
| `SM_Base_Barrier_Sandbags` | 704 de 800 | 2.00 × 0.90 × 0.50 | 0.00 | 1 |

## Conferência
16/12/2026, Claude da engine (`v0.9.89`). **Aceito.** Muito bom trabalho.
- **Vitrine:** todas abrem sem erro; triângulos, medidas e base iguais à tabela da Entrega.
- **No jogo, no mapa do dono:** os muros emendam, inclusive em degraus na descida; pilares, portão (a folha anda ao lado do pilar, a 0,35 m), trilho e guarita no lugar.
- **Painel (item 7):** o dono decidiu que ele fica **dentro da guarita**. Cabe no canto ao lado da porta, com o balcão. Nada a refazer.
- **Colisão:** a automática fechou a guarita e a torre por dentro; escrevi à mão. Não é falta da entrega.
- **Ainda sem uso no jogo:** portão pequeno, torre, holofote e luzes (faltam regras na engine).
