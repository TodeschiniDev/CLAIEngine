// What a touch between two bodies is like (used only by physics.cpp).
#pragma once
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/ContactListener.h>
#include <cmath>

// A character pressed against a wall does not hold on to it: friction is for what it stands on. Behaviors set its speed
// each step, so walking into a wall in the air pushed hard enough to hang there (owner, 16/12/2026).
class SlipperyWalls final : public JPH::ContactListener {
    static void slip(const JPH::Body& a, const JPH::Body& b, const JPH::ContactManifold& m, JPH::ContactSettings& s) {
        const bool character = a.GetShape()->GetSubType() == JPH::EShapeSubType::Capsule || b.GetShape()->GetSubType() == JPH::EShapeSubType::Capsule;
        if (character && std::fabs(m.mWorldSpaceNormal.GetY()) < 0.5f) s.mCombinedFriction = 0;  // steeper than 60 degrees
    }

public:
    void OnContactAdded(const JPH::Body& a, const JPH::Body& b, const JPH::ContactManifold& m, JPH::ContactSettings& s) override { slip(a, b, m, s); }
    void OnContactPersisted(const JPH::Body& a, const JPH::Body& b, const JPH::ContactManifold& m, JPH::ContactSettings& s) override { slip(a, b, m, s); }
};
