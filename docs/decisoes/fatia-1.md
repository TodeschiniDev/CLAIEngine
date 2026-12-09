# Fatia jogável 1 (área urbana pequena)

Definida com o dono em 09/12/2026. Alvo concreto que guia as prioridades: cada fundação entra só na medida que esta fatia pede.

## O que é
Uma área urbana pequena: terreno esculpido pelo dono e o level por cima, montado no editor com o kit urbano do Studio (`docs/assets.md`). Prédios com interiores, rodovia, portas que abrem, chaves, ponto de partida do jogador, itens para coletar, inventário e interface. Inimigos dos **dois tipos** (decisão do dono, 09/12/2026): **zumbis** (ouvem, perseguem, atacam de perto) e **inimigos armados** (patrulham por rotas, atiram, procuram cobertura). Rotas, stealth (ser visto ou ouvido), combate. Eventos por área (entrar numa área fecha uma porta, toca um som). Fluxo completo: começar, cumprir o objetivo, ganhar ou perder, voltar do último ponto salvo.

## Etapas (cada uma termina com algo que o dono testa jogando)
Nova ordem em 09/12/2026, depois do plano de prédios, interiores e luz (`predios.md`).
1. **Os assets entram bem** (feita): texturas por material, sombras, colisão por caixas.
2. **O lugar** (feita, menos peças por área): pasta e repositório do jogo da fatia (o trabalho do dono no git); conteúdo em arquivos por área; grade de 2 m e giro de 90° no editor; pincel de terreno; rodovia.
3. **Prédios:** ficha do kit novo para o Studio (curvas, recuos, varandas); gerador de prédios no editor; cor por prédio; decalques.
4. **Interiores:** ficha dos assets de interior com etiquetas; gerador de interiores (quem mora, o que aconteceu); relatório de repetição; esconder o que não se vê; carregar perto da porta.
5. **Luz e hora:** ciclo de dia e noite, luz em camadas pré-calculada, lâmpadas, lanterna; medir no Steam Deck.
6. **O level vivo:** ponto de partida, áreas de gatilho com eventos, portas e chaves, itens, inventário, interface.
7. **Inimigos:** rotas no editor, visão e audição, stealth (patrulha → desconfiado → alerta → procura), mirar e atirar, dano, morte; zumbi e armado sobre a mesma base de percepção.
8. **Fluxo fechado:** objetivo, vitória e derrota, ponto salvo, sons de passos e tiros (o que os inimigos ouvem).

## Etapa 1: como ficou (v0.9.4, 09/12/2026)
- `kit { name = "city", folder = "city" }` no `level.lua`: cada `.fbx` de `assets/city` vira o arquétipo `city/<nome>`, sem escrever um `archetype{}` por peça. O painel do editor lista as peças com busca por palavras.
- Cada material do modelo vira uma parte com a sua imagem (procurada pelo nome ao lado do `.fbx`).
- Colisão por **caixas** (dono, 09/12/2026: mais leves e estáveis; o formato exato só onde precisar, `kit{ exact = true }`). Ao colocar uma peça nova (ou ao ligar o editor, para peças sem arquivo), o editor monta as caixas a partir do modelo e grava `game/collision/<kit>/<peça>.col` (texto, < 1 KB, vai para o git). Montagem: modelo em cubos de 5 cm, frestas fechadas, cubos juntados em caixas, unidas só se se encostam (nunca por cima de um vão); fora pedaços < 20 cm, frisos de 6 cm e soleiras de 10 cm; até 16 caixas. Ex.: parede com porta 3, poste 2, táxi 2, caçamba aberta 8. A simulação lê só esse arquivo, nunca a arte: o mesmo resultado em qualquer máquina, e os testes rodam sem os assets. Sem o arquivo, a peça colide como a caixa do editor. O arquivo entra na impressão do replay. No editor, a peça escolhida mostra as suas caixas em linhas verdes e o botão "Refazer colisao". A primeira linha do arquivo guarda a impressão do modelo e a versão da regra (`BOX_RULE`): se um dos dois mudar, ligar o editor refaz as caixas sozinho; arquivo escrito à mão (sem "feita pelo editor") nunca é trocado.
- Sombras do sol: mapa de 2048 pixels, 40 m em volta do alvo da câmera, borda suave; personagens também fazem sombra.
- Ainda não: ajustar caixas à mão no editor (quando alguma peça sair errada).

## Etapa 2: andamento
- 09/12/2026: repositório próprio `Fatia1` (privado, ao lado do Faroleiros), engine `v0.9.5` por submódulo; começa com o mundo do p5 e o que o dono montou (`placed.lua`, colisões). O dono passa a montar lá; o p5 volta a ser só protótipo. Conferência Windows × Linux com impressão digital (chave só de leitura da engine, como no Faroleiros).
- Grade no editor (`v0.9.6`): 2 m, giro de 90°, andar de 3 m, Ctrl+D continua a parede; altura arredondada para baixo (no morro a peça entra no chão, nunca flutua).
- Terreno calmo e pincel (`v0.9.7`, `editor.md`): a Fatia1 tem o meio plano (150 m) na altura de antes, morros suaves depois.
- Estradas (`v0.9.8`, `estradas.md`): pista por curva Bézier; calçada e meio-fio depois.
- Painéis livres, fotos e ícones (`v0.9.9`–`v0.9.10`, `editor-interface.md`).
- Peças por área: adiado (só pesa com equipe); terreno e estradas já são por área/arquivo. Volta com o gerador de prédios (um arquivo por prédio).

## Fora da fatia (e por quê)
- Carros dirigíveis: a rodovia é cenário; os carros do kit são de cenário.
- Mundo em pedaços para objetos e salvar num mundo grande: área pequena cabe inteira. Cada coisa nova (porta, item, inimigo) já nasce pensada para "pertencer a um pedaço".
