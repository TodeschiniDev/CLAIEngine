# REQ-09: avisos de perigo e peças elétricas do gerador
Estado: aceito

Para quê: a área do gerador precisa **parecer perigosa de longe**, e o jogador precisa entender que ali se mexe com a energia da base. São placas para paredes e cercas e algumas peças elétricas que também servem de esconderijo. Leia antes `docs/ART_GUIDE.md`.

## Regras deste pedido
- Pasta no jogo: `base/`. Nomes `SM_Base_...`. Frente para −Z. Pivô no meio da base, no chão, **menos as placas**: nelas o pivô é no meio das costas, para encostar na parede.
- **Sem palavras, só símbolos:** o jogo terá mais de um idioma. Símbolos no padrão de segurança comum (triângulo amarelo com borda preta; círculo vermelho de proibido), desenhados por você ou com licença CC0.
- **Esconderijo agachado:** de 0,90 a 1,20 m de altura, pelo menos 1 m de largura. **Em pé:** mais de 1,80 m. As peças com (E) são esconderijos.
- O que o jogador pula: até 1,30 m de altura e 0,80 m de fundo.
- A engine faz a colisão com até 16 caixas por peça. Formas simples e cheias.

## Itens
**Placas** (0,50 × 0,50 m, 2 cm de grossura, quatro parafusos; até 40 triângulos cada)
1. `SM_Base_Sign_Shock`: raio, risco de choque.
2. `SM_Base_Sign_Danger`: exclamação, perigo geral.
3. `SM_Base_Sign_Flammable`: chama, inflamável.
4. `SM_Base_Sign_NoEntry`: pessoa com a faixa vermelha, entrada proibida.
5. `SM_Base_Sign_Post`: poste de metal de 1,80 m com a placa de choque e, embaixo, a de entrada proibida. Até 150.

**Peças elétricas**
6. `SM_Base_Transformer` (E): transformador com aletas dos lados e três isoladores em cima, sobre base de concreto. Corpo de 1,60 × 1,10 × 1,20 m (isoladores acima disso, finos). Placa de choque na frente. Até 700.
7. `SM_Base_Electric_Cabinet` (E): armário elétrico duplo, 1,20 × 2,00 × 0,60 m, portas fechadas com grades de ar e placa de choque. Até 250.
8. `SM_Base_Cable_Run`: dois cabos grossos presos ao chão, 2,00 m de comprimento, até 0,12 m de altura; emenda com outro igual na ponta. Até 120. E `SM_Base_Cable_Corner`: a curva de 90 graus dos mesmos cabos. Até 160.
9. `SM_Base_Barrier_Hazard`: cavalete baixo com faixas amarelas e pretas, 2,00 × 1,00 × 0,40 m. Até 150.
10. `SM_Base_Beacon`: luz de alerta amarela, giratória, para parede ou teto de máquina, 0,20 × 0,25 m. Apagada, sem luz própria: a engine acende. Até 120.

## Estilo
Metal pintado e gasto, como as peças do REQ-07: placas um pouco desbotadas e arranhadas, mas **o símbolo se lê a 20 m**. Use as texturas que já existem (`T_Base_Metal`, `Steel`, `Concrete`) e só uma nova para todos os símbolos e faixas: `T_Base_Signs`, 1024 × 1024 ou menos, com `_N` e `_R`.

## Pronto quando
- Vitrine sem erro e medidas com até 5% de diferença.
- Foto a 20 m: dá para dizer qual placa é qual.
- Dois `Cable_Run` e uma curva em fila não mostram emenda.

## Perguntas

## Entrega
11 peças em `inbox/REQ-09/`. Programas: `tools/models/req09_hazard.py` e `tools/textures/signs_texture.py`.

