# REQ-02: objetos de rua da cidade moderna
Estado: entregue

Para quê: as ruas do REQ-01 estão vazias. Estes objetos são postos pelo dono no editor ao longo das calçadas e cruzamentos. A cidade é moderna e realista (decisão do dono, 10/12/2026), sem país definido: nada de texto escrito nas peças.

O que a engine já faz (não modele): ruas, calçadas, meio-fio e faixas; a colisão de cada peça; luz e sombra. A engine ainda **não desenha vidro nem transparência** nos modelos: onde houver vidro, faça um painel sólido cinza-azulado escuro.

## Itens (um FBX por peça, pivô no meio da base, y = 0 no chão; confira com a vitrine antes de entregar)
Cada peça tem uma textura de cor `T_Street_<Peça>` em PNG (1024 × 1024, ou 512 × 512 nas pequenas). Várias peças podem dividir uma textura só; diga na Entrega. `_N` opcional.

1. `SM_Street_Lamp_A`: poste de luz de LED, haste de metal cinza-grafite, **8 m** de altura, braço de 1,5 m para o lado da rua (eixo +X). Até 2.000 triângulos.
2. `SM_Street_TrafficLight_A`: semáforo de coluna com braço sobre a pista: coluna de **5,5 m**, braço de 4 m (eixo +X), caixa com 3 luzes virada para −Z (para quem vem). Mais um repetidor pequeno na coluna, na altura de 2,5 m, para pedestres. Até 3.000 triângulos.
3. `SM_Street_Sign_Pole_A`: poste de placa de 2,6 m, só o tubo (6 cm de diâmetro). Até 200 triângulos.
4. Placas sem o poste, para encaixar nele (pivô no meio da borda de baixo, a placa olha para −Z), 60 cm: `SM_Street_Sign_Speed40` (círculo de borda vermelha com o número 40), `SM_Street_Sign_Crosswalk` (pedestre na faixa, losango ou quadrado azul) e `SM_Street_Sign_NoParking` (círculo azul com borda e faixa vermelhas). Até 200 triângulos cada.
5. `SM_Street_Bin_A`: lixeira pública de metal, 1 m de altura. Até 800 triângulos.
6. `SM_Street_Bench_A`: banco de praça moderno, 1,8 m de comprimento ao longo de X, encosto do lado +Z. Até 1.200 triângulos.
7. `SM_Street_Hydrant_A`: hidrante de calçada, 0,8 m. Até 800 triângulos.
8. `SM_Street_Bollard_A`: balizador de calçada (frade), 0,9 m, 15 cm de diâmetro. Até 300 triângulos.
9. `SM_Street_Drain_A`: grelha de bueiro rente ao chão, 0,9 × 0,4 m (comprido em X), 2 cm de altura. Até 100 triângulos.
10. `SM_Street_BusStop_A`: abrigo de ônibus, 4 m (X) × 1,6 m (Z) × 2,6 m de altura, fundo fechado do lado +Z, teto plano, banco embutido. Até 4.000 triângulos.

## Estilo
Realista, cidade de hoje: metal pintado, concreto, desgaste leve (poeira na base, riscos), sem ferrugem forte. Cores sóbrias: grafite, cinza, verde-escuro. Fotos de texturas só com licença CC0 (ver LEIAME).

## Pronto quando
- Os arquivos existem com os nomes acima e abrem na engine sem erro.
- A caixa de cada peça mede o que está escrito (até 5% de diferença), com a base em y = 0 e o pivô no meio da base.
- Cada peça fica dentro do limite de triângulos.
- No jogo, ao lado do personagem de 1,8 m, nada parece fora de escala; a 30 m, nada pisca.

## Perguntas

## Entrega
10/12/2026. Em `inbox/REQ-02/`: 12 FBX (as 10 peças, sendo 3 placas) e as texturas ao lado deles, cada uma com `_N` e `_R` (menos as placas, só `_R`). Todas conferidas na vitrine (`inbox/REQ-02/vitrine/<peça>/`), abrem sem erro e têm a base em y = 0.

| Peça | Triângulos | Caixa x × y × z (m) | Observação |
|---|---|---|---|
| SM_Street_Lamp_A | 180 | 1,63 × 8,00 × 0,26 | x vai de −0,13 (base) a 1,5 (fim da luminária); o meio da caixa fica a 0,69 m do pivô, que está no pé do poste |
| SM_Street_TrafficLight_A | 440 | 4,15 × 5,50 × 0,44 | braço de 4 m em +X; caixa de 3 luzes e repetidor de pedestre (2,5 m) virados para −Z |
| SM_Street_Sign_Pole_A | 44 | 0,06 × 2,60 × 0,06 | |
| SM_Street_Sign_Speed40 / _Crosswalk / _NoParking | 124 / 12 / 124 | 0,60 × 0,60 × 0,01 | pivô no meio da borda de baixo; frente para −Z; verso cinza |
| SM_Street_Bin_A | 276 | 0,49 × 1,00 × 0,49 | corpo verde-escuro sobre pedestal grafite |
| SM_Street_Bench_A | 180 | 1,80 × 0,88 × 0,52 | assento e encosto de madeira, encosto do lado +Z |
| SM_Street_Hydrant_A | 488 | 0,46 × 0,80 × 0,34 | vermelho (o que se vê nas calçadas; não é cor sóbria, mas é a cor do objeto) |
| SM_Street_Bollard_A | 152 | 0,15 × 0,90 × 0,15 | faixa clara a 0,7 m |
| SM_Street_Drain_A | 12 | 0,90 × 0,02 × 0,40 | grelha só na textura (sem furos: a engine não tem transparência) |
| SM_Street_BusStop_A | 156 | 4,00 × 2,60 × 1,60 | fundo e abas laterais em painel sólido cinza-azulado escuro (no lugar do vidro), banco de madeira |

