# Prédios, interiores e luz

Conversado com o dono em 09/12/2026. Plano, não implementado; entra pelas etapas da fatia (`fatia-1.md`).

## Decisões do dono
- **Prédios pelo gerador sobre um kit modular** (como no Unity), mas com arquitetura mais interessante: paredes curvas, quinas arredondadas, torres, 45°, recuos, janelas salientes, arcos. O kit atual foi feito pelo Claude no Studio e pode ser refeito. Custo: médio.
- **Decalques** (sujeira, manchas, rachaduras, placas) são parte importante. Custo: médio.
- **Mundo menor com muitos interiores** em vez de grande só de fachada. Custo: alto.
- **Luz pré-calculada (baking)** e **ciclo de dia e noite contínuo**. Custo: alto.
- **Ferramenta, não geração procedural:** o gerador roda uma vez no editor, o resultado é salvo e o dono dá o toque final. A partida não gera nada; entre partidas variam só itens e inimigos. Custo: baixo.
- **Engine para uma pessoa e para equipes:** nada novo pode supor um autor só. Custo: médio.

## Prédios
- O dono desenha a planta no chão: trechos retos e curvos (raios de 2, 4 e 6 m, pontas sempre na grade de 2 m). Escolhe estilo, andares e semente; o gerador põe as peças (térreo com loja, andares variando janela e varanda, recuo no topo, telhado com coisas), com cor e sujeira próprias do prédio.
- O resultado são peças comuns, editáveis uma a uma. O prédio guarda as escolhas (estilo, semente); "gerar de novo" refaz só o que o dono não mexeu à mão.
- Peça curva: a colisão fatia a curva em caixas retas.
- Ficha do kit novo para o Studio antes de qualquer código: lista de peças, medidas, pivô no canto, variantes por estilo.

## Interiores
Primeiro se escolhe **quem mora e o que aconteceu**; o interior sai disso (coerente, conta uma história). Tabela inicial, aberta a mudanças do dono:
- **Uso:** moradia, loja, bar, farmácia, escritório, clínica, depósito.
- **Renda:** pobre, média, rica. **Época:** antigo, anos 70, moderno.
- **Quem mora:** sozinho, casal, família com crianças, idoso, estudantes. **Interesses:** músico, leitor, mecânico, artista, gamer.
- **Jeito:** caprichoso, normal, desleixado, acumulador.
- **O que aconteceu:** habitado, fuga às pressas, saqueado, abrigo improvisado, ataque, abandonado.

Montagem em camadas: planta (cômodos por uso e renda) → móveis principais (regras de bom senso: cama na parede, sofá de frente para a TV, porta livre) → móveis secundários → miudezas (quantidade pelo jeito) → 1 a 3 objetos de história → camada do que aconteceu (bagunça, dano, saque, decalques, lâmpadas queimadas).

Contra a repetição: assets com etiquetas (renda, estado, estilo); vizinhos evitam o mesmo modelo e a mesma disposição; mesmo modelo com outra cor ou material; raridades. **Medido, não achado:** uma ferramenta gera 100 interiores e diz em texto quanto se repetiu.

Ligação com o jogo: itens pelo morador (médico, remédios); abrigos e cobertura para inimigos.

## Desenho e desempenho
- Esconder o que não se vê: na rua, interiores não são desenhados; dentro, o cômodo e os vizinhos pela porta (cômodos e passagens).
- Interior carregado perto da porta, aos poucos, sem travar.
- Muitas peças por rua: desenho em lote, medir no Steam Deck.

## Luz em camadas (ciclo contínuo)
- Sol direto e sombras: na hora (já existe).
- Luz do céu: guarda quanto céu cada ponto vê; vezes a cor do céu da hora.
- Sol que entra e rebate: calculado para ~6 horários, misturado conforme o relógio.
- Lâmpadas: camada própria, acesa à noite (queimadas no abandonado).
- Lanterna do jogador: luz na hora.
- A engine gera o segundo mapa de textura das peças (para guardar a luz); o Studio não muda o jeito de trabalhar.

## Equipe
- Conteúdo em arquivos por área ou por prédio (não um `placed.lua` único): duas pessoas não brigam no git.
- Luz pré-calculada e outros arquivos grandes gerados: fora do git, feitos por uma máquina ou ao montar o jogo.
- Guia do editor para pessoas (hoje a documentação é para o Claude).
