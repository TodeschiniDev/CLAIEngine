# Materiais (arte realista)

Decisão do Claude, pedida pelo dono em 10/12/2026 ("materiais com relevo", depois "brilho"), dentro da direção realista (`pedidos-de-modelos.md`).

## Relevo: mapas `_N` (`v0.9.28`)
- **O que faz:** o mapa de relevo entorta a luz em cada ponto da superfície sem mudar a forma (bloquinhos da calçada, juntas do meio-fio, riscos do metal). Custo de voltar: baixo.
- **Formato:** o padrão OpenGL (verde para cima), o mesmo do ambientCG e do kit do dono. PNG ou JPG.
- **Como a engine acha o mapa:**
  - ruas: `<textura>_N.png` na pasta das texturas de rua (`T_Road_Asphalt_A_N.png` etc.);
  - modelos FBX: o mapa que o material aponta; se não apontar, pelo nome, ao lado da textura de cor: `X_N`, ou `X_Albedo` / `X_BaseColor` / `X_Color` / `X_Diffuse` → `X_Normal`;
  - sem mapa: liso, igual a antes (as fotos dos testes não mudaram).
- **Sem tangentes nas malhas:** a direção do mapa é calculada na hora pela tinta, a partir de como posição e textura mudam de um ponto da tela ao vizinho. Evita mudar o formato das malhas e o importador; custa um pouco de conta por ponto. Funciona com a tela em qualquer sentido (a primeira versão estava invertida e o teste pegou).
- **Teste:** `test_relief.cpp`: mapa liso não muda nada; inclinado para o sol clareia, contra o sol escurece, nos dois eixos.

## Brilho: mapas `_R` (`v0.9.29`, pedido do dono)
- **O que faz:** o reflexo do sol (mancha clara que anda com o ângulo de quem olha) e um pouco do céu refletido nos ângulos rasantes. Liso (`_R` escuro) brilha forte e concentrado; áspero (claro) quase nada. Custo de voltar: baixo.
- **Conta:** Blinn-Phong normalizado com Fresnel (tinta e madeira, sem metal puro: não há mapa de metal). Na mesma escala da luz difusa da engine (que não divide por π), senão o brilho some.
- **Como acha:** como o relevo: o mapa que o material do FBX aponta, ou `X_R` / `X_Albedo` → `X_Roughness`; ruas: `<textura>_R.png`. Sem mapa: sem brilho, igual a antes.
- **Vitrine:** foto nova `contra_o_sol`, onde o brilho aparece.
- **Teste:** `test_relief.cpp`: liso no ângulo do reflexo clareia; áspero quase não.
- **Falta:** as texturas das ruas do REQ-01 vieram sem `_R` (pedir ao modelador).

## O que ainda falta para o material aparecer bem
- A luz ambiente é igual de todos os lados e o sol vem alto. Próximos passos possíveis: **luz do céu de cima mais forte que a de baixo**, **sombra nas frestas** (`_AO`), **metal** (mapa `_M`). Cada um muda a cara das cenas: decisão do dono antes.
