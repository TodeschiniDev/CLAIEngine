# Fichas dos assets do dono

Os arquivos ficam fora do git (`inbox/` e as pastas `assets/` dos jogos); aqui fica o que se sabe de cada um. Licença: perguntar ao dono quando a origem não for clara.

## Personagem e armas (vindos do projeto Unity do dono, 08/12/2026)
| Arquivo (em `inbox/`) | O que é | Origem / licença |
|---|---|---|
| `Models/Player/SK_Player.fbx` | jogador com esqueleto próprio (ossos com nomes do Unity: Hips, Chest, Left_UpperArm...). No Unity era importado com escala 1,604 | gerado no Tripo (nó "tripo_node_..." no arquivo); licença a confirmar com o dono |
| `Animations/Player/SK_PlayerInHouseRig.fbx` | o mesmo jogador, com pele, no esqueleto da Mixamo (ossos "mixamorig:"). **É este que serve**: as animações usam os mesmos ossos, sem precisar converter de um esqueleto para outro. Escala 1 | jogador do Tripo, esqueleto da Mixamo |
| `Animations/Player/SK_MixamoPoseReference.fbx` | pose de referência da Mixamo | Mixamo (Adobe): uso em jogos permitido, sem redistribuir os arquivos |
| `Models/Player/Textures/T_Player_Albedo.jpg`, `_Normal.jpg`, `_MetallicSmoothness.png` | texturas do jogador (cor, relevo, metal e brilho no formato do Unity: brilho no canal alfa) | junto do modelo |
| `Models/Weapons/<Pistol, Rifle, Shotgun, Sniper>/SM_Weapon_*.fbx` | armas sem esqueleto, escala 1 | licença a confirmar com o dono |

Animações (Mixamo, no esqueleto "mixamorig:", 30 quadros/s; "laço" = repete; todas guardam a altura original do quadril e descartam o andar para a frente, que fica com a física):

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
