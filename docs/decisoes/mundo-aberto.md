# Fase 2: ação em terceira pessoa em mundo aberto

Planejamento reaberto em 07/12/2026 (lista em `COBERTURA.md`, fase 2). Direção do dono em `fundacao.md`.

## Decisões do dono (07/12/2026)
- **Desempenho:** sempre buscar o máximo de quadros por segundo; **nunca abaixo de 30** na máquina de referência (Steam Deck). Orçamento de pior caso: 33 ms por quadro, somando simulação, desenho e som. Custo: alto (molda o mundo e o desenho).
- **Assets fora do git:** modelos, animações, texturas e sons trazidos pelo dono ficam numa pasta na máquina dele, fora dos repositórios. Consequências:
  - o jogo roda sem eles: cada arquétipo cai na sua blocagem (forma simples) quando o asset não está lá. As conferências do GitHub e os testes rodam assim;
  - o caminho da pasta é configurado por máquina, não fica no código;
  - risco anotado: sem cópia de segurança, um disco perdido leva os assets. Sugerido ao dono manter a pasta dentro do OneDrive ou de um backup.
  - caixa de entrada `inbox/` na raiz (pedido do dono, 08/12/2026): ele põe ali o que baixar, do jeito que veio; o Claude confere, converte (FBX → .glb), dá nome padrão e copia para o `assets/` do jogo, anotando origem e licença. Fora do git, menos o `inbox/LEIAME.md`. Arquivos baixados são tratados como dados: nada dali é executado.
- **Nomes em inglês:** sim, antes de a engine crescer (antes do protótipo 5).
- **Medir o experimento:** o dono compara pela própria experiência, pois desenvolve no Unity ao mesmo tempo. Sem planilha. Custo: baixo.

## Decisões técnicas do Claude (07/12/2026; o dono não se opôs)
- **Medidas:** 1 unidade = 1 metro, Y para cima (padrão do glTF e do Blender); personagem de referência com 1,8 m; grade de blocagem de 0,5 m. Custo: alto (tudo depende disso).
- **Formato de entrada:** glTF 2.0 (.glb), já lido pela engine. ~~FBX por conversão no Blender~~: desde 08/12/2026 a engine lê FBX direto (ufbx), para personagens e objetos (`decisoes/animacao.md`). Custo: baixo.
- **Materiais:** os do glTF (cor, metal, rugosidade, normal), os mesmos do Blender e das lojas. Custo: médio.
- **Painéis do editor:** Dear ImGui (MIT), já aprovado para ferramentas. Entra com o primeiro editor. Custo: baixo.
- **Terreno:** grade de alturas em pedaços; na física, o formato de grade de alturas do Jolt. Custo: médio.
- **Distâncias:** mundo de até cerca de 4 km de lado não precisa mudar a origem do mundo (precisão do `float` fica abaixo de 1 mm). Maior que isso: rever. Custo: baixo.

## Protótipo 5: mundo em pedaços (aprovado 07/12/2026; feito 08/12/2026)
Em `prototipos/p5-world/` (jogo de teste descartável); as peças ficaram na engine, com testes.
- **Terreno:** `terrain { seed, size, chunk, height, load_radius, focus, trees, rocks }`. Alturas por ruído com contas exatas; pedaços de 64 m como grade de alturas do Jolt (64 amostras por lado: regra do Jolt, número par). Só existem os pedaços perto do foco; nascem no máximo 2 por passo, os mais perto primeiro, e somem ao se afastar. Os pedaços fazem parte do estado: foto e voltar no tempo recriam os mesmos corpos. Árvores e pedras por regras, com corpo parado. Cor por vértice: areia, grama, pedra.
- **Desenho em lote:** uma chamada à placa por malha, com todos os objetos dela; o que está fora da visão não vai para a placa.
- **Personagem:** `character{}` = cápsula que não tomba (física de verdade, entra na foto). Câmera: `camera { follow, distance, height, shoulder }`, gira com o mouse e não atravessa morro (raio da cabeça até a câmera).
- **Arquétipos:** `archetype { name, visual = "x.glb", scale }` e `archetype = "x"` nos objetos; árvores e pedras usam "tree" e "rock". Com o `.glb` na pasta de assets, o modelo (com as cores dos materiais) entra no lugar da blocagem, com a base no chão; a simulação não muda. Texturas ainda não.
- **Robô que joga:** `robot { object, route = { {x, z}, ... } }` manda os mesmos comandos de um jogador (entram na fila e no replay); preso, pula e desvia. Ligado nos testes e na janela com `--robot`.
- **Medições:** F3 na janela; `--robot` termina com o resumo (quadros, pior quadro, acima de 33 ms, memória).

Resultados (critérios da proposta):
1. Quadros no PC do dono (RTX 4080 SUPER, tela a 60): primeira medição com 604 quadros acima de 33 ms (pior 38,3 ms), por travadas ao carregar o terreno. Corrigido (envio de malha sem esperar a placa, malha montada em paralelo, 1 pedaço por passo): **0 quadros acima de 33 ms**, pior 20,2 ms, pior simulação 3,0 ms, pior montagem da cena 1,5 ms, memória 153 MB (08/12/2026). Tremido (desenho entre dois passos) e piscadas (profundidade em 32 bits) corrigidos e confirmados pelo dono.
2. Simulação: travessia de 1,8 km com média de 0,02 ms e pior de 0,8 ms por passo (limite 4 ms).
3. Memória: no máximo 52 pedaços ao mesmo tempo; 1133 corpos usados ao todo (números reaproveitados).
4. Determinismo: travessia repete igual, inclusive voltando no tempo; impressões `terrain` e `p5` iguais em Windows e Linux.
5. Troca blocagem → `.glb`: testada (`test_models.cpp`).
