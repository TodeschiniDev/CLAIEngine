# REQ-05: muros, portão, guarita e torre da base
Estado: aberto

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

## Conferência
