#pragma once
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

struct Vector3 {
    double x = 0, y = 0, z = 0;
};

// capsule: upright, never tips over (characters). mesh: the triangles of a still model (create_mesh).
enum class ShapeKind { box, sphere, capsule, mesh };

// 3D physics (Jolt, cross-platform deterministic). Only door to Jolt:
// nada fora de physics.cpp inclui cabecalhos do Jolt.
class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();
    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    // size = half edge (box) or radius (sphere). The index (0-4095) is chosen by the engine (part of the
    // state), not by Jolt: restoring a snapshot recreates the same bodies.
    // 'yaw': turn about the vertical, radians. Box: half sides half_x, size (y), half_z (0 = size: a cube).
    uint32_t create(ShapeKind f, double size, Vector3 pos, bool movable, uint32_t index, double radius = 0, double yaw = 0,
                    double half_x = 0, double half_z = 0);
    // Still triangles (points x, y, z around the body's place, times 'scale'; 3 point numbers per triangle).
    uint32_t create_mesh(const std::vector<float>& points, const std::vector<uint32_t>& triangles, double scale, Vector3 pos,
                         double yaw, uint32_t index);
    // Still boxes (6 numbers each: center x, y, z and half sides, around the body's place, times 'scale').
    uint32_t create_boxes(const std::vector<float>& boxes, double scale, Vector3 pos, double yaw, uint32_t index);
    void remove_body(uint32_t body);
    // Static ground from a grid of heights (samples x samples, row by row along z), corner at (x0, z0).
    uint32_t create_heightfield(double x0, double z0, int samples, double spacing, const float* heights, uint32_t index);
    // First hit of a ray from 'from' to 'to'. Returns the fraction of the way (0 to 1), or -1 if nothing.
    // 'body': gets the body hit; 'ignore': a body the ray goes through (its own character); 'also': more of them.
    static constexpr uint32_t NO_BODY = 0xFFFFFFFF;
    double raycast(Vector3 from, Vector3 to, uint32_t* body = nullptr, uint32_t ignore = NO_BODY,
                   const std::vector<uint32_t>& also = {}, bool airy = false) const;  // airy: also what is made so (below)
    // A still body that nothing touches and no ray hits (tall grass), but the editor's mouse.
    void make_airy(uint32_t body);
    // Where a ray first touches something still, and which way that face looks. False: nothing.
    bool surface(Vector3 from, Vector3 to, Vector3& at, float normal[3], uint32_t& body) const;
    // The same with a ball of that radius: how far its middle goes before it touches something (0 = touching already).
    double spherecast(Vector3 from, Vector3 to, float radius, uint32_t* body = nullptr, uint32_t ignore = NO_BODY,
                      const std::vector<uint32_t>& also = {}) const;
    // false: a mover body collides with nothing (gravity still pulls it) until made solid again; rays still hit it.
    void set_solid(uint32_t body, bool solid);
    void clear_all();  // removes all bodies and restarts physics from scratch
    static constexpr uint32_t MAX_BODIES = 16384;
    void step(double seconds);

    Vector3 position(uint32_t body) const;
    Vector3 velocity(uint32_t body) const;
    void rotation(uint32_t body, float quat[4]) const;  // x, y, z, w
    void impulse(uint32_t body, Vector3 velocity_change);
    void slide(uint32_t c, Vector3 p);  // a still body to another place, turned as it was
    void place(uint32_t body, Vector3 pos);  // moves to pos, still and upright
    bool grounded(uint32_t body, double half_height) const;  // ha algo logo abaixo?
    double ground_gap(uint32_t body, double half_height, double reach) const;  // from the feet to what is below (up to reach)
    bool sleeping(uint32_t body) const;

    // Whole physics state as bytes (save, rewind, compare matches).
    std::string save() const;
    bool restore(const std::string& bytes);

private:
    struct Impl;
    std::unique_ptr<Impl> d;
};
