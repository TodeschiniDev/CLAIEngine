# Fundação: propósito, linguagens, plataformas, um jogador, bibliotecas, dados, processo

Decididas em 11/11/2026, na conversa de pesquisa iniciada no projeto bússola.

## Propósito
- Engine feita para o Claude criar jogos com o dono: tudo em texto, testes automáticos sem tela, fotos sob demanda, replay de partidas, perguntas ao jogo rodando. Não compete em recursos com Godot/Unity; o diferencial é o jeito de trabalhar.
- ~~Porte-alvo: de A Short Hike a Death's Door.~~ Mudou em 07/12/2026 (decisão do dono): a engine se especializa em **ação em terceira pessoa em mundo aberto de porte médio** (lutar, atirar, dirigir, explorar; inspiração GTA e Metal Gear, sem o escopo deles). O Claude faz o código e as **ferramentas** (terreno, fase, cidade...), que o dono e o Claude usam igual; o dono traz os assets e monta o conteúdo. A blocagem do protótipo é trocada pelo asset final sem refazer regras. O núcleo continua genérico; a especialização é uma camada por cima. Fora: escala de Breath of the Wild ou GTA (conteúdo e teste de centenas de pessoas), visual realista.
- É também um experimento do dono: uma engine feita para IA rende mais que o Unity (pensado para humanos)? O dono desenvolve outro projeto em Unity com o Claude; medir e comparar a cada marco.
- Escopo: engine para vários jogos; cada jogo em repositório próprio. Algo só entra na engine quando dois jogos precisarem. Custo: médio.

## Linguagens
- Núcleo em C++ (desempenho, padrão da indústria). Custo: alto.
- Lógica dos jogos em Lua 5.4 padrão: sem LuaJIT (proibido em consoles, porta entreaberta) e "trancado" (sem relógio, arquivos ou qualquer coisa não determinística). Custo: alto.
- Sem linguagem própria: o Claude não tem treinamento nela e reaprenderia a cada conversa.
- Mini-linguagens para conteúdo (fases, comportamentos, regras) como vocabulário dentro da sintaxe Lua, com manual de meia página e erros que ensinam (ex.: `sala { 10, 8, port = "norte" }`). Custo: médio.

## Plataformas
- PC/Steam: Windows, Linux, Steam Deck; Mac se fizer sentido. Custo: médio.
- Consoles: descartados (empresa, aprovação, kits, contratos). Cuidados baratos mantidos: camadas de plataforma separadas, licenças permissivas (MIT/BSD/zlib/Apache 2.0, nada de GPL), controle como entrada principal.
- Steam Deck também roda a versão de Windows pelo Proton (pesquisa do dono, 07/12/2026): plano B se a versão de Linux der problema no aparelho. Usamos Vulkan direto, então o Proton quase não traduz nada.
- Máquina de referência de desempenho: Steam Deck. Custo: baixo. O dono não tem um; pode pegar emprestado no futuro (11/11/2026). Ao conseguir: rodar testes, `--medir` e a janela do protótipo 3.

## Um jogador (decisão do dono)
- Multijogador pela rede: fora de agora (07/12/2026), para ganhar velocidade num jogo de mundo aberto (atraso no tiro, várias regiões carregadas). **Adiado, não descartado** (09/12/2026): não fechar a porta de um cooperativo online de 2 a 4 (rollback sobre o determinismo). A dois na mesma tela continua possível (o Faroleiros usa).
- Mantidos: simulação separada da imagem e estado inteiro copiável e restaurável rápido. Agora servem a saves, replays, voltar no tempo e aos robôs que jogam. Custo: alto.

## Simulação
- Determinismo total: passo de tempo fixo, sorteio com semente, funções matemáticas próprias, física Jolt no modo determinístico entre plataformas. Teste a cada versão: Windows e Linux chegam ao mesmo resultado. Custo: alto.
- Sem multijogador, o determinismo continua (07/12/2026): é o que faz uma partida gravada se repetir idêntica, base dos robôs que jogam, de reproduzir defeitos do dono e de voltar no tempo. A igualdade Windows × Linux já está paga e é conferida sozinha; afrouxá-la fecharia a porta do cooperativo online: avisar o dono antes.
- Cena: objetos com componentes; os dados ficam no C++; o Lua só define comportamento, sem estado próprio (garante a cópia do estado). Iteração em ordem definida (nunca depender da ordem do `pairs`). Custo: alto.

## Bibliotecas
- SDL3: janela, controle, som e vídeo (SDL_GPU sobre Vulkan, DirectX 12 e Metal). Custo: alto.
- Jolt Physics: física. Custo: médio.
- Adicionar biblioteca só com licença permissiva e registrada em `docs/LICENCAS.md`.

## Dados
- Saves e fases com número de versão e migração (modelo: `migrar()` do bússola). Custo: alto.
- Cada jogo fixa a versão da engine que usa. Custo: médio.

## Processo
- Lista de cobertura (`docs/COBERTURA.md`), registro de decisões com custo de voltar atrás, revisor com contexto novo, pré-morte, protótipo descartável cedo.
- Versões de faxina periódicas; documentação em camadas (resumo sempre lido, detalhes sob demanda, histórico no git).

## Adiados
- Licença da própria engine: só importa se for compartilhada.
- Mods oficiais: a base fica pronta (Lua trancado); decidir no primeiro jogo.
