#include <algorithm>
#include "physics.h"
#include <stdexcept>
#include <string>

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemSingleThreaded.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Body/BodyFilter.h>
#include <Jolt/Physics/Collision/CastResult.h>
#include <Jolt/Physics/Collision/CollisionCollectorImpl.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <Jolt/Physics/Collision/RayCast.h>
#include <Jolt/Physics/Collision/ShapeCast.h>
#include <Jolt/Physics/Collision/TransformedShape.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/HeightFieldShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>
#include <Jolt/Physics/Collision/Shape/StaticCompoundShape.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/StateRecorderImpl.h>
#include <Jolt/RegisterTypes.h>

namespace {

// Two layers: static (ground, walls) and moving. Static doesn't collide with static. GHOST: a mover body that
// collides with nothing for a while (a character climbing over a barrier); rays still hit it. AIRY: still, touched by nothing,
// and rays pass too (tall grass).
constexpr JPH::ObjectLayer NON_MOVING = 0, MOVING = 1, GHOST = 2, AIRY = 3;

struct NotAiry final : JPH::ObjectLayerFilter {
    bool ShouldCollide(JPH::ObjectLayer l) const override { return l != AIRY; }
};

class BPLayers final : public JPH::BroadPhaseLayerInterface {
public:
    JPH::uint GetNumBroadPhaseLayers() const override { return 2; }
    JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer c) const override {
        return JPH::BroadPhaseLayer(JPH::uint8(c == GHOST ? MOVING : c == AIRY ? NON_MOVING : c));
    }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer) const override { return "camada"; }
#endif
};

class ObjectVsBP final : public JPH::ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer o, JPH::BroadPhaseLayer b) const override {
        return o != GHOST && o != AIRY && (o == MOVING || b.GetValue() == MOVING);
    }
};

class ObjectVsObject final : public JPH::ObjectLayerPairFilter {
public:
    bool ShouldCollide(JPH::ObjectLayer a, JPH::ObjectLayer b) const override {
        return a < GHOST && b < GHOST && (a == MOVING || b == MOVING);
    }
};

// A character pressed against a wall does not hold on to it: friction is for what it stands on. Behaviors set its speed
// each step, so walking into a wall in the air pushed hard enough to hang there (owner, 16/12/2026).
class SlipperyWalls final : public JPH::ContactListener {
    static bool character(const JPH::Body& b) { return b.GetShape()->GetSubType() == JPH::EShapeSubType::Capsule; }
    void OnContactAdded(const JPH::Body& a, const JPH::Body& b, const JPH::ContactManifold& m, JPH::ContactSettings& s) override {
        if ((character(a) || character(b)) && JPH::abs(m.mWorldSpaceNormal.GetY()) < 0.5f) s.mCombinedFriction = 0;  // steeper than 60 degrees
    }
    void OnContactPersisted(const JPH::Body& a, const JPH::Body& b, const JPH::ContactManifold& m, JPH::ContactSettings& s) override { OnContactAdded(a, b, m, s); }
};

bool init_jolt() {
    JPH::RegisterDefaultAllocator();
    JPH::Factory::sInstance = new JPH::Factory();
    JPH::RegisterTypes();
    return true;
}

JPH::BodyID body_id(uint32_t c) { return JPH::BodyID(c); }

}  // namespace

struct PhysicsWorld::Impl {
    JPH::TempAllocatorImpl temp{16 * 1024 * 1024};
    JPH::JobSystemSingleThreaded tasks{JPH::cMaxPhysicsJobs};
    BPLayers layers;
    ObjectVsBP object_vs_bp;
    ObjectVsObject object_vs_object;
    SlipperyWalls contacts;
    JPH::PhysicsSystem reference_fn;
};

PhysicsWorld::PhysicsWorld() { clear_all(); }

void PhysicsWorld::clear_all() {
    [[maybe_unused]] static bool started = init_jolt();
    d = std::make_unique<Impl>();
    d->reference_fn.Init(MAX_BODIES, 0, 8192, 8192, d->layers, d->object_vs_bp, d->object_vs_object);
    d->reference_fn.SetContactListener(&d->contacts);
}

PhysicsWorld::~PhysicsWorld() = default;

void PhysicsWorld::remove_body(uint32_t c) {
    JPH::BodyInterface& bi = d->reference_fn.GetBodyInterface();
    bi.RemoveBody(body_id(c));
    bi.DestroyBody(body_id(c));
}

