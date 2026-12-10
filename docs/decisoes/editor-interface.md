# Interface do editor (padrões)

Decidido com o dono em 09/12/2026. Toda ferramenta nova segue isto. Feito na `v0.9.9` (A), `v0.9.10` (B) e `v0.9.11` (C).

- **Layout livre:** Dear ImGui na versão "docking" (mesmo autor, MIT). Painéis presos às bordas, em abas ou soltos, inclusive fora da janela (outro monitor). O meio é o jogo.
- **Padrão:** Ferramentas em cima, Peças à esquerda, Propriedades e Arquétipos à direita, Ajuda embaixo. "Layout > Voltar ao padrão" refaz.
- **Cada pessoa com o seu:** o layout fica no computador (`%APPDATA%/CLAIEngine/editor/paineis.ini`), fora do jogo e do git. Layouts com nome em `layouts/`; tamanho dos painéis (escala) em `scale.txt`.
- **Uma ferramenta de cada vez** (teclas 1 a 4): Escolher, Colocar, Pincel, Estrada. Propriedades mostra o que vale para a ferramenta ativa; Ajuda diz o que o mouse faz agora e mostra a última mensagem. F1 esconde os painéis.
- **Atalhos do Unity** onde não houver conflito. Câmera: botão direito + mouse olha; WASD anda; botão direito + Q/E desce/sobe; Shift mais rápido; roda aproxima. Sem o botão direito, Q/E giram a peça. **Campos e voo (`v0.9.21`, pedido do dono):** clicar no mundo (com qualquer botão) solta o campo de texto, guardando o que foi escrito; com o botão direito apertado as teclas nunca vão para um campo; e enquanto se escreve num campo a câmera não anda. **Chão em volta da câmera (`v0.9.27`, pedido do dono):** com o editor ligado, o terreno (com árvores e pedras, pelas mesmas regras) também é desenhado em volta do que a câmera olha, até onde o jogo carrega; só o desenho, a física fica em volta do jogador. Antes, longe do jogador, o editor mostrava mar e ruas soltas, e o dono achava que o jogador "voltava". **Tab (`v0.9.24`):** sempre liga e desliga o editor, mesmo escrevendo num campo; nunca vai para os painéis (lá ele pulava de campo em campo, e o dono não conseguia voltar ao jogo depois do "Jogador aqui").
- **Cores com significado**, iguais no painel e no mundo: amarelo = escolhido/ativo, azul = onde vai cair, verde = colisão, laranja = estrada e pincel, vermelho = apagar.
- **Texto curto:** o botão diz pouco; a explicação vai na dica (parar o mouse em cima). Números com unidade.
- **Fora da janela:** fechar a janela principal fecha o jogo, mesmo com painéis soltos.
- **Ícones e texto:** Lucide 1.89.0 (ISC, baixado) junto da fonte Atkinson Hyperlegible, que tem acentos; códigos em `editor_icons.h`. Ícone + palavra nas ferramentas; só ícone (com dica) onde o sentido é universal (desfazer, refazer).
- **Miniaturas:** a engine fotografa cada peça sozinha (canto de cima, fundo escuro, 128 px) e guarda em `thumbs/` na pasta do editor, fora do git; refaz se o modelo, a escala ou a regra (`THUMB_RULE`) mudarem. Uma foto por quadro, só das peças à vista. Sem modelo (blocagem, personagem animado): ícone de caixa.
- **Peças:** fotos ou lista; grupos pelo nome do kit (a palavra depois de `SM_`) e "Recentes"; busca por palavras; foto grande na dica.
- **Setas e anel** (como no Unity, em eixos do mundo): vermelha x, verde altura, azul z; anel branco gira. Desenhados por cima de tudo (linhas do painel), escolhidos pelos pixels da tela, arrastados no mundo; com a grade, x/z na grade, altura em 25 cm, giro em 15°; um comando ao soltar.
- **Objetos** (como a Hierarchy): tudo o que foi colocado, com busca; clique escolhe, duplo clique ou F leva a câmera; botão direito duplica ou apaga. Painel novo entra como aba de Peças num layout salvo antes dele.
- Conversa: `edit focus` = F (a câmera vai à peça escolhida).
