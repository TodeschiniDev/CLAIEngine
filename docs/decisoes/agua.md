# Água

Pedido do dono (10/12/2026): pensar em rios, lagos e mar, e transformar o mapa numa ilha.

- **A ilha já existia:** a regra do relevo (`terrain.cpp`) afunda as bordas no mar (a partir de ~0,75 da metade do lado: ~770 m do centro com `size = 2048`); o mar é plano na altura 0 e desenhado em volta. Baixadas abaixo de 0 no meio da ilha ficam cobertas pelo mesmo mar (viram lagoas). A regra **não muda**: a escultura do dono (`game/terrain/`) é somada a ela.
- **Andar na água (`v0.9.19`, decisão do dono: só até a cintura por enquanto):** antes de cada passo da física, para todo personagem (cápsula) que se move, olha 0,6 m além da borda na direção em que anda; se ali a água passa da cintura (metade da altura da cápsula) e é mais funda que onde ele está, tira só a parte do movimento que vai para o fundo (pela inclinação do chão): na beira ele desliza pela praia em vez de travar. Sem nadar, sem afogar. Arquivo `water.h` (`SEA_LEVEL`, `water_depth`, `wade`). Igual em toda máquina (alturas do terreno por contas exatas).
- **Para testar perto da água (`v0.9.20`, pedido do dono):** botão "Jogador aqui" no editor (`edit player_here` na conversa) leva o jogador ao chão no meio da tela; o início da fase não muda.
- **Depois:** nadar (quando o dono tiver as animações); carro na água (regra a decidir); lagos com nível próprio (área + altura da água); rios pela ferramenta de estrada (o traço abaixa o chão e a água desce morro abaixo); água bonita (transparência, reflexo, ondas) na rodada de acabamento.
