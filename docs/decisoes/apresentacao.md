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
- No código (08/12/2026, ozz 0.17.0 + **ufbx 0.24.0**, domínio público ou MIT). Mudou a entrada: os assets do dono vêm em **FBX** (Mixamo/Tripo), então o ufbx lê o FBX direto ao carregar (metros, Y para cima, pé em y = 0) e monta o esqueleto e os clipes do ozz na hora; o `gltf2ozz` e o formato próprio do ozz ficaram de fora (voltar a eles se o carregamento ficar lento: custo baixo). Clipes "no lugar": o avanço do quadril é tirado, a física move o corpo. Mistura de dois clipes na troca (0,2 s). IK de pé fica para depois.
  - Motion matching / learned motion matching: **adiado** pelo dono (08/12/2026), ver `COBERTURA.md`. Retomar quando houver captura longa com licença comercial (a LaFAN1 da Ubisoft não serve para jogo vendido, até onde se sabe).
  - Pele deformada pelos ossos **na placa** (`skinned.vert/frag`, `skinned_gpu.cpp`): ossos de todos os personagens do quadro num só buffer; cor da textura do modelo (com mipmaps); a luz é a mesma da cena (`lighting.glsl`, compartilhado).
  - Vocabulário: `archetype { visual = "player.fbx", texture = "player.jpg", animations = { idle, walk, run, jump }, walk_speed, run_speed, hold = { visual, texture, bone, x, y, z, turn_x, turn_y, turn_z } }`. O clipe sai do que o corpo faz (parado, andando, correndo, no ar há mais de 0,1 s), o modelo vira para onde anda, a velocidade do clipe acompanha a do corpo (0,6× a 1,6×). Tempo da animação = passos da simulação + fração da suavização: fotos no mesmo passo saem iguais. `Puppets` (graphics) cuida disso; a simulação nunca lê.
  - Esqueletos diferentes (08/12/2026, pedido do dono: "adaptar na engine"): como o "Humanoid" do Unity. Os ossos são ligados pelo papel (`humanoid.cpp`: "mixamorig:LeftForeArm" = "Left_LowerArm"); a pose de descanso de cada osso é virada para apontar como a do clipe (pose A do Tripo × pose T da Mixamo) e depois segue os giros do clipe no mundo; o quadril sobe e desce na escala da altura (`retarget.cpp`). O modelo fica da altura da cápsula. Torção dos ossos e dedos podem precisar de ajuste fino; IK de pé continua para depois.
  - Modo armado (08/12/2026, pedido do dono): `animations.armed` é a pose do tronco e dos braços (do osso `armed_from`, padrão "Spine", para cima) por cima do que as pernas fazem (parado, andar, correr, pular), com mistura por osso do ozz. Clipe pode parar na última pose (`{ file, loop = false }`): no p5, o fim do "Raise". Arma de duas mãos: `hold.support` = a outra mão; a arma vai da mão que segura em direção à outra, com o topo para cima, em qualquer pose. Armado é o padrão quando há `hold`; o jogo guarda o valor "armed" no objeto (0 = guardada, a arma some). No p5, F ou quadrado guarda e saca.
  - Arma na mão: modelo FBX estático preso ao osso (`hold`), cores da paleta do dono. Modelos estáticos `.fbx` também servem em `archetype{}` comum (cores por `texture`).
  - Testes: foto de uma barra com 2 ossos e textura xadrez (roda no GitHub); com o jogador do dono em `inbox/` (só na máquina dele): 1,8 m, pés no chão, andar no lugar, e na fase parado → correndo → no ar, rifle na mão em escala 1.
  - Só `character_asset.cpp` (e a ferramenta `asset_info`) veem o ufbx; só `character_asset` e `animator` veem o ozz (regra nas métricas).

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
