# REQ-02: objetos de rua da cidade moderna
Estado: aberto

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

## Conferência
