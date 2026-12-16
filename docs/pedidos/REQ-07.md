# REQ-07: o que vai dentro e em cima de cada prédio
Estado: em andamento

Para quê: com o kit do REQ-06, todos os prédios são parecidos. Estas peças dizem qual é qual: de longe, pelo que tem em cima; de perto, pelo que tem dentro. Os interiores são simples: só o que serve para o jogador **se esconder, se orientar e achar o que veio buscar**. Nada de enfeite. Faça depois do REQ-06. Leia antes `docs/DESIGN_GUIDE.md`, seções 4 a 6.

## Regras deste pedido
- Pasta no jogo: `base/`. Nomes `SM_Base_...`. Pivô no meio da base, no chão. Frente para −Z.
- **Esconderijo agachado:** de 0,90 a 1,20 m de altura, pelo menos 1 m de largura, lados retos. **Em pé:** mais de 1,80 m. Evite de 1,20 a 1,80 m, porque confunde. As peças com (E) são esconderijos.
- A engine faz a colisão com até 16 caixas por peça. Formas simples e cheias.
- O que o jogador vai levar ou usar fica em **arquivo separado** do móvel, marcado com (J).

## Itens
**Comando** (antena alta: é o prédio que se acha de longe)
1. `SM_Base_Antenna`: mastro de antena para o teto, 6 m, com cabos curtos e uma antena redonda. Até 800.
2. `SM_Base_Table_Map` (E): mesa grande de reunião, 2,40 × 1,00 × 1,20 m, fechada até o chão dos lados. Até 300. E `SM_Base_Map` (J): o mapa aberto em cima dela. Até 20.
3. `SM_Base_Desk_Radio`: mesa com rádio e telas apagadas, 1,60 × 0,90 × 0,70 m. Até 600.

**Dormitório**
4. `SM_Base_Bunk` (E): beliche com armário embaixo ou lateral fechada, 2,00 × 1,90 × 0,90 m. Até 500.
5. `SM_Base_Locker` (E): armário de metal, 0,90 × 2,00 × 0,50 m. Até 150. E `SM_Base_Uniform` (J): uniforme no cabide. Até 400.
6. `SM_Base_Toilet` e `SM_Base_Sink`: simples. Até 300 cada.

**Estufa**
7. `SM_Base_Planter` (E): canteiro com plantas densas, 3,60 × 1,10 × 0,90 m, caixa de 0,50 m e o resto folhagem. Folhas de verdade, poucas e grandes, sem recorte transparente: de longe, uma massa verde. Até 1.200.
8. `SM_Base_Planter_Sleep` (J): vaso com a planta que faz dormir, flor de cor viva, bem diferente das outras. Até 400.

**Gerador**
9. `SM_Base_Generator` (E): máquina a diesel, 3,00 × 1,90 × 1,80 m. Até 1.200. E `SM_Base_Generator_Switch` (J): caixa com alavanca grande, para a parede. Até 150.
10. `SM_Base_Chimney`: chaminé para o teto, 3 m. Até 200. `SM_Base_FuelTank` (E): tanque de combustível deitado sobre pés, 3,00 × 1,90 × 1,50 m. Até 500.

**Mina**
11. `SM_Base_Mine_Entrance`: boca do túnel, 6,00 × 4,50 × 2,50 m, moldura de concreto e vigas, portão fechado dentro. Até 800.
12. `SM_Base_Mine_Frame`: torre de metal com roda para o teto ou para o pátio, 7 m. É o que se vê de longe. Pernas de 0,30 m. Até 1.200.
13. `SM_Base_Ore_Pile_A` (E), `_B` (E): montes de pedra com minério, 2,40 m e 1,60 m de largura, 1,10 m de altura. O minério é azul-esverdeado, a única cor estranha deste mundo. Até 500 cada. `SM_Base_Cart` (E): carrinho de mina, 1,60 × 1,10 × 1,00 m. Até 500.
14. `SM_Base_Crate_Explosive` (J): caixa com listras de aviso, 0,60 m. Até 150.

**Depósito**
15. `SM_Base_Shelf` (E): estante de metal, 3,00 × 2,20 × 1,00 m, **vazia**. Até 300. E `SM_Base_Shelf_Load_Food`, `SM_Base_Shelf_Load_Material`: as cargas que enchem a estante, separadas. Com a carga ela esconde, vazia se vê através. Até 500 cada.
16. `SM_Base_Pallet_Crates` (E): palete com caixas, 1,20 × 1,10 × 1,20 m. Até 400.

**Para todos**
17. `SM_Base_Study` (J): pasta grossa com um notebook, igual em todos os prédios. É o conhecimento que o invasor copia. Até 150.
18. `SM_Base_CeilingLight` e `SM_Base_CeilingLight_Broken`: luminária de teto, 1,20 m, pivô em cima, no teto. Até 200. Diga onde fica a lâmpada.

## Estilo
O mesmo do REQ-06, texturas do mesmo conjunto (no máximo 3 novas). Peças que interessam ao jogador (J) têm um pouco mais de contraste que o resto, sem brilhar.

## Ordem
Entregue por prédio. Comece por **Gerador e Depósito**, os mais simples.

## Pronto quando
- Vitrine sem erro, medidas com até 5% de diferença.
- Vendo só as fotos de 50 m do que vai no teto (antena, chaminé, torre da mina), dá para dizer qual é o prédio.
- Agachada atrás de cada (E) de 1,10 m, uma pessoa de 0,95 m some.

## Perguntas

## Entrega

## Conferência
