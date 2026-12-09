# Fichas dos assets do dono

Os arquivos ficam fora do git (`inbox/` e as pastas `assets/` dos jogos); aqui fica o que se sabe de cada um. Licença: perguntar ao dono quando a origem não for clara.

## Personagem e armas (vindos do projeto Unity do dono, 08/12/2026)
| Arquivo (em `inbox/`) | O que é | Origem / licença |
|---|---|---|
| `Models/Player/SK_Player.fbx` | jogador com esqueleto próprio (ossos com nomes do Unity: Hips, Chest, Left_UpperArm...). No Unity era importado com escala 1,604. **É este que serve** (08/12/2026): a malha e as coordenadas de textura combinam com `T_Player_Albedo.jpg`; as animações da Mixamo são adaptadas pelo papel de cada osso (`retarget.cpp`), e a engine ajusta a altura à da cápsula | gerado pelo dono no Tripo (tripo3d.ai), **plano pago**, com o auto-rig do Tripo (05/11/2026): os direitos de uso comercial são do dono. Conferir os termos atuais do Tripo antes de lançar |
| `Animations/Player/SK_PlayerInHouseRig.fbx` | **não é o jogador do Tripo**: outro boneco, de poucos polígonos, feito para a paleta dos props (material `M_Props_Palette`), no esqueleto da Mixamo. Com a textura do jogador as cores caem no lugar errado (visto pelo dono em 08/12/2026). **Apagado da inbox** a pedido do dono (08/12/2026) | jogador do Tripo, esqueleto da Mixamo |
| `Models/Player/Y Bot.fbx` | boneco de teste da Mixamo: esqueleto da Mixamo (as animações entram sem adaptar), 1,80 m, em T, duas malhas (corpo e juntas) e cores só nos materiais, sem textura. **É o jogador do p5 desde 08/12/2026**, a pedido do dono: melhor para testar que o modelo do Tripo, que pode ter erros de rig. No p5 em `assets/player/ybot.fbx` | Mixamo (Adobe): uso em jogos permitido, sem redistribuir os arquivos |
| `Animations/Player/SK_MixamoPoseReference.fbx` | pose de referência da Mixamo | Mixamo (Adobe): uso em jogos permitido, sem redistribuir os arquivos |
| `Models/Player/Textures/T_Player_Albedo.jpg`, `_Normal.jpg`, `_MetallicSmoothness.png` | texturas do jogador (cor, relevo, metal e brilho no formato do Unity: brilho no canal alfa) | junto do modelo |
| `Models/Weapons/<Pistol, Rifle, Shotgun, Sniper>/SM_Weapon_*.fbx` | armas sem esqueleto, escala 1; cores vêm da textura de paleta (o FBX pede `T_Props_Palette.png`; o dono trouxe `Models/Weapons/T_Weapons_Palette.png` em 08/12/2026, 128×128, usada no lugar) | feitas do zero pelo Claude no Blender para o projeto MEZ do dono (03/11/2026): sem licença de terceiros, do dono; uso liberado aqui |

Animações (no esqueleto "mixamorig:", 30 quadros/s; origem segundo o dono: Mixamo ou Unity Asset Store paga, e as de recarregar feitas no próprio MEZ; Mixamo e Asset Store permitem uso dentro do jogo, sem redistribuir os arquivos; "laço" = repete; todas guardam a altura original do quadril e descartam o andar para a frente, que fica com a física):

| Animação | Quadros | Laço | | Animação | Quadros | Laço |
|---|---|---|---|---|---|---|
| Idle | 0-231 | sim | | Shoot | 0-35 | não |
| Walk | 0-33 | sim | | Raise (levantar a arma) | 0-26 | não |
| Run | 0-20 | sim | | Reload | 0-99 | não |
| AimWalk | 0-41 | sim | | Reload_Pistol | 0-48 | não |
| StrafeLeft | 0-31 | sim | | Reload_Rifle | 0-75 | não |
| StrafeRight | 0-43 | sim | | Reload_Shotgun | 0-90 | não |
| Jump | 0-18 | não | | Reload_Sniper | 0-99 | não |
| Die | 0-132 | não | | | | |

Os `.meta` do Unity foram lidos (escala, laço, quadros, tipo de esqueleto: tudo acima) e apagados a pedido do dono.

Pacotes de animação na inbox (08/12/2026):
- `Animations/Pro Rifle Pack`: 49 clipes da Mixamo segurando rifle (parado, andar/correr/disparar em 8 direções, agachado, pulo em 3 partes, giro, mortes). Mixamo: uso em jogos permitido, sem redistribuir. No p5 em `assets/player/rifle/` (nomes com `_`).
- `Animations/Universal_Traversal_Anims`: pacote **pago** da Unity Asset Store (escalar, pular obstáculos etc.), no esqueleto do Unreal (pelvis, spine_01, upperarm_l...). Ficaram só FBX, PDF e 8 `.mat`; os arquivos do Unity foram apagados a pedido do dono. Uso em jogos permitido pela licença da Asset Store, sem redistribuir. Para usar: incluir os nomes do Unreal em `humanoid.cpp` quando a travessia for feita.

Fonte das licenças: `MODEL_LICENSES.md` do projeto MEZ do dono (08/12/2026) e as respostas dele.

## Biblioteca do Studio (`CasaDoPaoDeQueijoAssets/dados/biblioteca`, 09/12/2026)
Só leitura: copiar para a pasta `assets/` do jogo, nunca mexer no Studio. 277 itens, ~270 MB, FBX com texturas JPG/PNG soltas (cor e relevo, `_Albedo` e `_Normal`), cada item com `item.json` (tamanho, ossos) e muitos com `README.txt` (encaixe).
- **Kit urbano "MEZ City Kit"** (`SM_*`): paredes externas e internas (porta, janela, vitrine), cantos, pisos, telhados, escadas, calçadas, ruas, trilhos; grade de 2 m, andar de 3 m, giro em passos de 90°; pivô no canto da peça (porta: na dobradiça). Interiores, móveis, itens (chave, cartão, kit médico, munição), 15 carros de cenário.
- **Personagens** (`SK_*`): 6 zumbis e um sobrevivente, 67 ossos, feitos no Tripo (1 m de altura no arquivo).
- **22 animações** (atirar, recarregar, mirar, morrer, grito do zumbi) e **4 sons**.
- **Origem (dono, 09/12/2026):** mistura de feitos por ele, baixados da Mixamo e gerados no Tripo em conta paga. Mixamo: uso em jogos permitido, sem redistribuir os arquivos soltos. Tripo: conta paga dá direito de uso comercial segundo o dono; ao distribuir um jogo, conferir os termos do plano da época e guardar o comprovante.