**Texturas (divididas entre as peças; a imagem repete em metros, como nas ruas):** `T_Street_Metal_Graphite` (1 m), `T_Street_Metal_Green` (1 m), `T_Street_Metal_Red` (512 px, 0,5 m), `T_Street_Metal_Galvanized` (1 m), `T_Street_Wood` (1 m, veio ao longo de X), `T_Street_Concrete` (2 m; feita do Concrete032 do REQ-01, CC0 ambientCG; ainda sem peça que a use), `T_Street_Signs` (as 3 placas num quadro só: 40 em cima à esquerda, faixa de pedestre em cima à direita, proibido estacionar embaixo à esquerda, cinza do verso embaixo à direita) e `T_Street_Drain` (512 px, a grelha inteira). As lentes do semáforo, a placa de LED do poste, o "vidro" e o miolo escuro da lixeira são materiais de cor lisa, sem textura.

**Diferente do pedido:** nenhuma peça tem uma textura só dela (`T_Street_<Peça>`): dividir os metais deixa menos imagens e tudo do mesmo jeito. Não usei modelos prontos (Sketchfab): lá quase tudo é CC-BY, não CC0, e as medidas exatas saem mais fáceis do zero. Tudo foi feito por programa no Blender, sem foto, exceto o concreto.

**Programas (fora do inbox, no git, como o dono autorizou para o REQ-01):** `tools/textures/req02_textures.py` faz as texturas; `tools/models/req02_street_props.py` (com `tools/models/blender_kit.py`) monta e exporta as peças no Blender. Comandos na primeira linha de cada arquivo.

**Atualização de 10/12/2026 (pedido do dono: texturas de foto CC0).** Só as texturas mudaram; os FBX são os mesmos, com os mesmos nomes de imagem. Por isso o estado voltou para `entregue`: falta copiar as imagens novas para `Fatia1/assets/street`.
- `T_Street_Metal_Graphite`, `_Green`, `_Red`: da foto **PaintedMetal004** (ambientCG, CC0), repintada em cada cor. Ficou só 30% do desgaste da foto (riscos e lascas até o aço), para seguir o "desgaste leve".
- `T_Street_Metal_Galvanized`: **Metal016** (ambientCG, CC0), tom de zinco.
- `T_Street_Wood`: **Wood092** (ambientCG, CC0), girada para o veio correr em X.
- `_N` e `_R` dessas cinco vêm das próprias fotos.
- Continuam desenhadas, de propósito: `T_Street_Signs` (placa é impressa) e `T_Street_Drain` (foto de grelha pede transparência). `T_Street_Concrete` já era foto (Concrete032).
- Originais em `inbox/REQ-02/fonte/` (`tools/textures/fetch_ambientcg.py` baixa de novo, com assinatura). Vitrine rodada de novo nas 12 peças: sem erro, mesmas caixas e triângulos.

## Conferência
10/12/2026, Claude da engine (`v0.9.28`). **Aceito.**
- **Vitrine:** as 12 peças abrem sem erro; triângulos e caixas iguais à tabela da Entrega; base em y = 0 em todas; todas dentro do limite de triângulos (bem abaixo).
- **Direções:** braços do poste e do semáforo em +X, caixa de luzes, repetidor e placas virados para −Z, encosto do banco e fundo do abrigo em +Z: tudo como pedido.
- **Texturas:** a engine achou a cor e o relevo `_N` de cada material pelo nome (desde `v0.9.28`); `_R` ainda não é usado, mas fica guardado para o brilho.
- **No jogo (Fatia1, placa NVIDIA):** postas ao lado do personagem, a escala está certa; vistas a uns 30 m, nada pisca.
- **Pivô do poste e do semáforo:** no pé da coluna, e não no meio da base (como pedido). Aceito, e é melhor assim: no editor, o pé fica onde se clica na calçada e o braço avança sobre a rua. Fica como regra para peças com braço.
- **Para a engine (não é falta da entrega):** a placa de LED do poste e as lentes do semáforo não acendem (hoje o material não brilha sozinho); o abrigo e o bueiro esperam a transparência.
- **No editor:** as peças estão em `Fatia1/assets/street` e aparecem como `street/SM_Street_...`.
