# Fatia jogável 1 (área urbana pequena)

Definida com o dono em 09/12/2026. Alvo concreto que guia as prioridades: cada fundação entra só na medida que esta fatia pede.

## O que é
Uma área urbana pequena: terreno esculpido pelo dono e o level por cima, montado no editor com o kit urbano do Studio (`docs/assets.md`). Prédios com interiores, rodovia, portas que abrem, chaves, ponto de partida do jogador, itens para coletar, inventário e interface. Inimigos dos **dois tipos** (decisão do dono, 09/12/2026): **zumbis** (ouvem, perseguem, atacam de perto) e **inimigos armados** (patrulham por rotas, atiram, procuram cobertura). Rotas, stealth (ser visto ou ouvido), combate. Eventos por área (entrar numa área fecha uma porta, toca um som). Fluxo completo: começar, cumprir o objetivo, ganhar ou perder, voltar do último ponto salvo.

## Etapas (cada uma termina com algo que o dono testa jogando)
1. **Os assets entram bem:** modelos parados com as texturas de cada material, sombras, colisão pela forma do modelo (andar dentro de um prédio, passar pela porta).
2. **O lugar:** encaixe na grade de 2 m e giro em passos de 90° no editor (o kit é modular), pincel de terreno e rodovia (`editor.md`, terreno com marcas).
3. **O level vivo:** ponto de partida, áreas de gatilho com eventos, portas e chaves, itens, inventário, interface.
4. **Inimigos:** rotas no editor, visão e audição, stealth (patrulha → desconfiado → alerta → procura), mirar e atirar, dano, morte; zumbi e armado sobre a mesma base de percepção.
5. **Fluxo fechado:** objetivo, vitória e derrota, ponto salvo, sons de passos e tiros (o que os inimigos ouvem).

## Etapa 1: como ficou (v0.9.4, 09/12/2026)
- `kit { name = "city", folder = "city" }` no `level.lua`: cada `.fbx` de `assets/city` vira o arquétipo `city/<nome>`, sem escrever um `archetype{}` por peça. O painel do editor lista as peças com busca por palavras.
- Cada material do modelo vira uma parte com a sua imagem (procurada pelo nome ao lado do `.fbx`).
- Colisão: ao colocar uma peça nova, o editor lê os triângulos do modelo e grava `game/collision/<kit>/<peça>.col` (texto, vai para o git). A simulação lê só esse arquivo, nunca a arte: o mesmo resultado em qualquer máquina, e os testes rodam sem os assets. Sem o arquivo, a peça colide como a caixa. O arquivo entra na impressão do replay.
- Sombras do sol: mapa de 2048 pixels, 40 m em volta do alvo da câmera, borda suave; personagens também fazem sombra.
- Custo conhecido: peças cheias de detalhe (o táxi) dão arquivos grandes (220 KB) e colisão cara; quando pesar, uma forma simples por peça (caixas) feita à mão ou automática.

## Fora da fatia (e por quê)
- Carros dirigíveis: a rodovia é cenário; os carros do kit são de cenário.
- Mundo em pedaços para objetos e salvar num mundo grande: área pequena cabe inteira. Cada coisa nova (porta, item, inimigo) já nasce pensada para "pertencer a um pedaço".