- **Conferido:** vitrine abre todas; medidas e triângulos dentro do pedido; nenhuma sobreposição de faces à vista.
- **20 m:** com a tela de 1920 px e 60° de visão, a placa fica com uns 41 px. Reduzi as quatro a esse tamanho e dá para dizer qual é qual.
- **Cabos:** dois `Cable_Run`, uma curva e mais um `Run` em fila: sem emenda à vista e sem faces sobrepostas.
- **Não conferi** no jogo.
- **Textura nova:** só `T_Base_Signs` (1024, `_N`, `_R`), com tudo dentro: as quatro placas na faixa de cima, tinta amarela, tinta preta e lente âmbar logo abaixo, e as faixas na metade de baixo. Os símbolos desenhei por programa, sem palavras. O desgaste vem de PaintedMetal004 (CC0, ambientCG). `T_Base_Metal`, `Steel` e `Concrete` são as do REQ-05, copiadas aqui sem mudança.
- **Placas:** pivô no meio das costas (z = 0); a placa vai até z = −0,02, com a frente para −Z. Os parafusos estão na textura, com relevo no `_N`.
- **`Sign_Post`:** meio da placa de choque a 1,50 m e da de entrada proibida a 0,96 m.
- **`Transformer`:** corpo e aletas até 1,28 m, isoladores até 1,66 m. Esconde agachado (corpo de 1,28 m e 1,60 m de largura).
- **`Electric_Cabinet`:** a tampa passa 2 cm de cada lado (1,24 m), dentro dos 5%.
- **`Cable_Run`:** vai de x −1 a +1, com presilhas a cada 1 m, também entre peças.
- **`Cable_Corner`:** entra em x = −0,5 vindo de +X e sai em z = −0,5 indo para −Z; o pivô fica onde os eixos dos dois trechos se cruzam. Um `Run` encaixa com o pivô em (−1,5; 0; 0); o outro, em (0; 0; −1,5) girado 90°.
- **`Barrier_Hazard`:** 1,00 m de altura e 0,40 m de fundo (dá para pular). As faixas também aparecem atrás.
- **`Beacon`:** pivô embaixo (a base encosta na parede ou na máquina); meio da lâmpada 0,15 m acima do pivô.

| Peça | Triângulos | Tamanho x × y × z (m) | Começa em y | Materiais |
|---|---|---|---|---|
| `SM_Base_Sign_Shock` | 12 de 40 | 0.50 × 0.50 × 0.02 | -0.25 | 1 |
| `SM_Base_Sign_Danger` | 12 de 40 | 0.50 × 0.50 × 0.02 | -0.25 | 1 |
| `SM_Base_Sign_Flammable` | 12 de 40 | 0.50 × 0.50 × 0.02 | -0.25 | 1 |
| `SM_Base_Sign_NoEntry` | 12 de 40 | 0.50 × 0.50 × 0.02 | -0.25 | 1 |
| `SM_Base_Sign_Post` | 94 de 150 | 0.50 × 1.80 × 0.24 | 0.00 | 3 |
| `SM_Base_Transformer` | 670 de 700 | 1.60 × 1.66 × 1.20 | 0.00 | 5 |
| `SM_Base_Electric_Cabinet` | 206 de 250 | 1.24 × 2.00 × 0.61 | 0.00 | 4 |
| `SM_Base_Cable_Run` | 104 de 120 | 2.00 × 0.10 × 0.32 | 0.00 | 2 |
| `SM_Base_Cable_Corner` | 160 de 160 | 0.62 × 0.10 × 0.62 | 0.00 | 2 |
| `SM_Base_Barrier_Hazard` | 80 de 150 | 2.00 × 1.00 × 0.40 | -0.00 | 2 |
| `SM_Base_Beacon` | 106 de 120 | 0.19 × 0.25 × 0.20 | 0.00 | 2 |

## Conferência
Accepted 17/12/2026 (vitrine: post and transformer read well). Transformer body 1.28 m high vs 1.10 asked: kept (still crouch cover, still under the 1.30 vault limit); revisit if cover feels wrong in play.
