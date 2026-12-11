# Fatia jogável 1 (área urbana pequena)

Definida com o dono em 09/12/2026. Alvo concreto que guia as prioridades: cada fundação entra só na medida que esta fatia pede.

## O que é
Uma área urbana pequena: terreno esculpido pelo dono e o level por cima, montado no editor com o kit urbano do Studio (`docs/assets.md`). Rodovia, portas, chaves, itens, inventário, interface, eventos por área (entrar fecha uma porta, toca um som) e o fluxo completo (começar, cumprir, ganhar ou perder, voltar do ponto salvo). Os zumbis do plano de 09/12/2026 saíram (abaixo).

## Nova direção: infiltração (dono, 10/12/2026)
Jogo de infiltração em terceira pessoa (gênero de furtividade; nomes, personagens, história e visual nossos, nada copiado de outro jogo). Uma área pequena de cidade tomada pelo exército, com soldados patrulhando por toda parte; a missão é entrar, recuperar uma informação sigilosa e sair. A área pequena funciona como mundo aberto: vários caminhos até o objetivo.
- **Só soldados:** os zumbis saem da fatia (adiados, para outro jogo).
- **Ser visto:** o soldado dá o alarme; os outros caçam o jogador, que pode fugir, se esconder até o alarme baixar ou lutar. Perde só se morrer (volta ao último ponto salvo).
- **Abordagem livre:** furtividade e combate valem o mesmo; o jogador escolhe. O combate precisa ser bom de verdade, não um castigo.
- **Nova ordem** (substitui as etapas 3 a 8 abaixo; prédios, interiores e luz continuam, mais tarde e só no que a missão pedir):
  - **A. Soldado e percepção** (A1 feito, `v0.9.32`, `soldados.md`): rotas de patrulha desenhadas no editor; visão em cone (luz e cobertura contam), audição (passos, tiros, barulhos); estados patrulha → desconfiado → alerta → procura → volta à rota; o alarme chama os vizinhos. Soldado de protótipo: o boneco animado atual com outra cor.
  - **Trecho de teste** (10/12/2026, montado pelo editor; `placed.lua` e `patrols/` do dono): quartel murado (x -20..20, z 16..46) com portão ao sul, fresta ao norte e porta a oeste; prédio-alvo no meio (porta, janelas, telhado, cartão sobre a caixa); barreiras, caçambas e caixas de cobertura; 6 soldados (portão, fora do portão, volta por fora, volta no prédio, pátio, dentro). Cada passo novo se testa nele.
  - **B. Jogador furtivo:** agachar, andar sem barulho, encostar na cobertura, distrair (jogar objeto), derrubar por trás.
  - **C. A missão:** o prédio com a informação (montado à mão com o kit `city`), pegar, sair pelo ponto de fuga; pontos salvos; vitória e derrota.
  - **D. Combate:** mirar, atirar, dano, morte, recarregar; soldados atiram e procuram cobertura.
  - **E. Depois:** noite e luz (o escuro atrapalha a visão), mais prédios, interiores.

## Etapas antigas (1 e 2 feitas; 3 a 8 trocadas pela nova ordem acima)
1. **Os assets entram bem** (feita): texturas por material, sombras, colisão por caixas.
2. **O lugar** (feita, menos peças por área): pasta e repositório do jogo da fatia (o trabalho do dono no git); conteúdo em arquivos por área; grade de 2 m e giro de 90° no editor; pincel de terreno; rodovia.

## Etapa 1: como ficou (v0.9.4, 09/12/2026)
- `kit { name = "city", folder = "city" }` no `level.lua`: cada `.fbx` de `assets/city` vira o arquétipo `city/<nome>`, sem escrever um `archetype{}` por peça. O painel do editor lista as peças com busca por palavras.
- Cada material do modelo vira uma parte com a sua imagem (procurada pelo nome ao lado do `.fbx`).
- Colisão por **caixas** (dono, 09/12/2026): o editor monta até 16 caixas a partir do modelo (cubos de 5 cm, frestas fechadas, vãos respeitados) e grava `game/collision/<kit>/<peça>.col` (texto, no git); a simulação lê só esse arquivo, então os testes rodam sem a arte. Refeito sozinho se o modelo ou a regra (`BOX_RULE`) mudar; arquivo escrito à mão nunca é trocado. Detalhe em `collision_mesh.h`.
- Sombras do sol: mapa de 2048 pixels, 40 m em volta do alvo da câmera, borda suave; personagens também fazem sombra.
- Ainda não: ajustar caixas à mão no editor (quando alguma peça sair errada).

## Etapa 2: andamento
- 09/12/2026: repositório próprio `Fatia1` (privado, ao lado do Faroleiros), engine `v0.9.5` por submódulo; começa com o mundo do p5 e o que o dono montou (`placed.lua`, colisões). O dono passa a montar lá; o p5 volta a ser só protótipo. Conferência Windows × Linux com impressão digital (chave só de leitura da engine, como no Faroleiros).
- Grade no editor (`v0.9.6`): 2 m, giro de 90°, andar de 3 m, Ctrl+D continua a parede; altura arredondada para baixo (no morro a peça entra no chão, nunca flutua).
- Terreno calmo e pincel (`v0.9.7`, `editor.md`): a Fatia1 tem o meio plano (150 m) na altura de antes, morros suaves depois.
- Estradas (`v0.9.8`, `estradas.md`): pista por curva Bézier; calçada e meio-fio depois.
- Interface do editor (`v0.9.9`–`v0.9.11`, `editor-interface.md`).
- Peças por área: adiado (só pesa com equipe); terreno e estradas já são por área/arquivo. Volta com o gerador de prédios (um arquivo por prédio).

## Fora da fatia (e por quê)
- Carros dirigíveis: a rodovia é cenário; os carros do kit são de cenário.
- Mundo em pedaços para objetos e salvar num mundo grande: área pequena cabe inteira. Cada coisa nova (porta, item, inimigo) já nasce pensada para "pertencer a um pedaço".