uint32_t PhysicsWorld::create(ShapeKind f, double size, Vector3 p, bool movable, uint32_t index, double radius, double yaw,
                              double half_x, double half_z) {
    float t = float(size);
    JPH::RefConst<JPH::Shape> shape;
    if (f == ShapeKind::sphere) shape = new JPH::SphereShape(t);
    else if (f == ShapeKind::capsule) shape = new JPH::CapsuleShape(float(size - radius), float(radius));
    else {
        const float hx = half_x > 0 ? float(half_x) : t, hz = half_z > 0 ? float(half_z) : t;
        const float least = std::min(t, std::min(hx, hz));
        shape = new JPH::BoxShape(JPH::Vec3(hx, t, hz), least < 0.05f ? least : 0.05f);
    }
    const JPH::Quat turn = yaw == 0 ? JPH::Quat::sIdentity() : JPH::Quat::sRotation(JPH::Vec3::sAxisY(), float(yaw));
    JPH::BodyCreationSettings s(shape, JPH::RVec3(float(p.x), float(p.y), float(p.z)), turn,
                                movable ? JPH::EMotionType::Dynamic : JPH::EMotionType::Static, movable ? MOVING : NON_MOVING);
    if (f == ShapeKind::capsule) {  // a character: stands up, only moves (the behavior sets its velocity)
        s.mAllowedDOFs = JPH::EAllowedDOFs::TranslationX | JPH::EAllowedDOFs::TranslationY | JPH::EAllowedDOFs::TranslationZ;
        s.mFriction = 0.1f;
    }
    // Small and loose (a thrown stone): checked along its whole way each step, or it goes through thin ground;
    if (movable && f != ShapeKind::capsule && t < 0.15f)  // no air drag either: it lands where the shown path ends
        s.mMotionQuality = JPH::EMotionQuality::LinearCast, s.mLinearDamping = 0;
    JPH::BodyInterface& bi = d->reference_fn.GetBodyInterface();
    JPH::Body* body = bi.CreateBodyWithID(JPH::BodyID(index), s);
    if (!body) throw std::runtime_error("corpo " + std::to_string(index) + " ja existe ou passou do limite");
    bi.AddBody(body->GetID(), movable ? JPH::EActivation::Activate : JPH::EActivation::DontActivate);
    return body->GetID().GetIndexAndSequenceNumber();
}

namespace {

// A still body made of 'r' at p, turned by yaw.
uint32_t add_still(JPH::BodyInterface& bi, const JPH::Shape::ShapeResult& r, Vector3 p, double yaw, uint32_t index) {
    if (r.HasError()) throw std::runtime_error(std::string("forma recusada pela fisica: ") + r.GetError().c_str());
    const JPH::Quat turn = yaw == 0 ? JPH::Quat::sIdentity() : JPH::Quat::sRotation(JPH::Vec3::sAxisY(), float(yaw));
    JPH::BodyCreationSettings s(r.Get(), JPH::RVec3(float(p.x), float(p.y), float(p.z)), turn, JPH::EMotionType::Static, NON_MOVING);
    JPH::Body* body = bi.CreateBodyWithID(JPH::BodyID(index), s);
    if (!body) throw std::runtime_error("corpo " + std::to_string(index) + " ja existe ou passou do limite");
    bi.AddBody(body->GetID(), JPH::EActivation::DontActivate);
    return body->GetID().GetIndexAndSequenceNumber();
}

}  // namespace

uint32_t PhysicsWorld::create_mesh(const std::vector<float>& points, const std::vector<uint32_t>& triangles, double scale,
                                   Vector3 p, double yaw, uint32_t index) {
    JPH::VertexList v;
    for (size_t i = 0; i + 2 < points.size(); i += 3)
        v.push_back(JPH::Float3(float(points[i] * scale), float(points[i + 1] * scale), float(points[i + 2] * scale)));
    JPH::IndexedTriangleList t;
    for (size_t i = 0; i + 2 < triangles.size(); i += 3) t.push_back(JPH::IndexedTriangle(triangles[i], triangles[i + 1], triangles[i + 2]));
    JPH::MeshShapeSettings ms(std::move(v), std::move(t));
    return add_still(d->reference_fn.GetBodyInterface(), ms.Create(), p, yaw, index);
}

uint32_t PhysicsWorld::create_boxes(const std::vector<float>& boxes, double scale, Vector3 p, double yaw, uint32_t index) {
    JPH::StaticCompoundShapeSettings cs;
    for (size_t i = 0; i + 5 < boxes.size(); i += 6) {
        const JPH::Vec3 half(float(boxes[i + 3] * scale), float(boxes[i + 4] * scale), float(boxes[i + 5] * scale));
        const float least = std::min(half.GetX(), std::min(half.GetY(), half.GetZ()));
        cs.AddShape(JPH::Vec3(float(boxes[i] * scale), float(boxes[i + 1] * scale), float(boxes[i + 2] * scale)),
                    JPH::Quat::sIdentity(), new JPH::BoxShape(half, least < 0.05f ? least : 0.05f));
    }
    return add_still(d->reference_fn.GetBodyInterface(), cs.Create(), p, yaw, index);
}

