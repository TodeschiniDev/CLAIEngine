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
archetype { name = "hero", visual = "Models/Player/SK_Player.fbx",
            texture = "Models/Player/Textures/T_Player_Albedo.jpg",
            animations = { idle = "Animations/Player/A_Player_Idle.fbx", walk = "Animations/Player/A_Player_Walk.fbx",
                           run = "Animations/Player/A_Player_Run.fbx", jump = "Animations/Player/A_Player_Jump.fbx",
                           armed = { file = "Animations/Player/A_Player_Raise.fbx", loop = false } },
            hold = { visual = "Models/Weapons/Rifle/SM_Weapon_Rifle.fbx", texture = "Models/Weapons/T_Weapons_Palette.png",
                     support = "LeftHand" } }
)";

const std::string INBOX = std::string(CLAI_TEST_DATA) + "/../../../inbox";
const std::string PLAYER = INBOX + "/Models/Player/SK_Player.fbx";  // Tripo rig; the clips are Mixamo
const std::string YBOT = INBOX + "/Models/Player/Y Bot.fbx";  // Mixamo: two meshes, colors only in the materials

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
    if (std::filesystem::exists(YBOT))
        test("Y Bot da Mixamo: as duas malhas (corpo e juntas), cores dos materiais, 1,8 m, anima sem adaptar", [] {
            CharacterAsset c = load_character(YBOT);
            check(c.vertices.size() > 50000 && c.colors.width == 64 && c.colors.height == 32 && std::fabs(c.height - 1.8f) < 0.05f,
                  "vertices " + std::to_string(c.vertices.size()) + ", cores " + std::to_string(c.colors.width / 32) +
                      ", altura " + num(c.height));
            bool on_color = true;  // every vertex points at the middle of one color square
            for (const SkinnedVertex& v : c.vertices) on_color = on_color && v.uv[1] == 0.5f && v.uv[0] > 0 && v.uv[0] < 1;
            check(on_color, "vertice fora das cores");
            load_clip(c, "walk", INBOX + "/Animations/Player/A_Player_Walk.fbx");
            Animator a(c);
            a.play("walk", true);
            a.update(0.3f);
            Bounds b = posed(c, a);
            check(b.size(1) > 0.85f * c.height && std::fabs(b.low[1]) < 0.06f * c.height,
                  "andando: altura " + num(b.size(1) / c.height) + ", pe " + num(b.low[1] / c.height));
        });
    test("jogador do dono: 67 ossos, parado de pe com os pes no chao", [] {
        CharacterAsset c = load_character(PLAYER);
        check(c.skin_joint.size() == 67 && c.height > 0.5f, "ossos " + std::to_string(c.skin_joint.size()) + ", altura " + num(c.height));
        Animator a(c);
        Bounds b = posed(c, a);
        check(std::fabs(b.size(1) - c.height) < 0.05f * c.height && std::fabs(b.low[1]) < 0.03f * c.height,
              "em repouso: altura " + num(b.size(1)) + ", pe em " + num(b.low[1]));
    });
    test("animacao do Mixamo no esqueleto do Tripo: bracos para baixo, de pe, mao abaixo do peito", [] {
        CharacterAsset c = load_character(PLAYER);
        load_clip(c, "idle", INBOX + "/Animations/Player/A_Player_Idle.fbx");
        Animator a(c);
        a.play("idle", true);
        a.update(0.5f);
        Bounds b = posed(c, a);
        const float h = c.height;
        check(b.size(0) < 0.6f * h && b.size(1) > 0.9f * h && std::fabs(b.low[1]) < 0.06f * h,
              "largura " + num(b.size(0) / h) + ", altura " + num(b.size(1) / h) + ", pe " + num(b.low[1] / h) + " (em alturas)");
        const float hand = a.joint(a.find_joint("mixamorig:RightHand"))[13], chest = a.joint(a.find_joint("Chest"))[13];
        check(hand < chest && hand > 0.3f * h, "mao em " + num(hand / h) + ", peito em " + num(chest / h));
    });
    test("bracos de outra animacao: parados num ponto do passo (so respiram) e, ao andar, sem salto", [] {
        CharacterAsset c = load_character(PLAYER);
        for (const char* n : {"Idle", "Walk", "Run"}) load_clip(c, n, INBOX + "/Animations/Player/A_Player_" + n + ".fbx");
        Animator a(c);
        const int hand = a.find_joint("RightHand");
        std::array<float, 3> was{};
        auto run = [&](const char* legs, Animator::Pace pace, int frames) {  // the longest way the hand goes in a frame
            float most = 0;
            for (int i = 0; i < frames; i++) {
                a.play(legs, true), a.upper_body("Run", "Spine", true, 0.25f, pace, 0.1f);
                a.update(1.0f / 60);
                const auto m = a.joint(hand);
                most = std::fmax(most, std::hypot(m[12] - was[0], m[13] - was[1], m[14] - was[2]));
                was = {m[12], m[13], m[14]};
            }
            return most / c.height;
        };
        run("Idle", Animator::Pace::still, 120);
        const float still = run("Idle", Animator::Pace::still, 120), start = run("Walk", Animator::Pace::legs, 30), walking = run("Walk", Animator::Pace::legs, 120),
                    stop = run("Idle", Animator::Pace::still, 30);
        check(still < 0.003f && walking > still && start < 0.06f && stop < 0.06f,
              "por quadro, em alturas: parado " + num(still) + ", saindo " + num(start) + ", andando " + num(walking) + ", parando " + num(stop));
    });
    test("mao esquerda alcanca um ponto (braco dobra pelo cotovelo)", [] {
        CharacterAsset c = load_character(PLAYER);
        load_clip(c, "idle", INBOX + "/Animations/Player/A_Player_Idle.fbx");
        Animator a(c);
        a.play("idle", true);
        a.update(0.5f);
        const int hand = a.find_joint("LeftHand");
        const auto shoulder = a.joint(a.find_joint("LeftUpperArm"));
        const float h = c.height;  // braco: 0,28 alturas; o ponto fica a 0,19, em frente ao peito
        const float target[3] = {shoulder[12] - 0.05f * h, shoulder[13] - 0.1f * h, shoulder[14] + 0.15f * h};
        a.reach(hand, target);
        const auto m = a.joint(hand);
        const float gap = std::sqrt((m[12] - target[0]) * (m[12] - target[0]) + (m[13] - target[1]) * (m[13] - target[1]) +
                                    (m[14] - target[2]) * (m[14] - target[2]));
        check(gap < 0.01f * h, "mao ficou a " + num(gap / h) + " alturas do ponto");
    });
    test("mao segurando: palma no ponto, com o angulo que a animacao da a ela", [] {
        CharacterAsset c = load_character(PLAYER);
        load_clip(c, "idle", INBOX + "/Animations/Player/A_Player_Idle.fbx");
        Animator a(c);
        a.play("idle", true);
        a.update(0.5f);
        const int hand = a.find_joint("LeftHand");
        const auto shoulder = a.joint(a.find_joint("LeftUpperArm"));
        const float h = c.height;
        const float target[3] = {shoulder[12] - 0.08f * h, shoulder[13] - 0.12f * h, shoulder[14] + 0.12f * h};
        auto at = [&](const char* name, int i) { return a.joint(a.find_joint(name))[size_t(12 + i)]; };
        auto direction = [&](const char* from, const char* to) {
            std::array<float, 3> v;
            for (int i = 0; i < 3; i++) v[size_t(i)] = at(to, i) - at(from, i);
            const float n = std::hypot(v[0], v[1], v[2]);
            for (float& x : v) x /= n;
            return v;
        };
        const auto fingers0 = direction("LeftHand", "LeftMiddleProximal"), across0 = direction("LeftPinkyProximal", "LeftIndexProximal");
        std::array<float, 16> none{};
        none[0] = none[5] = none[10] = none[15] = 1;
        a.grip(hand, target, none);
        float palm[3];
        for (int i = 0; i < 3; i++)
            palm[i] = (at("LeftIndexProximal", i) + at("LeftMiddleProximal", i) + at("LeftRingProximal", i) +
                       at("LeftPinkyProximal", i) + at("LeftThumbProximal", i)) / 5;
        const float gap = std::hypot(palm[0] - target[0], palm[1] - target[1], palm[2] - target[2]);
        const auto fingers1 = direction("LeftHand", "LeftMiddleProximal"), across1 = direction("LeftPinkyProximal", "LeftIndexProximal");
        const float same_f = fingers0[0] * fingers1[0] + fingers0[1] * fingers1[1] + fingers0[2] * fingers1[2];
        const float same_a = across0[0] * across1[0] + across0[1] * across1[1] + across0[2] * across1[2];
        check(gap < 0.01f * h && same_f > 0.99f && same_a > 0.99f,
              "palma a " + num(gap / h) + " alturas; angulo mantido: dedos " + num(same_f) + ", palma " + num(same_a));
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
        const float h = c.height;
        check(std::fabs(lowest) < 0.06f * h && highest > 0.88f * h && highest < 1.08f * h,
              "pe em " + num(lowest / h) + ", topo em " + num(highest / h) + " (em alturas)");
        check(far < 0.22f * h, "saiu do lugar: " + num(far / h) + " alturas");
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
        j.world.state.objects[p].values["armed"] = Value{false, 0, ""};
        check(d.scene(v, j.world).size() == 2, "desarmado: o rifle some");
    });
    test("peca vestida: segue o osso, tamanho certo, some se o modelo nao tem o osso", [] {
        std::string hero = HERO;
        const std::string tripo = "Models/Player/SK_Player.fbx";
        hero.replace(hero.find(tripo), tripo.size(), "Models/Player/Y Bot.fbx");  // 1.8 m in its file: the point below is on its back
        hero.insert(hero.find("hold = {"), "wear = { { piece = 'pack', bone = 'Spine2' }, { piece = 'pack', bone = 'Head', hides = true }, { piece = 'pack', bone = 'Rabo' } },\n");
        Game j;
        j.scripts.run_text(hero + "archetype { name = 'pack', visual = 'Models/Weapons/Rifle/SM_Weapon_Rifle.fbx', texture = 'Models/Weapons/T_Weapons_Palette.png' }", "heroi.lua", j.world);
        j.world.loading = false;
        Drawer d(shared_test_video(), INBOX);
        for (int i = 0; i < 30; i++) step_once(j), d.scene(shared_test_video(), j.world);
        check(d.puppets.notes.find("Rabo") != std::string::npos, "sem aviso do osso que falta");
        check(d.puppets.worn.size() == 2, std::to_string(d.puppets.worn.size()) + " pecas vestidas");
        // A point of the back as in the model's file: standing still, near where it was made, and at the body's scale.
        const float* m = d.puppets.worn[0].model.m;
        float chest[3];
        check(d.puppets.joint_at("p", "Spine2", chest), "sem Spine2");
        const float y = m[1] * 0 + m[5] * 1.35f + m[9] * -0.1f + m[13];
        check(std::fabs(y - chest[1]) < 0.15f, "ponto a 1,35 m ficou a " + num(y) + " (osso a " + num(chest[1]) + ")");
        check(d.scene(shared_test_video(), j.world).size() == 5, "chao, blocagem escondida, duas pecas e rifle");
        // 'hides': the head's skin is shrunk into its joint; the chest's is not.
        int small = 0, whole = 0;
        for (const auto& bone : d.puppets.characters[0].bones) (std::hypot(bone[0], bone[1], bone[2]) < 0.01f ? small : whole)++;
        check(small >= 1 && small <= 4 && whole > 20, std::to_string(small) + " ossos encolhidos, " + std::to_string(whole) + " inteiros");
    });
    test("jogador do dono armado: rifle entre as maos, apontando para a frente", [] {
        Game j;
        j.scripts.run_text(HERO, "heroi.lua", j.world);
        j.world.loading = false;
        Video& v = shared_test_video();
        Drawer d(v, INBOX);
        std::vector<DrawItem> s;
        for (int i = 0; i < 60; i++) step_once(j), s = d.scene(v, j.world);
        const float* m = s.back().model.m;  // rifle: z = forward of the gun; the player faces +z
        check(m[10] > 0.5f && m[13] > 0.8f && m[13] < 1.6f, "cano para " + num(m[8]) + " " + num(m[9]) + " " + num(m[10]) + ", altura " + num(m[13]));
        float tip[3];  // the muzzle: where shots are drawn leaving from
        check(d.puppets.tip_at("p", tip), "sem ponta");
        const float ahead = (tip[0] - m[12]) * m[8] + (tip[1] - m[13]) * m[9] + (tip[2] - m[14]) * m[10];
        check(ahead > 0.4f && ahead < 1.0f, "ponta do cano a " + num(ahead) + " m da mao");
    });
}
