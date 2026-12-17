# REQ-09: avisos de perigo e peças elétricas do gerador
Estado: aberto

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

## Conferência
