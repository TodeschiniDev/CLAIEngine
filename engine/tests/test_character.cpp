// Animated characters. With the owner's player in inbox/ (only on his machine: assets stay out of git),
// checks the real model; elsewhere those tests are skipped (counted as ok, with a note).
#include "animator.h"
#include "drawer.h"
#include "support.h"
#include <cmath>
#include <filesystem>

Video& shared_test_video();  // test_graphics.cpp

namespace {

// The owner's player as an animated archetype, with the rifle in the hand (file names as in inbox/).
const char* HERO = R"(
ground {}
character { name = "p", y = 1, height = 1.8, radius = 0.3, archetype = "hero" }
archetype { name = "hero", visual = "Animations/Player/SK_PlayerInHouseRig.fbx",
            texture = "Models/Player/Textures/T_Player_Albedo.jpg",
            animations = { idle = "Animations/Player/A_Player_Idle.fbx", walk = "Animations/Player/A_Player_Walk.fbx",
                           run = "Animations/Player/A_Player_Run.fbx", jump = "Animations/Player/A_Player_Jump.fbx" },
            hold = { visual = "Models/Weapons/Rifle/SM_Weapon_Rifle.fbx", texture = "Models/Weapons/T_Weapons_Palette.png" } }
)";

const std::string INBOX = std::string(CLAI_TEST_DATA) + "/../../../inbox";
const std::string PLAYER = INBOX + "/Animations/Player/SK_PlayerInHouseRig.fbx";

struct Bounds {
    float low[3] = {1e9f, 1e9f, 1e9f}, high[3] = {-1e9f, -1e9f, -1e9f};
    float size(int k) const { return high[k] - low[k]; }
};

// Skins the mesh on the CPU (same math as the GPU) and measures it.
Bounds posed(const CharacterAsset& c, const Animator& a) {
    Bounds b;
    for (const SkinnedVertex& v : c.vertices) {
        float p[3] = {0, 0, 0};
        for (int i = 0; i < 4; i++) {
            if (v.weights[i] <= 0) continue;
            const auto& m = a.skin()[v.joints[i]];
            for (int r = 0; r < 3; r++) p[r] += v.weights[i] * (m[size_t(r)] * v.pos[0] + m[size_t(4 + r)] * v.pos[1] + m[size_t(8 + r)] * v.pos[2] + m[size_t(12 + r)]);
        }
        for (int k = 0; k < 3; k++) b.low[k] = std::fmin(b.low[k], p[k]), b.high[k] = std::fmax(b.high[k], p[k]);
    }
    return b;
}

}  // namespace

void tests_character() {
    if (!std::filesystem::exists(PLAYER)) {
        std::printf("(sem o jogador do dono em inbox/: testes do personagem real pulados)\n");
        return;
    }
    test("jogador do dono: 1,8 m, 65 ossos, parado de pe com os pes no chao", [] {
        CharacterAsset c = load_character(PLAYER);
        check(c.skin_joint.size() == 65 && std::fabs(c.height - 1.8f) < 0.05f, "altura " + num(c.height));
        Animator a(c);
        Bounds b = posed(c, a);
        check(std::fabs(b.size(1) - 1.8f) < 0.1f && std::fabs(b.low[1]) < 0.05f, "em repouso: altura " + num(b.size(1)) + ", pe em " + num(b.low[1]));
    });
    test("jogador do dono andando: no lugar, pes no chao, corpo inteiro", [] {
        CharacterAsset c = load_character(PLAYER);
        load_clip(c, "walk", INBOX + "/Animations/Player/A_Player_Walk.fbx");
        load_clip(c, "run", INBOX + "/Animations/Player/A_Player_Run.fbx");
        Animator a(c);
        a.play("walk", true);
        float lowest = 1e9f, highest = -1e9f, far = 0;
        for (int i = 0; i < 66; i++) {  // 1,1 s em passos de 1/60
            a.update(1.0f / 60);
            Bounds b = posed(c, a);
            lowest = std::fmin(lowest, b.low[1]), highest = std::fmax(highest, b.high[1]);
            far = std::fmax(far, std::fmax(std::fabs(b.low[0] + b.high[0]) / 2, std::fabs(b.low[2] + b.high[2]) / 2));
        }
        check(std::fabs(lowest) < 0.1f && highest > 1.6f && highest < 1.95f, "pe em " + num(lowest) + ", topo em " + num(highest));
        check(far < 0.4f, "saiu do lugar: " + num(far) + " m");
        a.play("run", true);
        a.update(0.1f);
        check(a.playing() == "run", "nao trocou para correr");
    });
    test("jogador do dono na fase: parado, correndo e no ar; rifle na mao", [] {
        Game j;
        j.scripts.run_text(HERO, "heroi.lua", j.world);
        j.world.loading = false;
        Video& v = shared_test_video();
        Drawer d(v, INBOX);
        d.wait_for_terrain = true;
        for (int i = 0; i < 30; i++) step_once(j), d.scene(v, j.world);
        std::vector<DrawItem> s = d.scene(v, j.world);
        check(d.puppets.notes.empty(), d.puppets.notes);
        check(d.puppets.playing("p") == "idle" && d.puppets.characters.size() == 1, "parado: " + d.puppets.playing("p"));
        size_t p = 0;
        while (j.world.state.objects[p].name != "p") p++;
        check(s[p].mesh == -1 && s.size() == 3, "blocagem escondida, chao e rifle: " + std::to_string(s.size()) + " itens");
        const float* m = s.back().model.m;
        const float size = std::sqrt(m[0] * m[0] + m[1] * m[1] + m[2] * m[2]);
        check(std::fabs(size - 1) < 0.05f && m[13] > 0.5f && m[13] < 1.6f, "rifle: escala " + num(size) + ", altura " + num(m[13]));
        const uint32_t body = j.world.state.objects[p].body;
        for (int i = 0; i < 20; i++) {
            j.world.physics.impulse(body, {5 - j.world.physics.velocity(body).x, 0, 0});
            step_once(j), d.scene(v, j.world);
        }
        check(d.puppets.playing("p") == "run", "a 5 m/s: " + d.puppets.playing("p"));
        j.world.physics.impulse(body, {0, 6, 0});
        for (int i = 0; i < 12; i++) step_once(j), d.scene(v, j.world);
        check(d.puppets.playing("p") == "jump", "no ar: " + d.puppets.playing("p"));
    });
}
