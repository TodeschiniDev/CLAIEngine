# Faxina periódica

Quando: por evento, não por calendário (o ritmo do projeto varia muito).
1. Ao fim de cada fase da ordem em `COBERTURA.md`.
2. Quando as métricas avisarem: mais de 20 registros no git desde a última faxina (cerca de 6 entregas).
3. Quando uma métrica de documento der aviso.

Roteiro (nessa ordem; anotar no registro do git o que mudou):
1. `DECISOES.md` fiel aos detalhes em `decisoes/`; nada dito duas vezes; linhas curtas.
2. `CLAUDE.md` curto e verdadeiro (estado, caminhos, regras).
3. `COBERTURA.md`: estados certos; tirar da ordem o que terminou.
4. READMEs dos protótipos com números e comandos certos.
5. Avisos das métricas: resolver, ou justificar por escrito em `decisoes/ferramentas.md`.
6. Memória do Claude: tirar o velho e o duplicado.
7. Código: arquivos crescendo demais, código morto, duplicação entre módulos.
8. Riscos registrados: algum virou urgente? Avisar o dono.
9. Fechar: registro "Faxina N" no git com a marca `faxina-N` (zera a contagem) e uma linha no histórico abaixo.

## Histórico
- Faxina 1 (11/11/2026, fim da fase 1): decisões em camadas, testes do p2 divididos por assunto (aviso das métricas resolvido), ordem da cobertura limpa, regra da faxina criada.
- Faxina 2 (11/11/2026, fim dos protótipos): visualizador registrado; ordem da cobertura reduzida às 4 escolhas no papel; script.cpp do p4 dividido (aviso resolvido); riscos abertos revistos, nenhum urgente.
- Faxina 4 (12/11/2026, fim do primeiro jogo): estado no CLAUDE.md (engine v0.5.1, 4 marcos); cobertura da interface e dos mods atualizada; README da engine com `src/audio/`; leitura de cor e de texto da fase reunida em `lua_support.h` (havia três cópias); maior arquivo com 240 linhas; riscos revistos, nenhum urgente (empacotar fonte e shaders para distribuir; equilíbrio do jogo nas mãos do dono pelos ajustes; cada sombra recalcula o caminho inteiro a cada passo).
- Faxina 3 (12/11/2026, fim do marco 2 do Faroleiros): menção ao SDL atualizada (entrada.cpp), estado no CLAUDE.md atualizado; código sem arquivo perto do limite (maior: video.cpp, 252); riscos revistos: nenhum urgente (cota do GitHub e caixotes fora do mapa de caminhos, ambos anotados).
