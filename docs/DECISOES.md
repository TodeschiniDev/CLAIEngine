# Decisões da CLAIEngine

Cada decisão: o quê, por quê e o custo de voltar atrás (baixo, médio, alto). Decididas em 11/11/2026, na conversa de pesquisa iniciada no projeto bússola.

## Propósito
- Engine feita para o Claude criar jogos com o dono: tudo em texto, testes automáticos sem tela, fotos sob demanda, replay de partidas, perguntas ao jogo rodando. Não compete em recursos com Godot/Unity; o diferencial é o jeito de trabalhar.
- Porte-alvo: de A Short Hike (garantido) a Death's Door (teto). Fora: mundo aberto enorme, visual realista, centenas de jogadores online.
- Escopo: engine para vários jogos; cada jogo em repositório próprio. Algo só entra na engine quando dois jogos precisarem. Custo de voltar atrás: médio.

## Linguagens
- Núcleo em C++ (desempenho, padrão da indústria). Custo: alto.
- Lógica dos jogos em Lua 5.4 padrão: sem LuaJIT (proibido em consoles, porta entreaberta) e "trancado" (sem relógio, arquivos ou qualquer coisa não determinística). Custo: alto.
- Sem linguagem própria: o Claude não tem treinamento nela e reaprenderia a cada conversa.
- Mini-linguagens para conteúdo (fases, comportamentos, regras) como VOCABULÁRIO dentro da sintaxe Lua, com manual de meia página e erros que ensinam (ex.: `sala { 10, 8, porta = "norte" }`). Custo: médio.

## Plataformas
- PC/Steam: Windows, Linux, Steam Deck; Mac se fizer sentido. Custo: médio.
- Consoles: descartados (empresa, aprovação, kits, contratos). Cuidados baratos mantidos: camadas de plataforma separadas, licenças permissivas (MIT/BSD/zlib, nada de GPL), controle como entrada principal.
- Máquina de referência de desempenho: Steam Deck. Custo: baixo.

## Multijogador (decisão do dono)
- Sim, de 2 a 8 jogadores, pela rede da Steam (sem servidores pagos); rede local antes do cadastro no Steamworks. Servidor dedicado possível no futuro. Fora: centenas de jogadores. Custo: alto.
- Simulação totalmente separada da imagem; estado inteiro do jogo copiável e restaurável rápido. Serve para passo sincronizado, rollback ou servidor com autoridade, e também para saves, replays e testes. Custo: alto.

## Simulação
- Determinismo total: passo de tempo fixo, sorteio com semente, funções matemáticas próprias, física Jolt no modo determinístico entre plataformas. Teste a cada versão: Windows e Linux chegam ao mesmo resultado. Custo: alto.
- Cena: objetos com componentes; os dados ficam no C++; o Lua só define comportamento, sem estado próprio (garante a cópia do estado). Iteração em ordem definida (nunca depender da ordem do `pairs`). Custo: alto.

## Bibliotecas
- SDL3: janela, controle, som e vídeo (SDL_GPU sobre Vulkan, DirectX 12 e Metal). Custo: alto.
- Jolt Physics: física. Custo: médio.
- Adicionar biblioteca só com licença permissiva e registrada na lista de licenças.

## Dados
- Saves e fases com número de versão e migração (modelo: `migrar()` do bússola). Custo: alto.
- Cada jogo fixa a versão da engine que usa. Custo: médio.

## Processo
- Lista de cobertura (`docs/COBERTURA.md`), registro de decisões com custo de voltar atrás, revisor com contexto novo, pré-morte, protótipo descartável cedo.
- Métricas automáticas a cada versão (tamanho dos arquivos e documentos lidos no começo da conversa, tempo dos testes, ligações entre módulos) com limites que disparam alerta.
- Versões de faxina periódicas; documentação em camadas (resumo sempre lido, detalhes sob demanda, histórico no git).

## Protótipo 1: conversa com o jogo (11/11/2026)
Em `prototipos/p1-conversa/` (descartável). Resultado: 15 testes em 1 s; jogo rodando respondeu perguntas; salvar, avançar 600 passos, restaurar e avançar de novo deu estado idêntico.
- Build: CMake + compilador da Microsoft (Visual Studio 18, já instalado); script de compilação com saída curta. Custo: baixo.
- Lua compilado como C++ (erro no script não pula a limpeza de memória) e com semente de hash fixa (sem ela a ordem do `pairs` muda a cada execução). Custo: baixo.
- Lua trancado na prática: sem os, io, require, debug, load, print, rawset, math.random e corrotinas (corrotina guarda estado que não dá para copiar). Global nova dá erro. Custo: médio.
- Comportamento sem estado verificado ao carregar: só pode usar de fora funções que também obedecem; constantes com `local X <const> = ...`. Erros dizem o que fazer. Custo: médio.
- Conversa com o jogo: TCP só nesta máquina, uma linha de pergunta, uma linha de resposta (`onde`, `objetos`, `passo`, `pausar`, `salvar`, `restaurar`, `impressao`). Erro de script pausa o jogo e explica. Custo: baixo.
- Impressão digital do estado (número que resume tudo) para comparar partidas sem despejar o estado. Custo: baixo.

