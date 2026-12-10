# Ferramentas: compilação, GitHub, métricas, protótipos

Decididas em 11/11/2026.

- Build: CMake + compilador da Microsoft (Visual Studio 18 Build Tools, já instalado no PC do dono); gcc no Linux. Scripts com saída curta: `compilar.bat` (Prompt de Comando, usado pelo dono) e `compilar.sh`. Custo: baixo.
- Bibliotecas de third_party copiadas em `third_party/` (versão no nome da pasta), registradas em `docs/LICENCAS.md`. Custo: baixo.
- GitHub privado TodeschiniDev/CLAIEngine. A cada envio: compila e testa todos os protótipos em Windows e Linux e compara as impressões digitais. Custo: baixo.
- Final de linha padronizado (`.gitattributes`: LF, exceto `.bat`). `.gitignore` sem padrões soltos como `build/`: no Windows eles casam com `Build/` de bibliotecas. Custo: baixo.
- Métricas: `tools/metrics.py`, a cada envio e antes de cada entrega. Mede documentos lidos no começo da conversa, tamanho dos arquivos, ligações entre módulos, tempo dos testes, custo por passo e tamanho da foto. Alerta reprova; aviso informa; tempos só avisam. Custo: baixo.
- Regra dos limites: um limite das métricas só sobe com uma linha neste arquivo dizendo por quê. Sem isso, a saída fácil é subir o limite em vez de resolver.
- Protótipos (decisão do dono): não são apagados; ficam como registro executável de cada prova e continuam testados a cada envio. A engine nasce limpa em outra pasta. Custo: baixo.
- Faxina periódica por evento, não por calendário: fim de fase, mais de 20 registros no git desde a última (métricas avisam) ou aviso de documento. Roteiro em `docs/FAXINA.md`; marca `faxina-N` no git zera a contagem. Custo: baixo.
- Protótipos podem duplicar código entre si (`servidor.cpp`, `rng.h`): são registros congelados. Na engine, não.
- `download.py` apaga arquivos de instruções para IAs que vêm em projetos de third_party (CLAUDE.md, AGENTS.md etc.; o SDL traz dois): são regras daquele projeto, aqui só gastariam tokens e misturariam instruções.
- Engine em `engine/` (biblioteca `claie`: `simulacao/`, `imagem/`, `aplicacao/`), montada dos protótipos; 31 testes; versões marcadas no git (`v0.1` em 11/11/2026). Jogo usa por submódulo preso à versão. Custo: médio.
- Arquivos de fase têm o fim de linha normalizado (`

` vira `
`) antes da impressão: editar no Bloco de Notas não invalida replays. Custo: baixo.
- A engine passa adiante para o jogo C++20 e `-ffp-contract=off` (desde a `v0.2`).

## Conferência mais rápida (12/11/2026, pedido do dono)
- Problema: cada conferência compilava tudo do zero (Jolt, SDL, Lua, Recast, cinco projetos): cerca de 11 minutos.
- A compilação (`build/`) e os downloads (`.downloads/`) ficam guardados entre conferências (`actions/cache`). Como o GitHub baixa o código com a data de "agora", `tools/cache_dates.py` dá uma data antiga e fixa a todos os arquivos e a data de agora só aos que mudaram desde a compilação guardada; assim o compilador refaz só o necessário.
- Segurança: sem compilação guardada, commit guardado desconhecido, biblioteca baixada nova (versões do `download.py` na chave) ou compilador novo (a versão da máquina, no Windows, ou do gcc, no Linux, entra na chave), compila do zero. A marca do commit só é gravada depois dos testes passarem.
- Envio de marca (`v0.5`, `faxina-N`) não dispara conferência: a marca aponta para um envio já conferido.
- Combinado com o dono: mudança só no jogo (arquivos Lua) pode ser entregue para ele testar sem esperar a conferência, que roda em paralelo; mudança na engine continua esperando a prova Windows × Linux antes de marcar versão.
- **Cota do GitHub (10/12/2026, escolha do dono: cortar desperdício e esperar):** plano gratuito, repositório privado, 2.000 min/mês (Windows conta em dobro); acabou em dezembro (78 conferências). Marcar versão não confere mais. **Sem cota:** a versão é marcada com os testes do Windows aqui e o aviso "sem prova Linux"; quando a cota voltar, o botão "Run workflow" (do zero) confere tudo de uma vez e o que falhar vira correção na versão seguinte. Descartados por ora: pagar excedente com teto; tornar o repositório público (decisão de negócio do dono).
- 18/11/2026 (pedido do dono): no jogo, a troca de versão da engine não joga mais fora a compilação guardada; a ferramenta olha o que mudou dentro do submódulo e recompila só isso (antes: 4 a 5 min a cada troca). Testado por `tools/test_cache_dates.py`, que roda em toda conferência da engine.
- Risco aceito: compilar só o que mudou pode esconder erro que só aparece do zero (ex.: arquivo apagado ainda usado). Remédio: o botão "Run workflow" do GitHub confere do zero, sem compilação guardada (`COMPILAR_DO_ZERO`), uma vez por fase (até 10/12/2026 toda marca `v*` fazia isso; saiu pela cota). Primeiro foi por tempo (toda segunda), trocado no mesmo dia a pedido do dono: o projeto pode ficar semanas parado, e conferir do zero código que não mudou só gasta cota.