void PhysicsWorld::step(double seconds) { d->reference_fn.Update(float(seconds), 1, &d->temp, &d->tasks); }

Vector3 PhysicsWorld::position(uint32_t c) const {
    // The body's place, not its center of mass: they differ for a piece made of boxes (StaticCompoundShape).
    JPH::RVec3 p = d->reference_fn.GetBodyInterface().GetPosition(body_id(c));
    return {p.GetX(), p.GetY(), p.GetZ()};
}

Vector3 PhysicsWorld::velocity(uint32_t c) const {
    JPH::Vec3 v = d->reference_fn.GetBodyInterface().GetLinearVelocity(body_id(c));
    return {v.GetX(), v.GetY(), v.GetZ()};
}

void PhysicsWorld::rotation(uint32_t c, float q[4]) const {
    JPH::Quat r = d->reference_fn.GetBodyInterface().GetRotation(body_id(c));
    q[0] = r.GetX(), q[1] = r.GetY(), q[2] = r.GetZ(), q[3] = r.GetW();
}

void PhysicsWorld::impulse(uint32_t c, Vector3 v) {
    d->reference_fn.GetBodyInterface().AddLinearVelocity(body_id(c), JPH::Vec3(float(v.x), float(v.y), float(v.z)));
}

void PhysicsWorld::slide(uint32_t c, Vector3 p) {
    JPH::BodyInterface& bi = d->reference_fn.GetBodyInterface();
    bi.SetPosition(body_id(c), JPH::RVec3(float(p.x), float(p.y), float(p.z)), JPH::EActivation::DontActivate);
    JPH::AABox around = bi.GetTransformedShape(body_id(c)).GetWorldSpaceBounds();
    around.ExpandBy(JPH::Vec3::sReplicate(0.1f));
    bi.ActivateBodiesInAABox(around, {}, {});  // who sleeps against it feels it
}

void PhysicsWorld::place(uint32_t c, Vector3 p) {
    JPH::BodyInterface& bi = d->reference_fn.GetBodyInterface();
    bi.SetPositionAndRotation(body_id(c), JPH::RVec3(float(p.x), float(p.y), float(p.z)), JPH::Quat::sIdentity(),
                              JPH::EActivation::Activate);
    bi.SetLinearAndAngularVelocity(body_id(c), JPH::Vec3::sZero(), JPH::Vec3::sZero());
}

bool PhysicsWorld::grounded(uint32_t c, double half_height) const {
    JPH::RVec3 origin = d->reference_fn.GetBodyInterface().GetCenterOfMassPosition(body_id(c));
    JPH::RRayCast radius{origin, JPH::Vec3(0, -float(half_height + 0.1), 0)};
    JPH::RayCastResult fix;
    return d->reference_fn.GetNarrowPhaseQuery().CastRay(radius, fix, {}, NotAiry(), JPH::IgnoreSingleBodyFilter(body_id(c)));
}

double PhysicsWorld::ground_gap(uint32_t c, double half_height, double reach) const {
    JPH::RVec3 origin = d->reference_fn.GetBodyInterface().GetCenterOfMassPosition(body_id(c));
    const float length = float(half_height + reach);
    JPH::RRayCast down{origin, JPH::Vec3(0, -length, 0)};
    JPH::RayCastResult hit;
    if (!d->reference_fn.GetNarrowPhaseQuery().CastRay(down, hit, {}, NotAiry(), JPH::IgnoreSingleBodyFilter(body_id(c)))) return reach;
    return std::max(0.0, double(hit.mFraction) * length - half_height);
}

bool PhysicsWorld::sleeping(uint32_t c) const { return !d->reference_fn.GetBodyInterface().IsActive(body_id(c)); }

std::string PhysicsWorld::save() const {
    JPH::StateRecorderImpl recorder;
    d->reference_fn.SaveState(recorder);
    return recorder.GetData();
}

bool PhysicsWorld::restore(const std::string& bytes) {
    JPH::StateRecorderImpl recorder;
    recorder.WriteBytes(bytes.data(), bytes.size());
    return d->reference_fn.RestoreState(recorder);
}

