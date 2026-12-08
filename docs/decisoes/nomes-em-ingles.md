# Nomes em inglês no código

Decidido pelo dono em 07/12/2026 (motivo dele: padrão da indústria; uma equipe contratada, por exemplo para levar o jogo a consoles, precisa ler o código). Feito na engine `v0.6` e no Faroleiros.

## O que ficou em inglês
- Pastas e arquivos de código: `engine/src/simulation`, `graphics`, `audio`, `app`, `engine/tests`; na raiz `tools/`, `third_party/`, `.downloads/`. No jogo: `game/`, `tests/`, `src/main.cpp`, e a engine no submódulo `claiengine/`.
- Tipos, funções e variáveis do C++ (`World`, `Object`, `PhysicsWorld`, `build_scene`...).
- Vocabulário Lua das fases e a tabela `game.*`; arquivos do jogo `level.lua`, `behaviors.lua`, `tuning.lua`.
- Comandos da conversa (`where`, `objects`, `path`, `step`, `input`, `log`, `sounds`, `screen`, `menu`, `photo`...), formato do replay e modos dos testes (`--fingerprint`, `--differences`, `--update-photos`, `--record-example`, `--measure`).
- Nomes de objetos, comportamentos, valores, sons e ajustes do Faroleiros (`keeper_1`, `lighthouse_lamp`, `oil`, `FADE_TIME`...).

## O que continua em português
- Documentos (`docs/`, `CLAUDE.md`, READMEs), conversa com o dono, mensagens de commit.
- Textos do jogo (passam por `strings{}`, com pt e en) e os comentários do `tuning.lua`, que o dono lê.
- Por enquanto: comentários do código, mensagens de erro e as ferramentas em Python por dentro. Viram inglês quando o arquivo for mexido (faxina confere).
- Scripts que o dono roda: `compilar.bat`, `jogar.bat`, `ajustar.bat`.
- Protótipos (`prototipos/`): prova congelada; só os caminhos das pastas renomeadas mudaram.

## Glossário (principais)
| Antes | Agora | | Antes | Agora |
|---|---|---|---|---|
| fase | level | | impressão | fingerprint |
| comportamento | behavior | | foto (do mundo) | snapshot |
| passo | step | | foto (imagem) | photo |
| objeto | object | | gravação | recording |
| mundo | world | | registro | events / log |
| física | physics (`PhysicsWorld`) | | ajustes | tuning |
| caixa, esfera, chão | box, sphere, ground | | farol (feixe) | beacon |
| luz | light | | painel | panel |
| enfeite | attachment | | tela (camada 2D) | overlay |
| entrada | input | | sorteio | rng / random |
| valor | value | | rumo / perto | heading / nearby |

Impressões da física mudaram (os nomes dos objetos entram nelas); a matemática e as fotos ficaram idênticas.
