# Fase 2: ação em terceira pessoa em mundo aberto

Planejamento reaberto em 07/12/2026 (lista em `COBERTURA.md`, fase 2). Direção do dono em `fundacao.md`.

## Decisões do dono (07/12/2026)
- **Desempenho:** sempre buscar o máximo de quadros por segundo; **nunca abaixo de 30** na máquina de referência (Steam Deck). Orçamento de pior caso: 33 ms por quadro, somando simulação, desenho e som. Custo: alto (molda o mundo e o desenho).
- **Assets fora do git:** modelos, animações, texturas e sons trazidos pelo dono ficam numa pasta na máquina dele, fora dos repositórios. Consequências:
  - o jogo roda sem eles: cada arquétipo cai na sua blocagem (forma simples) quando o asset não está lá. As conferências do GitHub e os testes rodam assim;
  - o caminho da pasta é configurado por máquina, não fica no código;
  - risco anotado: sem cópia de segurança, um disco perdido leva os assets. Sugerido ao dono manter a pasta dentro do OneDrive ou de um backup.
- **Nomes em inglês:** sim, antes de a engine crescer (antes do protótipo 5).
- **Medir o experimento:** o dono compara pela própria experiência, pois desenvolve no Unity ao mesmo tempo. Sem planilha. Custo: baixo.

## Decisões técnicas do Claude (07/12/2026; o dono não se opôs)
- **Medidas:** 1 unidade = 1 metro, Y para cima (padrão do glTF e do Blender); personagem de referência com 1,8 m; grade de blocagem de 0,5 m. Custo: alto (tudo depende disso).
- **Formato de entrada:** glTF 2.0 (.glb), já lido pela engine. FBX entra por conversão automática pelo Blender (ferramenta externa, instalada pelo dono quando precisar). Custo: baixo.
- **Materiais:** os do glTF (cor, metal, rugosidade, normal), os mesmos do Blender e das lojas. Custo: médio.
- **Painéis do editor:** Dear ImGui (MIT), já aprovado para ferramentas. Entra com o primeiro editor. Custo: baixo.
- **Terreno:** grade de alturas em pedaços; na física, o formato de grade de alturas do Jolt. Custo: médio.
- **Distâncias:** mundo de até cerca de 4 km de lado não precisa mudar a origem do mundo (precisão do `float` fica abaixo de 1 mm). Maior que isso: rever. Custo: baixo.

## Protótipo 5: mundo em pedaços (proposta de 07/12/2026, aguardando o dono)
Prova as partes arriscadas antes de investir em ferramentas. Usa a engine (depois dos nomes em inglês); o que der certo fica na engine, com testes; o jogo de teste em `prototipos/p5-mundo/` é descartável.
- **Mundo:** ilha de 2 × 2 km gerada por regras a partir de uma semente (morros, vales, praia), em pedaços de 64 m. Só os pedaços perto do personagem existem na física e no desenho; os outros são criados e destruídos conforme ele anda, sem quebrar o determinismo.
- **Muitos objetos:** uns 20 mil objetos de blocagem (árvores, pedras) espalhados por regras, para medir o desenho e a carga dos pedaços.
- **Personagem:** cápsula de 1,8 m com o controle de personagem do Jolt (rampa, degrau, pulo, não atravessa nada); câmera no ombro que não entra em morro nem parede.
- **Arquétipo e asset:** a árvore é um arquétipo; se existir um .glb de árvore na pasta de assets do dono, ele substitui a blocagem sem mudar a colisão nem as regras.
- **Primeiro robô que joga:** atravessa a ilha de ponta a ponta seguindo um roteiro; a gravação se repete idêntica e vira teste.
- **Medições na tela:** quadros por segundo, pior quadro dos últimos segundos, pedaços carregados e memória.

Critérios de sucesso (todos medidos, não impressão):
1. Atravessar 2 km sem nenhum quadro acima de 33 ms no PC do dono, inclusive ao carregar pedaços.
2. Simulação abaixo de 4 ms por passo com o personagem andando entre os objetos.
3. A memória não cresce ao andar e voltar (pedaços descarregados de verdade).
4. A travessia do robô repete a mesma impressão, também restaurando uma foto no meio; Windows igual a Linux.
5. Pôr um .glb na pasta troca a blocagem sem mudar nada no jogo.

Sem downloads: o Jolt já tem grade de alturas e controle de personagem, e o ruído do terreno é feito na matemática própria. Riscos que ele responde: o desenho de hoje (um pedido à placa por objeto) aguenta milhares de objetos? Criar e destruir corpos ao andar continua determinístico e rápido? O Steam Deck fica para depois (o dono não tem um); o PC dele e a margem do orçamento servem de aproximação.