uint32_t PhysicsWorld::create_heightfield(double x0, double z0, int samples, double spacing, const float* heights, uint32_t index) {
    JPH::HeightFieldShapeSettings hs(heights, JPH::Vec3::sZero(), JPH::Vec3(float(spacing), 1, float(spacing)),
                                     JPH::uint32(samples));
    return add_still(d->reference_fn.GetBodyInterface(), hs.Create(), {x0, 0, z0}, 0, index);
}

namespace {
struct Skip : JPH::BodyFilter {  // the bodies a ray goes through
    uint32_t one;
    const std::vector<uint32_t>& more;
    Skip(uint32_t one, const std::vector<uint32_t>& more) : one(one), more(more) {}
    bool ShouldCollide(const JPH::BodyID& id) const override {
        return id.GetIndex() != one && std::find(more.begin(), more.end(), id.GetIndex()) == more.end();
    }
};
}  // namespace

double PhysicsWorld::raycast(Vector3 from, Vector3 to, uint32_t* body, uint32_t ignore, const std::vector<uint32_t>& also, bool airy) const {
    JPH::RRayCast ray{JPH::RVec3(float(from.x), float(from.y), float(from.z)),
                      JPH::Vec3(float(to.x - from.x), float(to.y - from.y), float(to.z - from.z))};
    JPH::RayCastResult hit;
    const Skip skip(ignore, also);
    const JPH::ObjectLayerFilter all;
    const NotAiry solid;
    if (!d->reference_fn.GetNarrowPhaseQuery().CastRay(ray, hit, {}, airy ? all : static_cast<const JPH::ObjectLayerFilter&>(solid), skip)) return -1;
    if (body) *body = hit.mBodyID.GetIndex();
    return hit.mFraction;
}

bool PhysicsWorld::surface(Vector3 from, Vector3 to, Vector3& at, float normal[3], uint32_t& body) const {
    const JPH::RRayCast ray{JPH::RVec3(float(from.x), float(from.y), float(from.z)),
                            JPH::Vec3(float(to.x - from.x), float(to.y - from.y), float(to.z - from.z))};
    JPH::RayCastResult hit;
    const JPH::SpecifiedObjectLayerFilter still(NON_MOVING);
    if (!d->reference_fn.GetNarrowPhaseQuery().CastRay(ray, hit, {}, still)) return false;
    const JPH::RVec3 p = ray.GetPointOnRay(hit.mFraction);
    const JPH::TransformedShape shape = d->reference_fn.GetBodyInterface().GetTransformedShape(hit.mBodyID);
    JPH::Vec3 n = shape.GetWorldSpaceSurfaceNormal(hit.mSubShapeID2, p);
    if (n.Dot(ray.mDirection) > 0) n = -n;  // the side the ray came from
    at = {p.GetX(), p.GetY(), p.GetZ()}, body = hit.mBodyID.GetIndex();
    normal[0] = n.GetX(), normal[1] = n.GetY(), normal[2] = n.GetZ();
    return true;
}

double PhysicsWorld::spherecast(Vector3 from, Vector3 to, float radius, uint32_t* body, uint32_t ignore, const std::vector<uint32_t>& also) const {
    JPH::SphereShape ball(radius);
    ball.SetEmbedded();
    const JPH::RShapeCast cast(&ball, JPH::Vec3::sReplicate(1), JPH::RMat44::sTranslation(JPH::RVec3(float(from.x), float(from.y), float(from.z))),
                               JPH::Vec3(float(to.x - from.x), float(to.y - from.y), float(to.z - from.z)));
    JPH::ClosestHitCollisionCollector<JPH::CastShapeCollector> hit;
    const Skip skip(ignore, also);
    d->reference_fn.GetNarrowPhaseQuery().CastShape(cast, {}, JPH::RVec3::sZero(), hit, {}, NotAiry(), skip);
    if (!hit.HadHit()) return -1;
    if (body) *body = hit.mHit.mBodyID2.GetIndex();
    return hit.mHit.mFraction;
}

void PhysicsWorld::make_airy(uint32_t c) { d->reference_fn.GetBodyInterface().SetObjectLayer(body_id(c), AIRY); }

void PhysicsWorld::set_solid(uint32_t c, bool solid) {
    JPH::BodyInterface& bi = d->reference_fn.GetBodyInterface();
    if (bi.GetMotionType(body_id(c)) == JPH::EMotionType::Static) return;  // still things stay as they are
    if (bi.GetObjectLayer(body_id(c)) != (solid ? MOVING : GHOST)) bi.SetObjectLayer(body_id(c), solid ? MOVING : GHOST);
}
