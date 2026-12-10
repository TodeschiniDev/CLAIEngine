# Pedidos de modelos 3D (REQ)

Decisão do dono em 10/12/2026: os modelos e texturas que pedem precisão (peças de prédios, superfícies das ruas, objetos de rua) são feitos por um chat separado, o **modelador**. Assets baixados continuam entrando pelo `inbox/` (`mundo-aberto.md`). Custo: baixo (só texto; o formato pode mudar).

- **Pasta compartilhada (pedido do dono):** `docs/pedidos/`. O modelador só olha ali se há pedido novo, sem o dono levar arquivo. O `LEIAME.md` da pasta é para o modelador: o fluxo, as regras da engine (medidas, nomes, pivô, formatos, só a cor por enquanto) e o modelo de pedido. Assim cada REQ fala só do que é dele.
- **Estados** escritos no próprio REQ: aberto → em andamento (ou dúvida) → entregue → aceito ou refazer. O modelador escreve só em Perguntas, Entrega e na linha Estado; o Claude escreve o resto. Entrega em `inbox/REQ-NN/` (fora do git, como os assets do dono).
- **Conferência:** o Claude mede (nomes, tamanhos, pivô, emenda das texturas repetidas 3 × 3, triângulos) e vê no jogo antes de aceitar. Só depois copia para os assets do jogo.
- **Formato feito do zero para esta engine** (decisão do dono: não copiar o do outro projeto).
- **Estilo (dono, 10/12/2026): cidade moderna e realista.** Troca o "estilizado" do começo: o modelador estilizado não ficou bom, e há muitas texturas de foto livres. Só licença CC0, com a origem escrita na Entrega; os originais ficam em `inbox/REQ-NN/fonte/`.
- **REQ-01: superfícies das ruas**, aceito em 10/12/2026 (fotos CC0 do ambientCG, mais mapas `_N`). A forma das ruas continua da engine. **No jogo desde `v0.9.25`** (`road_look.cpp`): as imagens ficam em `assets/roads/` do jogo (fora do git; sem elas, a cor de antes). Repetem em metros do mundo: asfalto e terra a cada 4 m ao longo da rua (nos encontros, na grade do mundo), calçada de **bloquinhos** a cada 2 m na grade do mundo (as juntas do concreto ficariam tortas nas ruas em diagonal), meio-fio em pé a cada 1 m. Falta: mistura dos dois asfaltos, faixas pintadas (a engine ainda não desenha transparência) e os mapas `_N` (relevo).
- **REQ-02: objetos de rua** (poste, semáforo, placas sem texto, lixeira, banco, hidrante, balizador, bueiro, abrigo de ônibus), aberto em 10/12/2026.
- **Depois:** o kit de prédios (`predios.md`), já no estilo moderno.
