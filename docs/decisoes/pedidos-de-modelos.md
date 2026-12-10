# Pedidos de modelos 3D (REQ)

Decisão do dono em 10/12/2026: os modelos que pedem precisão (peças modulares de prédios, partes de rua) são feitos por um chat separado, o **modelador**. O Claude da engine escreve o pedido e o modelador entrega. Os assets baixados continuam chegando pelo `inbox/` (`mundo-aberto.md`). Custo: baixo (só texto; o formato pode mudar).

## Como funciona
1. O Claude escreve `docs/pedidos/REQ-NN.md` (número sem repetir, nunca reaproveitado) a partir do modelo abaixo e avisa o dono.
2. O dono leva o arquivo ao modelador. As dúvidas do modelador voltam pelo dono e viram uma linha "Respostas" no próprio REQ.
3. O modelador entrega em `inbox/REQ-NN/` (fora do git): os modelos e um `LEIAME.txt` dizendo o que foi feito e o que ficou diferente do pedido.
4. O Claude confere tudo por conta (medidas, pivô, nomes, encaixe na grade, peças faltando) com uma ferramenta que lê os arquivos. Ele copia o que passou para os assets do jogo e marca o REQ como **entregue** ou **refazer**, dizendo o quê e por quê.

## Regras que todo REQ repete (o modelador não conhece a engine)
- 1 unidade = 1 metro, Y para cima. Personagem de referência: 1,8 m.
- Formato FBX ou .glb, um arquivo por peça, com nome `SM_<Kit>_<Peca>_<Variante>` em inglês.
- Pivô onde o REQ mandar (peças de prédio: no canto de baixo, na grade de 2 m).
- Sem luz e sem câmera no arquivo. Materiais com nome, e cor por textura ou por cor do vértice, como o REQ disser.
- Orçamento de triângulos por peça, dito no REQ.
- A colisão é a engine que faz (caixas a partir do modelo). Não mandar colisão.

## Modelo de REQ
```
# REQ-NN: <título curto>
Estado: aberto | entregue | refazer
Para quê: <onde aparece no jogo e por quê>
Peças: <lista; para cada uma: nome, medidas em m, pivô, variantes>
Encaixe: <grade, como as peças se juntam; desenho em texto se ajudar>
Estilo: <época, referência visual em palavras, cores>
Limites: <triângulos por peça, texturas (tamanho), materiais>
Pronto quando: <o que o Claude vai medir para aceitar>
Respostas: <dúvidas do modelador e o que se decidiu>
```

## Primeiro pedido
O **kit de prédios** (`predios.md`: lista de peças, medidas, pivô no canto, variantes por estilo). Ele espera o dono dizer **que cidade é essa** (época e estilo), porque isso decide as peças.
