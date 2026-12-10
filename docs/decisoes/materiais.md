# Materiais (arte realista)

Decisão do Claude, pedida pelo dono em 10/12/2026 ("materiais com relevo"), dentro da direção realista (`pedidos-de-modelos.md`).

## Relevo: mapas `_N` (`v0.9.28`)
- **O que faz:** o mapa de relevo entorta a luz em cada ponto da superfície sem mudar a forma (bloquinhos da calçada, juntas do meio-fio, riscos do metal). Custo de voltar: baixo.
- **Formato:** o padrão OpenGL (verde para cima), o mesmo do ambientCG e do kit do dono. PNG ou JPG.
- **Como a engine acha o mapa:**
  - ruas: `<textura>_N.png` na pasta das texturas de rua (`T_Road_Asphalt_A_N.png` etc.);
  - modelos FBX: o mapa que o material aponta; se não apontar, pelo nome, ao lado da textura de cor: `X_N`, ou `X_Albedo` / `X_BaseColor` / `X_Color` / `X_Diffuse` → `X_Normal`;
  - sem mapa: liso, igual a antes (as fotos dos testes não mudaram).
- **Sem tangentes nas malhas:** a direção do mapa é calculada na hora pela tinta, a partir de como posição e textura mudam de um ponto da tela ao vizinho. Evita mudar o formato das malhas e o importador; custa um pouco de conta por ponto. Funciona com a tela em qualquer sentido (a primeira versão estava invertida e o teste pegou).
- **Teste:** `test_relief.cpp`: mapa liso não muda nada; inclinado para o sol clareia, contra o sol escurece, nos dois eixos.

## O que ainda falta para o relevo aparecer bem
- Hoje a luz é quase toda "ambiente" (igual de todos os lados) e o sol vem alto, então o relevo fica discreto.
- Próximos passos possíveis, nesta ordem: **brilho** (`_R`, reflexo do sol que muda com o ângulo), **luz do céu de cima mais forte que a de baixo**, **sombra nas frestas** (`_AO`). Cada um muda a cara de todas as cenas: decisão do dono antes.
