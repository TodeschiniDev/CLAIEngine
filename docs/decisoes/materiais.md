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
- **Ruas:** os `_R` vieram no REQ-03 (aceito 10/12/2026).

## Luz do céu por direção (`v0.9.30`, pedido do dono)
- **O que faz:** a luz geral deixa de ser igual de todos os lados. Virado para cima: a mesma força de antes, com um toque da cor do céu. Virado para baixo: 55% da força, cor de terra (o que o chão devolve). Paredes ficam no meio (~78%): o lado sem sol escurece um pouco e as formas aparecem. Custo de voltar: baixo (uma função em `lighting.glsl`).
- **Por que o chão não clareia:** é a maior parte da tela; clarear tudo para cima estourava o branco e mudava a cara de todos os jogos.
- **Céu:** a cor entra relativa ao brilho do céu, então à noite (céu escuro) a luz geral não escurece duas vezes; o tom acompanha clima e hora.
- **Vale para tudo:** cenário, peças, terreno e personagem (todos usam `shade`).
- **Teste:** `test_relief.cpp`: só luz geral, virado para cima mais claro e azulado, de lado no meio, para baixo mais escuro.
- **Cor de baixo vem do chão (`v0.9.31`, pedido do dono):** média da cor do chão num raio de 30 m em volta do foco do terreno (o jogador), 5 × 5 pontos: grama, areia, pedra, mar e rua, com as mesmas regras do desenho (`ground_color` em `terrain_color.cpp`). Entra relativa ao brilho, então muda o tom (verde na grama, cinza na rua), não a força. Sem terreno: um tom de terra fixo, igual a antes. Uma cor para a cena em volta, não por ponto: barato e suficiente; por ponto pediria um mapa do chão em textura. No editor, com a câmera longe do jogador, vale o chão do jogador.

## O que ainda falta para o material aparecer bem
- Sol alto e fixo. Próximos passos possíveis: **sombra nas frestas** (`_AO`), **metal** (mapa `_M`), texturas da rua na cor de baixo (hoje cor lisa de asfalto). Cada um muda a cara das cenas: decisão do dono antes.
