// Testes de valores guardados nos objetos (jogo.valor / jogo.definir / valores = {...}).
#include "apoio.h"

namespace {

// O tanque gasta 1 de oleo por passo e anota quando secar.
const char* TANQUE = R"(
comportamento("tanque", function(eu)
  local oleo = jogo.valor(eu, "oleo")
  if oleo > 0 then jogo.definir(eu, "oleo", oleo - 1) end
  if oleo == 1 then jogo.definir(eu, "estado", "seco") end
  if jogo.valor(eu, "nao_existe", 7) ~= 7 then error("padrao errado") end
end)
chao {}
caixa { nome = "tanque", y = 0.5, parado = true, comportamento = "tanque", valores = { oleo = 3, cor_nome = "azul" } }
)";

void preparar(Jogo& j, const char* fase = TANQUE) {
    j.scripts.rodar_texto(fase, "tanque.lua", j.mundo);
    j.mundo.carregando = false;
}

}  // namespace

void testes_valores() {
    teste("valores nascem com o objeto e mudam no passo", [] {
        Jogo j;
        preparar(j);
        checar(contem(responder(j, "onde tanque"), "oleo=3"), responder(j, "onde tanque"));
        for (int i = 0; i < 5; i++) avancar_um(j);
        std::string r = responder(j, "onde tanque");
        checar(contem(r, "oleo=0") && contem(r, "estado=seco") && contem(r, "cor_nome=azul"), r);
    });
    teste("valores entram na foto e na impressao", [] {
        Jogo j;
        preparar(j);
        Foto f = fotografar(j.mundo);
        uint64_t antes = impressao(j.mundo);
        avancar_um(j);
        Objeto* t = achar(j.mundo, "tanque");
        checar(t->valores["oleo"].numero == 2, "oleo nao baixou");
        restaurar(j.mundo, f);
        checar(achar(j.mundo, "tanque")->valores["oleo"].numero == 3, "restaurar nao voltou o valor");
        checar(impressao(j.mundo) == antes, "impressao mudou ao restaurar");
        achar(j.mundo, "tanque")->valores["oleo"].numero = 4;
        checar(impressao(j.mundo) != antes, "impressao nao ve o valor");
    });
    teste("definir nil apaga; valor invalido da erro claro", [] {
        Jogo j;
        preparar(j, "comportamento('x', function(eu) jogo.definir(eu, 'a', nil) jogo.definir(eu, 'b', {}) end) "
                    "chao {} caixa { nome = 'x', y = 0.5, comportamento = 'x', valores = { a = 1 } }");
        std::string e = erro_de([&] { avancar_um(j); });
        checar(contem(e, "valor 'b' precisa ser numero ou texto"), e);
        checar(achar(j.mundo, "x")->valores.count("a") == 0, "nil nao apagou");
    });
}
