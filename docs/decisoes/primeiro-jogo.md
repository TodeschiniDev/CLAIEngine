# Primeiro jogo: Faroleiros

Escolhido pelo dono em 11/11/2026 entre quatro ideias. Puxa as peças da engine na ordem certa (regra: algo só entra na engine quando um jogo precisa).

## O jogo (decisões do dono)
- Dois faroleiros numa ilhota durante uma noite. Sombras saem do mar e andam até o farol para apagar a luz. Os jogadores carregam barris de óleo para manter o farol aceso, empurram caixotes para fechar caminhos e espantam as sombras com lanternas. O dia nasce: fim.
- Tom: melancólico. Solidão, mar escuro, névoa, silêncio cortado pelo farol. Tenso, sem sustos.
- Visual: formas simples, quase tudo escuro; a luz do farol e das lanternas faz o clima. Arte gerada por script, como o robô do protótipo 3.
- A dois: mesma tela primeiro (dois controles no mesmo PC); rede pela Steam depois, pela mesma fila de entradas.
- Primeira versão jogável: uma ilha, uma noite de cerca de 10 minutos.

## Organização (custo: médio)
- Repositório próprio do jogo (`Faroleiros`, privado), com a engine como submódulo git preso a uma versão marcada (`v0.1`, `v0.2`...). Atualizar a engine no jogo é uma decisão consciente.
- A engine nasce em `engine/` no repositório CLAIEngine, montada a partir dos protótipos (que ficam intactos), com testes por módulo desde o início.

## Andamento
- 11/11/2026: repositório privado TodeschiniDev/Faroleiros criado; testes no GitHub do jogo leem a engine por chave só de leitura (autorizada pelo dono).
- 11/11/2026: marco 1 entregue com a engine `v0.2`: noite com névoa, feixe do farol girando, lâmpada e lanternas, dois faroleiros (teclado e controle), cair no mar volta ao farol. Engine ganhou criar/destruir em jogo (risco nº 1 resolvido, provado Windows × Linux), luzes e `jogo.posicionar`.
- 12/11/2026: marco 2 (engine `v0.3`): uma sombra nasce no mar a cada 6 s (a primeira aos 3 s), anda pelo fundo até o farol e some ao chegar (registro "chegou ao farol"). Contorna caixotes e barris (`jogo.perto`), sem empurrá-los. A ilha baixou 0,2 m para as sombras conseguirem subir. Por enquanto chegar não tem consequência: apagar a luz entra com o óleo (marco 3).
- 12/11/2026: marco 3 (engine `v0.4`): óleo na lâmpada (seca sozinho em 10 min; sombra que chega tira 8; barril despejado perto do farol põe 35; sem óleo, feixe e lâmpada apagam), três barris no depósito (ação pega e larga; vazio volta e enche em 10 s), lanterna espanta (sombra foge; 0,75 s seguidos na luz e se desfaz), painel "Óleo do farol" e sons gerados bem baixos (mar, encher, pegar, sombra). Botão de ação: F, Shift direito ou X/quadrado do controle.
- 12/11/2026: marco 4 (engine `v0.5`): noite de 10 min com barra e amanhecer (vitória); óleo zerado dá 0,5 s de fôlego (decisão do dono: "vencer no último instante", como o pulo logo depois da beirada) e depois apaga (derrota); levas de sombras crescem com calmaria no meio; mais difícil (pedido do dono); menu inicial Sozinho / Dois faroleiros (sozinho: levas menores e mais espaçadas, o faroleiro amarelo obedece ao teclado e ao controle); `ajustes.lua` com todos os números, aberto por `ajustar.bat`.

## Marcos (cada um termina com algo para o dono jogar)
1. **Ilha e farol.** Ilha, farol com luz girando, névoa, dois faroleiros na mesma tela (teclado e controle). Engine: luzes e névoa, dois jogadores, criar e destruir objetos durante a partida (risco aberto), fotos de teste no escuro.
2. **As sombras.** Sombras saem do mar e caminham até o farol, desviando de caixotes. Engine: navegação Recast/Detour com prova Windows × Linux (risco aberto).
3. **Óleo e lanternas.** Barris carregáveis, nível de óleo na tela, lanterna espanta sombras. Engine: carregar objetos, texto na tela (SDL_ttf), primeiros sons (miniaudio).
4. **A noite inteira.** Anoitecer até amanhecer, ritmo das ondas de sombras, vitória e derrota, menu simples. Engine: telas em vocabulário Lua, tradução.
- Os quatro marcos foram entregues em 12/11/2026 (o que cada um trouxe está no Andamento acima; onde o plano mudou — texto por stb_truetype, Clay adiado, mapa de caminhos ao carregar — vale o arquivo do assunto).
- Depois (a escolher com o dono): rede pela Steam; polir o Faroleiros (mais noites, animação dos personagens com ozz, feixe visível na névoa); ou um segundo jogo pequeno para provar a engine fora do Faroleiros.
- Pedidos do dono para mais adiante (sem pressa): névoa com o feixe do farol visível no ar (hoje só aparece onde bate).
- Retorno do dono no marco 1 (11/11/2026): controle funcionou por Bluetooth, não por cabo USB (diagnóstico na engine `v0.2.1`); câmera passou a girar também pela alavanca direita.
- Retorno do dono no marco 2 (12/11/2026): sombras, desvio de caixotes, câmera na alavanca direita e controle de PS5 por cabo USB funcionaram.
- Retorno do dono no marco 3 (12/11/2026): painel, barris, sombras, apagar e sons funcionaram. Achou fácil demais. Decisão dele para o marco 4: ao zerar o óleo, 0,5 s para reacender com um barril antes da derrota.
- Depois do marco 4 (12/11/2026), pelo teste do dono: feixe do farol passou a alcançar perto da ilha (inclinação e abertura nos ajustes; o feixe é um cone redondo, então alargar para perto alarga para os lados: feixe fino e alto exigiria mudança pequena no shader); lanterna corrigida (sombra na borda da luz era imune; fora da luz o medo agora passa 4 vezes mais devagar, e a luz desenhada tem o tamanho da zona que espanta); testes do jogo com ajustes próprios (`testes/ajustes.lua`).
