// Limbs against a wall (contact.h): the wall as the crossing sees it. The limbs themselves need the
// owner's character (not in git): measured in the game with "inside" (docs/decisoes/contato.md).
#include "collision_mesh.h"
#include "contact.h"
#include "support.h"
#include "world.h"
#include <cmath>

namespace {

void wall(World& w, const char* name, double x, double z, double yaw) {
    Object o;
    o.name = name, o.archetype = "wall", o.shape = ShapeKind::mesh, o.movable = false;
    o.half_height = 1.5, o.origin = {x, 1.5, z}, o.yaw = yaw;
    add_object(w, o);
}

}  // namespace

void tests_contact() {
    test("contact: the wall seen by who crosses it, from both sides, with the piece beside it", [] {
        Game j;
        Archetype a;
        a.name = a.visual = "wall";
        j.world.archetypes["wall"] = a;
        auto shape = std::make_shared<CollisionMesh>();
        shape->boxes = {1, 1.5f, -0.02f, 1, 1.5f, 0.1f};  // as the kit's: pivot at a corner, 0.2 m thick
        j.world.collisions["wall"] = shape;
        wall(j.world, "a", 0, 5, 0), wall(j.world, "b", 2, 5, 0), wall(j.world, "other", 0, 9, 0);
        Slab s;
        check(slab_of(j.world, "a", 0, s), "parede simples recusada");
        check(std::fabs(s.near - 4.88f) < 0.01f && std::fabs(s.far - 5.08f) < 0.01f && std::fabs(s.top - 3) < 0.01f, "faces: " + num(s.near) + " " + num(s.far));
        check(s.spans.size() == 2, "a peca ao lado e a mesma parede; a de tras nao: " + num(double(s.spans.size())));
        check(slab_of(j.world, "a", 3.14159f, s) && std::fabs(s.near + 5.08f) < 0.01f && s.ahead[2] < -0.99f, "do outro lado");
        auto two = std::make_shared<CollisionMesh>(*shape);
        two->boxes.insert(two->boxes.end(), {3, 1, 0, 1, 1, 0.1f});
        j.world.collisions["wall"] = two;
        check(!slab_of(j.world, "a", 0, s) && !slab_of(j.world, "nothing", 0, s), "so parede de uma caixa");
    });
}
