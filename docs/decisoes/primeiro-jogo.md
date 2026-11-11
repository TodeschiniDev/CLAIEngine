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
- 11/11/2026: repositório privado TodeschiniDev/Faroleiros criado com a engine `v0.1`; ilha, farol e um faroleiro; 4 testes. Testes no GitHub do jogo aguardam decisão do dono sobre a chave só de leitura da engine.

## Marcos (cada um termina com algo para o dono jogar)
1. **Ilha e farol.** Ilha, farol com luz girando, névoa, dois faroleiros na mesma tela (teclado e controle). Engine: luzes e névoa, dois jogadores, criar e destruir objetos durante a partida (risco aberto), fotos de teste no escuro.
2. **As sombras.** Sombras saem do mar e caminham até o farol, desviando de caixotes. Engine: navegação Recast/Detour com prova Windows × Linux (risco aberto).
3. **Óleo e lanternas.** Barris carregáveis, nível de óleo na tela, lanterna espanta sombras. Engine: carregar objetos, texto na tela (SDL_ttf), primeiros sons (miniaudio).
4. **A noite inteira.** Anoitecer até amanhecer, ritmo das ondas de sombras, vitória e derrota, menu simples. Engine: telas em vocabulário Lua, tradução.
- Depois: rede pela Steam; mais noites; animação dos personagens (ozz).
