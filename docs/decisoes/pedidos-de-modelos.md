# Pedidos de modelos 3D (REQ)

Decisão do dono em 10/12/2026: os modelos e texturas que pedem precisão (peças de prédios, superfícies das ruas, objetos de rua) são feitos por um chat separado, o **modelador**. Assets baixados continuam entrando pelo `inbox/` (`mundo-aberto.md`). Custo: baixo (só texto; o formato pode mudar).

- **Pasta compartilhada (pedido do dono):** `docs/pedidos/`. O modelador só olha ali se há pedido novo, sem o dono levar arquivo. O `LEIAME.md` da pasta é para o modelador: o fluxo, as regras da engine (medidas, nomes, pivô, formatos, só a cor por enquanto) e o modelo de pedido. Assim cada REQ fala só do que é dele.
- **Estados** escritos no próprio REQ: aberto → em andamento (ou dúvida) → entregue → aceito ou refazer. O modelador escreve só em Perguntas, Entrega e na linha Estado; o Claude escreve o resto. Entrega em `inbox/REQ-NN/` (fora do git, como os assets do dono).
- **Conferência:** o Claude mede (nomes, tamanhos, pivô, emenda das texturas repetidas 3 × 3, triângulos) e vê no jogo antes de aceitar. Só depois copia para os assets do jogo.
- **Formato feito do zero para esta engine** (decisão do dono: não copiar o do outro projeto).
- **REQ-01: superfícies das ruas** (asfalto, terra, calçada, meio-fio, faixas pintadas). O dono pediu as ruas antes da cidade. A forma continua da engine, e o modelador faz as texturas que ela repete. Na engine falta: coordenadas de textura nas ruas (em metros, correndo ao longo da rua), mistura de dois asfaltos e faixas pintadas. Isso fica para quando a entrega chegar.
- **Depois:** REQ dos objetos de rua (postes, placas, bueiros) e REQ do kit de prédios (`predios.md`). Os dois esperam o dono dizer **que cidade é essa** (época e estilo).
