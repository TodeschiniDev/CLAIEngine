# REQ-04: janela quebrada (paredes externas)
Estado: aberto

Para quê: no jogo de infiltração (Fatia1), o jogador quebra o vidro de uma janela (com o cotovelo ou mergulhando por ela). A engine troca a peça inteira pela versão quebrada na hora em que o vidro quebra. Hoje o vidro faz parte da mesma malha da parede, então ele continua aparecendo inteiro depois de quebrado.

O que a engine já faz: a troca da peça, o barulho e a passagem do personagem pela abertura; a colisão é feita pela engine a partir do modelo (não mande colisão).

## Itens
1. `SM_Wall_Ext_Window_Concrete_Broken`: a mesma peça de `SM_Wall_Ext_Window_Concrete` (MEZ City Kit), mesmo tamanho (2,00 x 0,30 x 2,99 m), mesmo pivô, mesmos materiais, mesma abertura (x 0,5..1,5 m, altura 0,9..2,2 m). Muda só a janela: **sem o vidro no meio da abertura**, a moldura no lugar, e alguns cacos presos nas bordas da moldura (pontas de até uns 15 cm para dentro da abertura; o meio fica livre para passar uma pessoa). Mesmo limite de triângulos da original, mais no máximo 150 para os cacos.
2. As versões nos outros estilos de fachada, se for simples: `SM_Wall_Ext_Window_Broken` e `SM_Wall_Ext_Window_Plaster_Broken` (mesma regra). O jogo hoje usa só a de concreto: faça a 1 primeiro e entregue as outras se der.
3. Um `.txt` de cada peça no mesmo formato dos outros do kit (pode copiar o da original e trocar a linha da abertura: "Opening (window, broken, no glass)").

## Estilo
Igual à peça original: o vidro quebrado em cacos irregulares, da mesma cor do vidro de hoje.

## Pronto quando
- Os arquivos estão em `inbox/REQ-04/` com os nomes acima.
- O `asset_info` dá o mesmo tamanho da original (diferença até 1 cm) e a vitrine mostra a moldura sem o vidro no meio.
- Colocada no lugar da original, encaixa sem diferença nenhuma na parede.

## Perguntas

## Entrega

## Conferência