## Repositório e testes automáticos (11/11/2026)
- GitHub privado TodeschiniDev/CLAIEngine. A cada envio: compila e testa em Windows (MSVC) e Linux (gcc) e compara a impressão digital de 3000 passos. Primeira rodada: idêntica nos dois (0f343c286985391c). Custo: baixo.
- Final de linha padronizado (`.gitattributes`: LF, exceto `.bat`). Custo: baixo.
- gcc/clang com `-ffp-contract=off` (não fundir contas de ponto flutuante). Custo: baixo.
- Limite conhecido: o protótipo só usa soma e multiplicação; seno, raiz etc. ainda não foram postos à prova entre sistemas. (Resolvido no protótipo 2.)

## Protótipo 2: física 3D, matemática própria e custo do Lua (11/11/2026)
Em `prototipos/p2-fisica/` (descartável). Windows (MSVC) e Linux (gcc) deram a mesma impressão digital em 1200 passos de uma pilha de 45 caixas com 12 bolas caindo e uma bola que pula por sorteio, e também em 90 mil resultados de funções matemáticas.
- Jolt 5.6.0 em modo determinístico entre plataformas (ele mesmo desliga as contas fundidas, FMA). Uma única porta de entrada (`fisica.cpp`); o resto não vê o Jolt. Custo: médio.
- Matemática própria em double (seno, cosseno, tangente, arcos, exp, log, potência) feita só de soma, multiplicação, divisão e raiz. Substitui `math.*` do Lua e o operador `^`. Erro menor que 1e-13 comparado à do sistema. Custo: médio.
- Furo achado: no protótipo 1, `math.sin` e `^` do Lua ainda usavam a biblioteca do sistema (diferente entre Windows e Linux). Corrigido no 2; o 1 fica como está (descartável).
- Foto do mundo = estado do jogo + estado salvo do Jolt (`SaveState`). Restaurar e continuar dá resultado idêntico. Custo: alto.
- Fronteira C++/Lua: o Lua recebe o objeto como número; funções `jogo.posicao/velocidade/impulso/no_chao/nome/sorteio`; vocabulário da fase `chao{}`, `caixa{}`, `esfera{}`. Custo: médio.
- Custo medido (500 objetos, cada um com comportamento em Lua), por passo: Lua 0,13 ms, física 0,6 ms, de 16,7 ms disponíveis (no GitHub, máquinas mais fracas: até 0,28 e 1,36 ms). Foto: 203 KB, salva em 0,3 a 1 ms.
- Jolt exige processador com AVX2 (padrão dele). O Steam Deck tem. Custo: baixo (é uma opção de compilação).

## Registros e replay (11/11/2026, no protótipo 2)
- Entradas dos jogadores (até 8) entram numa fila e valem no passo seguinte; só entradas + fase + semente decidem a partida. É o mesmo caminho que o multijogador vai usar. Custo: alto.
- Toda partida é gravada desde o início. Replay em texto legível: versão, impressão da fase, entradas, marca (impressão do mundo) a cada 60 passos, fim. Ao reproduzir, diz "ok" ou "divergiu entre os passos X e Y", e avisa se a fase mudou. Restaurar uma foto corta a gravação naquele passo. Custo: médio.
- Prova: replay gravado jogando no Windows é reproduzido igual no Linux, pelos testes no GitHub.
- Registros (log) em memória, últimas 1000 linhas com o número do passo; o Lua anota com `jogo.registrar`; consulta pela conversa (`registros 5`). Não fazem parte do estado. Custo: baixo.
- Limite conhecido: registros só em memória; se o jogo fechar com erro grave, somem. Gravar em arquivo fica para a engine.

## Métricas automáticas (11/11/2026)
- `ferramentas/metricas.py` roda a cada envio (Windows e Linux) e localmente. Mede: documentos lidos no começo da conversa, tamanho dos arquivos, ligações entre módulos (só `fisica.cpp` vê o Jolt, só `script.cpp` vê o Lua), tempo dos testes, custo por passo e tamanho da foto. Limites no topo do arquivo. Alerta reprova o envio; aviso só informa; tempos só geram aviso (variam com a máquina). Custo: baixo.

## Protótipos depois de prontos (11/11/2026, decisão do dono)
- Não são apagados: ficam como registro executável de cada prova, e o GitHub continua testando todos a cada envio (alarme se o determinismo quebrar). A engine nasce limpa em outra pasta, reaproveitando o que eles ensinaram. Custo: baixo.

## Adiados
- Licença da própria engine: só importa se for compartilhada.
- Mods oficiais: a base fica pronta (Lua trancado); decidir no primeiro jogo.
