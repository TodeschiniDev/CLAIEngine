# Animação de personagens

Regra comum da apresentação em `apresentacao.md`: animação só lê o mundo; a simulação nunca lê ossos.

## Biblioteca: ozz-animation 0.17 (MIT) + ufbx 0.24 (domínio público ou MIT). Custo: médio.
- Por quê: ozz é maduro e rápido, com mistura de clipes, mistura por osso e IK. Descartado: escrever do zero.
- Os assets do dono vêm em **FBX** (Mixamo, Tripo), então o ufbx lê o FBX ao carregar (metros, Y para cima, pé em y = 0) e monta o esqueleto e os clipes do ozz na hora. Sem `gltf2ozz` nem formato próprio do ozz (voltar a eles se carregar ficar lento: custo baixo).
- Fronteira (métricas): só `character_asset`, `retarget`, `fbx_import.h` e a ferramenta `asset_info` veem o ufbx; só eles e `animator*` veem o ozz.
- Pele deformada **na placa** (`skinned.vert/frag`, `skinned_gpu.cpp`): ossos de todos os personagens num só buffer; luz da cena (`lighting.glsl`).

## Vocabulário (`archetype{}`)
- `visual` (FBX com pele, uma ou várias malhas), `texture` (opcional: material sem textura usa a própria cor, numa imagem gerada de quadrados de 32 px), `scale`.
- `animations = { idle, walk, run, sprint, jump | jump_up, jump_loop, jump_land, armed_<estado>, armed }`: arquivo ou `{ file, loop }`. `walk_speed`, `run_speed` (quando o clipe não mede a própria velocidade).
- `hold = { visual, texture, bone, support, support_at, support_turn, x, y, z, turn_x, turn_y, turn_z, scale }`: objeto na mão; com `support`, de duas mãos.

## Como funciona
- `Puppets` (graphics) cuida de cada personagem; tempo da animação = passos da simulação + fração da suavização (fotos no mesmo passo saem iguais). O modelo fica da altura da cápsula e vira para onde anda.
- Escolha do clipe (`locomotion.cpp`, sem arquivos, testado em qualquer máquina): parado, ou o passo cujo ritmo medido no clipe está mais perto da velocidade do corpo (pé escorrega menos; ritmo 0,6× a 1,6×); no ar só depois de 0,25 s (desnível não é pulo) e com os pés a mais de 30 cm do chão (`v0.9.22`); e desde `v0.9.24` a física não dá mais o pulinho: a quina do meio-fio jogava o personagem 52 cm para cima, e agora o que o contato acrescenta de velocidade para cima fica limitado a 0,5 m/s por passo (`bumps.cpp`; o pulo do script e a subida de morro não mudam); pulo em 3 partes ou um clipe esticado até a aterrissagem; correndo, sai da aterrissagem. Clipes "no lugar": a física move o corpo. Troca com mistura de 0,2 s.
- Armado (o jogo guarda o valor "armed"; 0 = arma guardada e escondida): clipes `armed_<estado>` de corpo inteiro (p5: Pro Rifle Pack); sem eles, `armed` só no tronco (do osso `armed_from` para cima), por cima das pernas.
- Arma de duas mãos: vai da mão que segura em direção à outra, topo para cima. Mão de apoio: palma em `support_at` (metros, no objeto), com o ângulo que o clipe dá a ela, girado por `support_turn`. A mão vira, o braço dobra até o pulso ficar no lugar (IK de dois ossos do ozz, cotovelo do lado em que está), a mão vira de novo e metade da torção nova vai para o antebraço. Impor um ângulo fixo torcia o pulso e deformava o braço (visto pelo dono em 08/12/2026).
- Esqueletos diferentes (pedido do dono, como o Humanoid do Unity): ossos ligados pelo papel (`humanoid.cpp`: "mixamorig:LeftForeArm" = "Left_LowerArm"); a pose de descanso de cada osso é alinhada à do clipe (pose A × pose T); o quadril segue na escala da altura (`retarget.cpp`). Faltam os nomes do Unreal (para o pacote de travessia).

## Testes
- Sem assets (GitHub): foto de uma barra com 2 ossos e textura xadrez; escolha do clipe (`test_locomotion.cpp`).
- Com os assets do dono em `inbox/` (só na máquina dele): Tripo e Y Bot de pé, 1,8 m, pés no chão, andar no lugar; braço alcança o ponto; mão segura com o ângulo do clipe; na fase: parado → correndo → no ar, rifle em escala 1, arma guardada some, arma aponta para a frente.

## Adiados
- IK de pé (pé no chão em rampa).
- Motion matching e a versão "learned" (pedido do dono, 08/12/2026): precisa de horas de captura com licença comercial (a LaFAN1 da Ubisoft não serve para jogo vendido, até onde se sabe). Antes: inertialization na troca de clipes.

## Adiados
- Motion matching (e a versão "learned", Holden et al. 2020): precisa de horas de captura com licença comercial; temos clipes curtos da Mixamo.
- Travessia: animações na inbox (Universal Traversal, esqueleto do Unreal); falta detectar a borda e prender o corpo nela.
