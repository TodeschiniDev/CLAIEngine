# Apresentação: animação, som e interface

Decididas no papel em 11/11/2026 (sem protótipo: são soluções prontas e conhecidas). Som e texto entraram no código em 12/11/2026 (marco 3 do Faroleiros); animação continua no papel. Cada biblioteca só entra no código quando o primeiro jogo precisar, com licença registrada em `docs/LICENCAS.md` e versão com pelo menos duas semanas de lançada.

## Regra comum (custo: alto)
- Animação, som e interface são **apresentação**: leem o mundo e nunca o mudam (como `scene.cpp` no protótipo 4). Não precisam ser determinísticos entre sistemas.
- Tudo que o jogador faz em menus ou na tela que mude a partida vira **entrada na fila** (mesmo caminho do replay e dos robôs que jogam).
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
- No código (12/11/2026, miniaudio 0.11.25): sons **gerados por receita** na fase (`sound { kind = "tom" | "ruido", ... }`), como a arte por script; `game.sound(name)` anota na lista de saída (`pending_sounds`, fora do estado) e a janela toca. `synth.cpp` gera as amostras e os testes medem em números (duração, pico, volume médio, aspereza, emenda do laço); a conversa responde `sounds`. Só `audio.cpp` vê o miniaudio. Som 3D (posição) e arquivos de som ficam para quando um jogo pedir. Escolha do dono: noite quase em silêncio (volumes baixos).

## Interface (menus, HUD), fontes e tradução. Custo: médio.
- Telas descritas em vocabulário Lua (ex.: `overlay { title = "pause", botao { "continuar" }, botao { "sair" } }`), arrumadas pelo Clay 0.14 (zlib, só faz o layout) e desenhadas pelo nosso vídeo.
- ~~Texto: SDL_ttf 3.2 com FreeType e HarfBuzz.~~ Mudou em 12/11/2026 (aprovado pelo dono): **stb_truetype** (domínio público, um arquivo), letras 32 a 255 (português com acento) num atlas, desenhadas por um segundo passo 2D (`overlay_gpu.cpp`, shaders `tela.*`). Motivo: SDL_ttf traz FreeType e HarfBuzz, grandes, só necessários para escritas complexas (árabe, hindi). Voltar ao SDL_ttf se o jogo for traduzido para uma delas: custo baixo. Fonte: Atkinson Hyperlegible (OFL), feita para leitura fácil.
- Primeiro pedaço no código: `panel { object, value, label, max }` (rótulo e barra de um valor). O vocabulário `overlay{}` com Clay entra quando houver menus (marco 4).
- Pela conversa, o Claude pergunta `overlay` e recebe a lista de botões e textos visíveis, sem foto. Testes navegam nos menus por entradas.
- Tradução: textos por chave em tabelas Lua por idioma (`textos.pt.jogar = "Jogar"`), português primeiro, outro idioma cai no português se faltar. Teste aponta chave faltando.
- Descartados: RmlUi (MIT, tem saída para SDL_GPU, mas traz HTML/CSS, uma segunda linguagem para manter; reconsiderar se os menus ficarem complexos); Dear ImGui (MIT) só para ferramentas internas, não para o jogo.
