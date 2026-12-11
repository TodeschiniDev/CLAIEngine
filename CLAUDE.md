# CLAIEngine — instruções para o Claude

Engine de jogos 3D feita para o Claude trabalhar com eficiência (economia de tokens, testes sem tela, tudo em texto). O dono (Rodrigo) NÃO é programador e delegou as decisões técnicas ao Claude; decisões dele: um jogador só (multijogador adiado, porta aberta); engine especializada em ação em terceira pessoa em mundo aberto, com ferramentas para ele criar o conteúdo e assets trazidos por ele. Estado (10/12/2026): engine em `engine/` (`v0.9.33`, código em inglês); Faroleiros entregue; fatia jogável em `Fatia1` (repositórios ao lado); fase 2 em planejamento, itens ABERTOS em `docs/COBERTURA.md`; protótipos em `prototipos/` (p5 = mundo aberto com o personagem animado e o editor); bibliotecas em `third_party/`, as grandes por `python tools/download.py`; assets do dono em `inbox/`, fora do git; pedidos ao chat modelador e dele à engine em `docs/pedidos/` (`LEIAME.md`).

## Leia primeiro
- `docs/DECISOES.md`: resumo das decisões, com o custo de voltar atrás. Não contrarie sem avisar o dono. Detalhes em `docs/decisoes/<assunto>.md`: leia só o do assunto em pauta.
- `docs/COBERTURA.md`: lista de tudo que a arquitetura precisa cobrir. Cada item: decidido, adiado (com motivo) ou descartado. Nunca "não pensado".
- Sob demanda: `docs/LICENCAS.md` (código de third_party), README de cada protótipo.

## Como conversar
- Português do Brasil, linguagem simples, sem jargão desnecessário. Datas dd/mm/aaaa.
- O dono testa jogando: diga exatamente o que testar e o que observar (você não vê a tela dele).

## Fluxo de trabalho
1. Antes de código, dê um parecer: "Sem ressalvas" (e faça) ou "Ressalvas" (problema, recomendação, o que muda) e espere a decisão.
2. Toda entrega: testes passando, `python tools/metrics.py` sem alerta, registro no git, decisão nova com uma linha em `docs/DECISOES.md` e o detalhe em `docs/decisoes/`.
3. Avise por conta própria: ao fim de cada tarefa, aponte riscos de arquitetura, organização ou custo que notou, mesmo fora do pedido. Só registre; não implemente sem decisão.
4. Ao fim de cada etapa de planejamento, responda "o que o dono não perguntou e deveria ter perguntado?".
5. Faxina por evento (fim de fase, aviso das métricas): roteiro em `docs/FAXINA.md`.

## Regras para economizar tokens (valem para todo o projeto)
- Arquivos pequenos, um assunto por arquivo. Módulos só conversam por interfaces pequenas.
- Este arquivo fica curto: o histórico vai para `docs/DECISOES.md` e para o git, nunca para cá.
- Saída de testes e ferramentas: curta quando passa ("312 ok"), só o essencial quando falha.
- Perguntar ao jogo em vez de despejar estado; imagens só quando necessário, pequenas ou recortadas.

## Git
- Autor: Rodrigo (o mesmo do repositório bússola). Mensagem do commit via arquivo (`git commit -F`).
- GitHub: TodeschiniDev/CLAIEngine (público desde 10/12/2026, sem licença; nunca registrar senha, chave ou dado pessoal; e-mail dos registros: o privado do GitHub). Cada envio roda os testes em Windows e Linux e compara o determinismo.
- Comandos para o dono: Prompt de Comando (cmd), testados antes.
