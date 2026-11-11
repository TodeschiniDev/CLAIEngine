# Apresentação: animação, som e interface

Decididas no papel em 11/11/2026 (sem protótipo: são soluções prontas e conhecidas). Cada biblioteca só entra no código quando o primeiro jogo precisar, com licença registrada em `docs/LICENCAS.md` e versão com pelo menos duas semanas de lançada.

## Regra comum (custo: alto)
- Animação, som e interface são **apresentação**: leem o mundo e nunca o mudam (como `cena.cpp` no protótipo 4). Não precisam ser determinísticos entre sistemas.
- Tudo que o jogador faz em menus ou na tela que mude a partida vira **entrada na fila** (mesmo caminho do multijogador e do replay).
- A simulação nunca lê ossos da animação: tempo de golpe, área de acerto etc. ficam em dados no Lua, contados em passos.
- A simulação avisa eventos (ex.: "passo do herói", "porta abriu") numa lista de saída de cada passo; o som e a interface reagem. A lista não faz parte do estado.

## Animação de personagens: ozz-animation 0.17 (MIT). Custo: médio.
- Por quê: maduro, rápido, com mistura de animações, compressão e IK (pé no chão). Converte glTF com a ferramenta dele (`gltf2ozz`) na compilação; o jogo lê o formato dele.
- Descartado: escrever do zero sobre o cgltf (mais simples no começo, mas reinventa mistura, compressão e IK).
- Teste sem tela: foto de pose em passo fixo pelo lavapipe, como no protótipo 3.

## Som 3D: miniaudio 0.11 (domínio público ou MIT-0). Custo: médio.
- Por quê: arquivo único, muito usado, mantido em 2026; mistura, som 3D (volume e lado pela posição, efeito Doppler), música em fluxo; MP3/FLAC/WAV embutidos e Vorbis pelo stb_vorbis. Funciona no Steam Deck.
- Teste sem tela e sem caixa de som: o miniaudio desenha o som num arquivo em vez de tocar. O Claude não ouve, então pergunta em texto: "volume esquerdo/direito ao longo do tempo", "quais sons tocaram no passo N".
- Depois, se fizer falta: Steam Audio (Apache 2.0) para som 3D mais realista.

## Interface (menus, HUD), fontes e tradução. Custo: médio.
- Telas descritas em vocabulário Lua (ex.: `tela { titulo = "pausa", botao { "continuar" }, botao { "sair" } }`), arrumadas pelo Clay 0.14 (zlib, só faz o layout) e desenhadas pelo nosso vídeo.
- Texto: SDL_ttf 3.2 (zlib) com o motor de texto para SDL_GPU, que usa FreeType (licença FTL, permissiva com crédito) e HarfBuzz (MIT). Fonte de partida: Noto Sans (licença OFL, pode ir no jogo).
- Pela conversa, o Claude pergunta `tela` e recebe a lista de botões e textos visíveis, sem foto. Testes navegam nos menus por entradas.
- Tradução: textos por chave em tabelas Lua por idioma (`textos.pt.jogar = "Jogar"`), português primeiro, outro idioma cai no português se faltar. Teste aponta chave faltando.
- Descartados: RmlUi (MIT, tem saída para SDL_GPU, mas traz HTML/CSS, uma segunda linguagem para manter; reconsiderar se os menus ficarem complexos); Dear ImGui (MIT) só para ferramentas internas, não para o jogo.
