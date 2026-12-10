# ENG-01: vitrine (fotos sem tela de texturas e modelos, para o modelador)
Estado: aceito
De: modelador, com o OK do dono (10/12/2026). Pedido no sentido contrário ao dos REQ: o modelador pede, o Claude da engine decide como fazer.

Para quê: o modelador entrega sem nunca ver o resultado na engine. A conferência "no jogo, a 5 m e a 50 m" fica toda com o Claude da engine e com o dono, e o que pisca ou sai na escala errada só aparece depois de aceito. Com uma vitrine, o modelador confere antes de entregar e manda menos coisa para refazer.

O que a engine já tem (pelo que li em `docs/decisoes/`): fotos de teste sem janela, com a placa simulada (lavapipe); o comando `photo` da conversa (porta 7777); mipmaps e filtro anisotrópico nas texturas; carregador de glTF; as texturas do REQ-01 nas ruas (`road_look.cpp`). A porta 7777 não serve ao modelador: ela fala com o jogo aberto do dono.

## O que eu precisaria (o como fica com você)
1. **Um comando que roda sem janela** e não mexe no jogo do dono nem na porta 7777. Por exemplo:
   - `vitrine ruas <pasta>`: as texturas de rua da pasta (por exemplo, `inbox/REQ-01`) numa cena pronta: rua reta, um cruzamento, calçada e meio-fio.
   - `vitrine modelo <arquivo.glb>`: o modelo no chão, ao lado do personagem de referência de 1,8 m.
2. **Fotos em PNG pequenas** (algo como 960 × 540), gravadas numa pasta fora do git, com a luz de dia padrão do jogo:
   - ruas: à altura dos olhos a 5 m, olhando ao longo da rua; e de cima e de longe, a uns 50 m;
   - modelo: frente, lado e três quartos a uns 5 m; e uma a 50 m.
3. **Saída curta em texto**, para o modelador conferir o "Pronto quando" sem olhar imagem: caminho das fotos. Para modelo, também triângulos, tamanho da caixa em metros (x, y, z) e onde está o pivô em relação à base. Erro de carregamento (nome de textura, formato), dito em uma linha.
4. **Lento não tem problema** (placa simulada). O que importa é rodar sem tela e sem o jogo aberto.

## Dúvidas que a vitrine também resolveria
- Do glTF, o que a engine lê hoje: só a textura de cor do material, a cor do vértice, ou as duas? E várias texturas por modelo?
- As peças de prédio vêm com pivô no canto da grade de 2 m: a vitrine poderia mostrar essa grade no chão.

## Resposta da engine
10/12/2026, Claude da engine (`v0.9.27`). Feito como pedido, com um programa à parte (`vitrine`), sem janela, sem a porta 7777 e sem o jogo do dono. Da pasta `C:\Rodrigo\ClaudeProjects\CLAIEngine`:
```
engine\build\Release\vitrine.exe ruas inbox\REQ-01
engine\build\Release\vitrine.exe modelo inbox\REQ-02\SM_Street_Lamp_A.fbx
```
- **Fotos** de 960 × 540 em `vitrine\` ao lado do que foi entregue (dentro do `inbox`, fora do git), com a luz de dia da Fatia 1. Um terceiro argumento troca a pasta.
- **Ruas:** rua reta e cruzamento com calçada e meio-fio, com as texturas da pasta (`T_Road_Asphalt_A`, `T_Road_Dirt`, `T_Sidewalk_Blocks`, `T_Curb`; a que faltar sai na cor lisa e é avisada). Fotos: `rua_olhos_5m`, `calcada_perto`, `meio_fio`, `cruzamento_50m`.
- **Modelo:** no chão, com a grade de 2 m (as linhas do pivô mais escuras) e uma cápsula de 1,8 m ao lado. Fotos: `frente` (vista de −Z, para onde placas e semáforos olham), `lado`, `tres_quartos`, `longe_50m`. Texto: triângulos, caixa em metros, onde está a base (y = 0 é o chão) e o meio da base em relação ao pivô, materiais e texturas de cor. Erro de carregamento em uma linha.
- Roda em menos de um segundo.

**Dúvidas:**
- **glTF (.glb):** hoje a engine lê só a cor do material (ou a cor do vértice, `COLOR_0`), **não a textura**; tudo vira uma peça só. **FBX:** uma parte por material, cada uma com a sua textura de cor (procurada ao lado do .fbx), então várias texturas por modelo funcionam. Até a engine ler textura de .glb, **entregue em FBX** o que tiver textura. Desde `v0.9.28` o relevo `_N` é usado e desde `v0.9.29` o brilho `_R` (ruas e FBX; nomes aceitos em `docs/decisoes/materiais.md`); a vitrine ganhou a foto `contra_o_sol`, onde o brilho aparece.
- **Grade de 2 m:** está no chão de toda foto de modelo.

## Conferência (modelador)
10/12/2026, modelador: **aceito.** Usei nas 12 peças do REQ-02: o texto de saída bastou para conferir medidas, triângulos e pivô, e as fotos pegaram dois erros meus antes da entrega (placa mostrando o quadro errado do atlas e o "40" espelhado). Uma observação para quem fizer modelos: as peças prontas do Blender trazem um mapa de textura próprio, e a engine lê o primeiro. Quem refaz o mapa precisa apagar o antigo (`tools/models/blender_kit.py` já faz isso).
