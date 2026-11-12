# Imagem: vídeo, fotos de teste, modelos 3D, recarga

Provado no protótipo 3 (11/11/2026, `prototipos/p3-imagem/`).

- Vídeo: SDL3 3.4.18 com SDL_GPU, só Vulkan por enquanto (Windows, Linux e Steam Deck têm). DirectX 12/Metal ficam para depois: exigiriam converter shaders (SDL_shadercross). Só `video.cpp` e `entrada.cpp` (teclado e controle, separado em 12/11/2026 por tamanho) veem o SDL (regra nas métricas). Custo: baixo.
- Fotos de teste com placa simulada (lavapipe, do Mesa), sem janela (vídeo "offscreen" do SDL). O modo teste confere que a placa é mesmo a simulada ("llvmpipe") e falha se não for. Custo: médio.
- Prova: robô de 96 triângulos fotografado de dois ângulos; foto idêntica pixel a pixel no PC do dono (Windows, Mesa 26.2.5), no Windows e no Linux do GitHub (Mesa do Ubuntu). No teste inicial (um triângulo), a placa de verdade (RTX 4080) deu diferença de 1 tom em 78% dos pixels: por isso as fotos de teste nunca usam a placa.
- Comparação com tolerância de 2 tons em até 0,5% dos pixels, só como margem para quando o Ubuntu atualizar o Mesa (medido: 0 pixels). `testes --diferencas` mede; foto que não confere grava a atual e um mapa da diferença em `build/fotos_falhas/`. Mudança de propósito: `testes --atualizar-fotos`.
- Shaders em GLSL, compilados para SPIR-V pelo glslang 16.6 na compilação e de novo pelo jogo quando mudam. Erro de shader mantém o anterior e mostra a linha.
- Modelos 3D em glTF 2.0 (cgltf 1.15): todas as malhas da cena na posição do mundo; cor por vértice ou do material. Erros explicam o que falta. Modelo de teste gerado por script (arte própria).
- Recarregar sem fechar: o jogo vigia a data dos arquivos (modelo e shaders) a cada meio segundo. Testado com a janela aberta.
- Armadilhas achadas: o carregador do Vulkan no Windows não aceita `/` no caminho; ignora `VK_DRIVER_FILES` em programa de administrador (no GitHub o lavapipe é registrado no registro do Windows); o nome do arquivo do lavapipe muda entre distribuições Linux.
- Dependências grandes (SDL3 16 MB, Mesa 66 MB, glslang) fora do git: `ferramentas/baixar.py` baixa e confere a assinatura. As pequenas (cgltf, stb) ficam em `terceiros/`. Custo: baixo.
- Ainda não decidido: empacotar a arte para o jogo final (formato compacto, texturas). Fica para quando houver jogo para distribuir.

## Enfeites, brilho e borda da luz (12/11/2026, pedido do dono: a lanterna precisava "fazer sentido")
- `enfeite { objeto, forma, tamanho, x, y, z, cor, brilho }`: peça só de desenho, presa a um objeto, sem física (some com ele). `brilho = 1` faz a peça brilhar sozinha (o shader mistura a cor pura com a iluminada pelo quarto número da cor).
- `luz { borda = 0.2 }`: a luz fica forte até os últimos 20% do alcance e só então cai; aparece um disco nítido no chão. Serve para a regra do jogo ("dentro da luz") ser visível. Sem `borda`, a luz esmaece aos poucos, como antes.
- Fotos antigas idênticas (0 pixels): o padrão não mudou.
- `jogo.no_feixe(eu)`: o feixe do `farol{}` passa pelo objeto neste passo? Como muda a partida, usa a matemática própria (não a conta do desenho) e vale o miolo claro do feixe. Não olha o combustível: o jogo decide.
