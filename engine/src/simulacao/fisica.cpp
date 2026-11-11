#include "fisica.h"
#include <stdexcept>
#include <string>

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/StateRecorderImpl.h>
#include <Jolt/RegisterTypes.h>

namespace {

// Duas camadas: parado (chao, paredes) e movel. Parado nao colide com parado.
constexpr JPH::ObjectLayer PARADO = 0, MOVEL = 1;

class CamadasBP final : public JPH::BroadPhaseLayerInterface {
public:
    JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer c) const override { return JPH::BroadPhaseLayer(JPH::uint8(c)); }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer) const override { return "camada"; }
#endif
};

class ObjetoVsBP final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer o, JPH::BroadPhaseLayer b) const override {
        return o == MOVEL || b.GetValue() == MOVEL;
    }
};

class ObjetoVsObjeto final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override { return a == MOVEL || b == MOVEL; }
};

bool iniciar_jolt() {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();
    return true;
}

JPH::BodyID corpo_id(uint32_t c) { return JPH::BodyID(c); }

}  // namespace

struct Fisica::Dados {
    JPH::TempAllocatorImpl temporario{16 * 1024 * 1024};
    JPH::JobSystemSingleThreaded tarefas{JPH::cMaxPhysicsJobs};
    CamadasBP camadas;
    ObjetoVsBP objeto_vs_bp;
    ObjetoVsObjeto objeto_vs_objeto;
    JPH::PhysicsSystem sistema;
};

Fisica::Fisica() { reiniciar(); }

void Fisica::reiniciar() {
    static bool iniciado = iniciar_jolt();
    (void)iniciado;
    d = std::make_unique<Dados>();
    d->sistema.Init(MAX_CORPOS, 0, 8192, 8192, d->camadas, d->objeto_vs_bp, d->objeto_vs_objeto);
}

Fisica::~Fisica() = default;

void Fisica::remover(uint32_t c) {
    JPH::BodyInterface& bi = d->sistema.GetBodyInterface();
    bi.RemoveBody(corpo_id(c));
    bi.DestroyBody(corpo_id(c));
}

uint32_t Fisica::criar(Forma f, double tamanho, Vetor p, bool movel, uint32_t indice) {
    float t = float(tamanho);
    JPH::RefConst<JPH::Shape> forma;
    if (f == Forma::esfera) forma = new JPH::SphereShape(t);
    else forma = new JPH::BoxShape(JPH::Vec3::sReplicate(t), t < 0.05f ? t : 0.05f);
    JPH::BodyCreationSettings s(forma, JPH::RVec3(float(p.x), float(p.y), float(p.z)), JPH::Quat::sIdentity(),
                                movel ? JPH::EMotionType::Dynamic : JPH::EMotionType::Static, movel ? MOVEL : PARADO);
    JPH::BodyInterface& bi = d->sistema.GetBodyInterface();
    JPH::Body* corpo = bi.CreateBodyWithID(JPH::BodyID(indice), s);
    if (!corpo) throw std::runtime_error("corpo " + std::to_string(indice) + " ja existe ou passou do limite");
    bi.AddBody(corpo->GetID(), movel ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    return corpo->GetID().GetIndexAndSequenceNumber();
}

void Fisica::passo(double segundos) { d->sistema.Update(float(segundos), 1, &d->temporario, &d->tarefas); }

Vetor Fisica::posicao(uint32_t c) const {
    JPH::RVec3 p = d->sistema.GetBodyInterface().GetCenterOfMassPosition(corpo_id(c));
    return {p.GetX(), p.GetY(), p.GetZ()};
}

Vetor Fisica::velocidade(uint32_t c) const {
    JPH::Vec3 v = d->sistema.GetBodyInterface().GetLinearVelocity(corpo_id(c));
    return {v.GetX(), v.GetY(), v.GetZ()};
}

void Fisica::rotacao(uint32_t c, float q[4]) const {
    JPH::Quat r = d->sistema.GetBodyInterface().GetRotation(corpo_id(c));
    q[0] = r.GetX(), q[1] = r.GetY(), q[2] = r.GetZ(), q[3] = r.GetW();
}

void Fisica::impulso(uint32_t c, Vetor v) {
    d->sistema.GetBodyInterface().AddLinearVelocity(corpo_id(c), JPH::Vec3(float(v.x), float(v.y), float(v.z)));
}

void Fisica::posicionar(uint32_t c, Vetor p) {
    JPH::BodyInterface& bi = d->sistema.GetBodyInterface();
    bi.SetPositionAndRotation(corpo_id(c), JPH::RVec3(float(p.x), float(p.y), float(p.z)), JPH::Quat::sIdentity(),
                              JPH::EActivation::Activate);
    bi.SetLinearAndAngularVelocity(corpo_id(c), JPH::Vec3::sZero(), JPH::Vec3::sZero());
}

bool Fisica::apoiado(uint32_t c, double meia_altura) const {
    JPH::RVec3 origem = d->sistema.GetBodyInterface().GetCenterOfMassPosition(corpo_id(c));
    JPH::RRayCast raio{origem, JPH::Vec3(0, -float(meia_altura + 0.1), 0)};
    JPH::RayCastResult acerto;
    return d->sistema.GetNarrowPhaseQuery().CastRay(raio, acerto, {}, {}, JPH::IgnoreSingleBodyFilter(corpo_id(c)));
}

bool Fisica::dormindo(uint32_t c) const { return !d->sistema.GetBodyInterface().IsActive(corpo_id(c)); }

std::string Fisica::salvar() const {
    JPH::StateRecorderImpl gravador;
    d->sistema.SaveState(gravador);
    return gravador.GetData();
}

bool Fisica::restaurar(const std::string& bytes) {
    JPH::StateRecorderImpl gravador;
    gravador.WriteBytes(bytes.data(), bytes.size());
    return d->sistema.RestoreState(gravador);
}
