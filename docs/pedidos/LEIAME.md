# Pedidos de modelos 3D: leia antes de cada pedido

Esta pasta é o quadro de pedidos entre o Claude da engine e o modelador. Cada pedido é um arquivo `REQ-NN.md`.

## Para o modelador
0. Desde 17/12/2026 o modelador é acionado pelo Claude da engine (colaborador, `docs/decisoes/colaboradores.md`). Baixe só o que o pedido listar como aprovado pelo dono; geração paga, nunca sem estar escrito no REQ que o dono aprovou.
1. Procure aqui os REQ com `Estado: aberto`. Faça um por vez, do menor número para o maior.
2. Ao começar, troque o estado para `em andamento`. Se tiver dúvida, escreva em **Perguntas** e troque o estado para `dúvida`. O Claude responde no mesmo arquivo e volta para `aberto`.
3. Entregue em `inbox/REQ-NN/` (na raiz do projeto, fora do git): os arquivos pedidos e, em `inbox/REQ-NN/fonte/`, os originais baixados e os programas que os geraram (para refazer variações). No REQ, preencha **Entrega** (o que fez, o que ficou diferente do pedido e por quê) e troque o estado para `entregue`.
4. O Claude confere e muda para `aceito` ou `refazer`. No caso de `refazer`, ele diz o quê em **Conferência**. Quando ficar `refazer`, entregue de novo na mesma pasta e volte o estado para `entregue`.
5. Não mexa em nada fora desta pasta e do `inbox/REQ-NN/`. No REQ, escreva só em Perguntas e Entrega, e na linha Estado.

**Guia técnico completo (em inglês, para IAs): [`docs/ART_GUIDE.md`](../ART_GUIDE.md). Design do jogo, prédios e níveis: [`docs/DESIGN_GUIDE.md`](../DESIGN_GUIDE.md). Leia os dois antes do primeiro pedido.**

## Regras da engine (valem para todo pedido, salvo se o REQ disser outra coisa)
- **Medidas:** 1 unidade = 1 metro, Y para cima. O personagem de referência tem 1,8 m.
- **Formato:** modelos em FBX, um arquivo por peça (glTF .glb só se não tiver textura: a engine ainda não lê textura de .glb). Texturas em PNG.
- **Antes de entregar, rode a vitrine** (fotos sem janela, ver `ENG-01.md`): `engine\build\Release\vitrine.exe ruas <pasta>` ou `... modelo <arquivo>`.
- **Pedidos para a engine:** `ENG-NN.md` nesta pasta (o modelador pede, o Claude da engine decide como e responde no arquivo).
- **Nomes em inglês:** `SM_<Kit>_<Peça>_<Variante>` para modelos, `T_<Assunto>_<Nome>` para texturas (ex.: `SM_Street_Lamp_A`, `T_Road_Asphalt_A`).
- **Pivô:** no meio da base, no chão (y = 0), salvo se o REQ mandar outro (peças de prédio: no canto, na grade de 2 m; poste ou coluna com braço: no pé da coluna).
- **Materiais:** a engine usa a cor (textura ou cor lisa do material; cor do vértice só em .glb), o relevo `_N` (padrão OpenGL, verde para cima) e a aspereza `_R` (canal vermelho: preto liso, branco áspero), achados pelo nome da cor (`T_X` → `T_X_N`, `T_X_R`). Outros mapas (`_AO`, metal) são bem-vindos e ficam guardados para quando a engine os usar.
- **Texturas que repetem** (chão, parede) emendam sem costura nos quatro lados. O REQ diz quantos metros a imagem cobre.
- **Colisão:** quem faz é a engine. Não mande colisão, luz nem câmera.
- **Triângulos:** o REQ diz o limite por peça. Na dúvida, menos.
- **Estilo (decisão do dono, 10/12/2026):** realista, cidade moderna. Fotos de texturas livres são bem-vindas, mas **só com licença CC0** (ex.: ambientCG, Poly Haven). Na Entrega, diga de onde veio cada uma. Mesmo realista, nada de granulado fino que pisca de longe.

## Modelo de pedido (o Claude escreve)
```
# REQ-NN: <título>
Estado: aberto | em andamento | dúvida | entregue | aceito | refazer
Para quê: <onde aparece no jogo>
O que a engine já faz: <o que não precisa ser modelado>
Itens: <lista numerada; cada um com nome, medidas em m, pivô, variantes, limite>
Estilo: <época, cores, referência em palavras>
Pronto quando: <o que o Claude vai medir para aceitar>
## Perguntas
## Entrega
## Conferência
```
