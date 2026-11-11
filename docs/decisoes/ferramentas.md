# Ferramentas: compilação, GitHub, métricas, protótipos

Decididas em 11/11/2026.

- Build: CMake + compilador da Microsoft (Visual Studio 18 Build Tools, já instalado no PC do dono); gcc no Linux. Scripts com saída curta: `compilar.bat` (Prompt de Comando, usado pelo dono) e `compilar.sh`. Custo: baixo.
- Bibliotecas de terceiros copiadas em `terceiros/` (versão no nome da pasta), registradas em `docs/LICENCAS.md`. Custo: baixo.
- GitHub privado TodeschiniDev/CLAIEngine. A cada envio: compila e testa todos os protótipos em Windows e Linux e compara as impressões digitais. Custo: baixo.
- Final de linha padronizado (`.gitattributes`: LF, exceto `.bat`). `.gitignore` sem padrões soltos como `build/`: no Windows eles casam com `Build/` de bibliotecas. Custo: baixo.
- Métricas: `ferramentas/metricas.py`, a cada envio e antes de cada entrega. Mede documentos lidos no começo da conversa, tamanho dos arquivos, ligações entre módulos, tempo dos testes, custo por passo e tamanho da foto. Alerta reprova; aviso informa; tempos só avisam. Custo: baixo.
- Regra dos limites: um limite das métricas só sobe com uma linha neste arquivo dizendo por quê. Sem isso, a saída fácil é subir o limite em vez de resolver.
- Protótipos (decisão do dono): não são apagados; ficam como registro executável de cada prova e continuam testados a cada envio. A engine nasce limpa em outra pasta. Custo: baixo.
- Faxina periódica por evento, não por calendário: fim de fase, mais de 20 registros no git desde a última (métricas avisam) ou aviso de documento. Roteiro em `docs/FAXINA.md`; marca `faxina-N` no git zera a contagem. Custo: baixo.
- Protótipos podem duplicar código entre si (`servidor.cpp`, `sorteio.h`): são registros congelados. Na engine, não.
- `baixar.py` apaga arquivos de instruções para IAs que vêm em projetos de terceiros (CLAUDE.md, AGENTS.md etc.; o SDL traz dois): são regras daquele projeto, aqui só gastariam tokens e misturariam instruções.
- Engine em `engine/` (biblioteca `claie`: `simulacao/`, `imagem/`, `aplicacao/`), montada dos protótipos; 31 testes; versões marcadas no git (`v0.1` em 11/11/2026). Jogo usa por submódulo preso à versão. Custo: médio.
- Arquivos de fase têm o fim de linha normalizado (`
` vira `
`) antes da impressão: editar no Bloco de Notas não invalida replays. Custo: baixo.
- Pendente para `v0.2`: a engine passar adiante para o jogo a versão do C++ e o `-ffp-contract=off` (hoje o jogo repete na mão).
