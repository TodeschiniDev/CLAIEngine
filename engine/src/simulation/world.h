#pragma once
#include "presentation.h"
#include "lamps.h"  // and physics.h
#include "open_world.h"
#include "navigation.h"
#include "event_log.h"
#include "rng.h"
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <memory>
#include <string>
#include <vector>

// Valor guardado num objeto pelos comportamentos (numero ou texto). Faz parte do estado.
struct Value {
    bool text = false;
    double number = 0;
    std::string str;
};

// A game number the owner tunes in the editor: tunable { group, name, value, min, max, text } in the level.
struct Tunable {
    std::string group, name, text;
    std::string behavior;                // whose number it is (the editor shows it on a click on that character)
    std::string pose;                    // a pose's number: shown only with the time bar on a frame of that pose
    double value = 0, min = 0, max = 1;  // value: the game's default
};

struct Object {
    std::string name;
    uint32_t body = 0;          // physics component (body number)
    double half_height = 0;
    double radius = 0;           // capsule only (characters)
    double half_x = 0, half_z = 0;  // box only: half sides along x and z (0 = a cube of half_height)
    std::string archetype;       // what it is (drawn with the archetype's model when there is one)
    std::string behavior;   // nome do comportamento em Lua; vazio = nenhum
    ShapeKind shape = ShapeKind::box;  // for drawing and recreating the body
    float color[3] = {0.8f, 0.8f, 0.8f};
    bool movable = true;
    Vector3 origin;                 // onde nasceu (recriar corpos parados ao restaurar)
    double yaw = 0;                 // turn about the vertical when it was made (radians)
    std::map<std::string, Value> values;  // game.value / game.set (ordem fixa: por nome)
};

// One player input, valid for one step. With the seed, it decides the match.
struct InputEntry {
    uint64_t step = 0;
    int player = 1;
    std::string command;  // ex.: "pular", "move 1 0"
};

// Estado do jogo fora da fisica. Copiavel por atribuicao.
struct State {
    uint64_t step = 0;
    Rng rng;
    std::vector<Object> objects;   // fixed order: everything is processed in it
    std::vector<InputEntry> inputs;  // so as do passo em andamento
    // Physics body numbers: chosen here (not by Jolt) so a snapshot recreates the same ones.
    uint32_t next_body = 0;
    std::vector<uint32_t> free_bodies;
    uint64_t created = 0;  // para dar nome a objeto criado sem nome
    std::vector<LoadedChunk> chunks;
    RobotState robot;  // robot that plays (not in the fingerprint: a replay of its commands must match)  // terrain chunks that exist now (and their bodies), in load order
    std::string finish;       // game.finish(chave): a partida acabou (ex.: "amanheceu"); vazio = em andamento
    std::string finish_detail;  // lines under it on the end screen, "key value" each ("time 3:12")
    int invading = 0;         // an invasion of the map's base, from its entry n (1 = first; invasion.h); 0 = a plain match
    std::map<std::string, bool> switches;  // test switches that change the match (game.switch), toggled via the queue
};

// kit { name = "city", folder = "city", scale = 1, exact = false }: every .fbx in the assets folder 'folder' is an archetype
// "city/<file name without .fbx>" (e.g. "city/SM_Wall_Ext_Door"), made when first used. The simulation never
// looks at the folder: only the editor lists it.
struct Kit {
    std::string name, folder;
    double scale = 1;
    bool exact = false;  // collision by the model's exact triangles instead of a few boxes (heavier)
};

// What game/placed.lua holds (written by the editor, src/editor).
// place { archetype = "rock", x = 10, y = 0, z = 5, yaw = 30, size = 0.5, name = "placed_1" }
// A still object: a box in the physics (half side 'size', standing on y), the archetype's model in the picture.
struct Placement {
    std::string name, archetype;
    double x = 0, y = 0, z = 0;
    double yaw = 0;                    // degrees, about the vertical
    double box[3] = {0.5, 0.5, 0.5};  // half sides of the collision box (x, y, z); the model's size when known
    std::string group;                 // the building it is part of ("Dormitório"; "" = none): the editor moves it whole
    std::array<int, 6> paint = {-1, -1, -1, -1, -1, -1};  // a block's sides +x -x +y -y +z -z: 0xRRGGBB, -1 = its own color
    std::string spot;  // on some pieces of a ready-made building: "x y z yaw Name", where the piece is in building{} (to renew it)
    bool operator==(const Placement&) const = default;
};

// fence { name, kind = "wall", height = 2.85, closed, points = "x z x z", gaps = "stretch along width" } (fence.h).
struct FencePoint {
    double x = 0, z = 0;
    bool operator==(const FencePoint&) const = default;
};
struct FenceGap {  // where a gate goes: on the stretch after that point, how far along it (0 to 1), how wide (m)
    int stretch = 0;
    double along = 0.5, width = 3;
    bool gate = false;  // closed by a leaf that slides (gates.h)
    bool operator==(const FenceGap&) const = default;
};
// fence_look { kind = "wall", piece = "base/SM_Base_Wall_2m", post = "...", rail = "...", height = 2.85, length = 2 }: the models
// drawn in place of the blocks of a fence (the blocks stay as its collision). kind "gate": its leaf, posts and rail.
struct FenceLook {
    std::string piece, post, rail;
    double height = 2.85, length = 2;  // of the piece's model: stretched to what is asked
};
// trade { from = "block_trunk", to = { "nature/SM_Nature_Pine_A", ... }, lift = 0.4, drop = { "block_pine" } }: blocks of a map
// the editor changes for models on the owner's click (taking turns; lift: m up from the block's base; drop: these go).
struct Trade {
    std::string from;
    std::vector<std::string> to, drop;
    double lift = 0;
};
struct FenceSkin {  // one model to draw: where its pivot goes, degrees, stretch along and up
    std::string archetype, piece;  // piece: the block it stands for (opened when it hides the player; a gate's leaf moves with it)
    double x = 0, y = 0, z = 0, yaw = 0, along = 1, up = 1;
    bool leaf = false;
};
struct Gate {  // the leaf of a gap: as it stands shut, the way it opens (length 1) and how far (gates.h)
    Placement leaf;
    double dx = 1, dz = 0, travel = 0;
    double x = 0, z = 0, half = 0;  // the gap: its middle, half its width
};
struct Fence {
    std::string name, kind = "wall";
    double height = 2.85;
    bool closed = false;  // the last point joins the first
    std::vector<FencePoint> points;
    std::vector<FenceGap> gaps;
    bool operator==(const Fence&) const = default;
};
// The map's lot holds a base: <map>/bases/<name>.base (base_file.h, base_slots.h). Its rectangle; what is in it is the base's (not placed.lua's,
// not patrols/'s), but the nature kit. The rest of the file's head, kept to write it again.
struct BaseLot {
    bool on = false;
    double x = 0, y = 0, z = 0;    // the lot's middle in the map: the file's coordinates are from here
    double width = 0, depth = 0;   // along x, along z
    std::string edge = "south";    // where the invader comes in
    double hour = -1;              // -1 = the map's
    std::string season, faction, look;
    std::vector<std::string> objectives = {"keycard"};
    std::vector<FencePoint> entries;  // where an invasion may start (map coordinates; the editor's Invasão tool)
    std::vector<FencePoint> border;   // a closed line: out of it with the objective = won ("" = the map's own rule)
    std::string name;                 // which of the map's bases (base_slots.h): its file's name, not in the file
    bool inside(double px, double pz) const { return on && std::abs(px - x) <= width / 2 && std::abs(pz - z) <= depth / 2; }
    bool operator==(const BaseLot&) const = default;
};
// cables { to = { "Gerador" }, alone = { "Torre" }, point = "block_power_point", height = 7, span = 25, label = "Energia" }:
// buildings (ready-made ones, or their level family) that give power to their network of cables on poles (power_grid.h); a new
// building links to the nearest network, but those in alone (own power; they can still be linked by hand). point: the
// archetype of a building's connection point. poles: pieces that stand in a line as its pole and take its power (lamp posts;
// owner 17/12/2026): a line's point on one is that piece, no pole made there.
struct CableRule {
    std::vector<std::string> to, alone, poles;
    std::string point = "block_power_point";
    double height = 7, span = 25;
    std::string label = "Energia";
};

// walls { clear = 3, beside = { "Guarita", "Torre" } }: no wall (fence{} but power lines) nearer than clear m to a building,
// but those in beside (ready-made ones, or their level family), which stand by the walls. clear 0: no rule.
struct WallRule {
    double clear = 0;
    std::vector<std::string> beside;
};

// adjust { "hero", "hold.support_at", 0, 0.03, 0.35 }: a number of an archetype that only changes the picture.
struct Adjustment {
    std::string archetype, field;
    std::vector<double> values;
    bool operator==(const Adjustment&) const = default;
};

struct CollisionMesh;  // collision_mesh.h

struct World {
    State state;
    PhysicsWorld physics;
    std::vector<uint8_t> glass_body;  // by body: 1 = a pane or a railing (Archetype::glass, rail), sight passes it; 2 = tall grass (bush.h) (create_body)
    TerrainConfig terrain;
    RobotConfig robot;  // robot{} of the level  // terrain{} of the level (rules; the chunks live in the state)
    EventLog events;  // fora do estado: nao afeta a simulacao
    Environment environment;
    std::vector<Light> lights;
    std::vector<LampRule> lamps;  // lamp{}, daylight{}: the match reads them too (game.light)
    Daylight daylight;
    Beacon beacon;
    std::vector<Panel> panels;
    std::vector<Icon> icons;  // icon{}
    std::vector<Attachment> attachments;
    FollowCamera camera;
    Steering steering;
    bool aim_controls = false;  // controls { aim = true }: hold to aim and shoot (game.aim), R reloads
    Crosshair crosshair;
    Hurt hurt;
    std::vector<Trace> traces;  // game.trace(): picture only
    std::vector<Mark> marks;    // game.mark(): picture only, the last 150
    double key_walk = 1;  // controls { walk = ... }: the keys without Shift move at this part of full speed
    std::map<std::string, Archetype> archetypes;  // archetype{} of the level (and kit pieces in use)
    std::map<std::string, Kit> kits;               // kit{} of the level, by name
    std::map<std::string, std::string> used;       // use(): the game's other Lua files, name -> text
    std::string folder;                            // the game folder (collision files are in folder/collision)
    std::string map_folder;                        // the map's: folder/maps/<map>, or the same as folder
    std::map<std::string, std::shared_ptr<const CollisionMesh>> collisions;  // archetype -> its model's triangles (read when first used)
    std::vector<Fence> fences;              // fence{} (placed.lua), and the blocks they are made of now
    std::vector<Placement> fence_pieces;
    std::vector<Trade> trades;
    std::map<std::string, FenceLook> fence_looks;
    std::vector<FenceSkin> fence_skins;     // picture only
    std::vector<Gate> gates;                // of those fences, in order
    std::set<std::string> behaviors;        // names given to behavior()
    std::map<std::string, std::vector<Placement>> buildings;  // building{}: ready-made ones the editor puts down whole
    std::map<std::string, std::pair<std::string, int>> building_levels;  // building{ of, level }: "Gerador1" -> {"Gerador", 1}
    CableRule cables;                       // cables{}: what buildings link to
    WallRule walls;                         // walls{}: how near a building a wall may be
    std::vector<Placement> placed;          // place{} (placed.lua, written by the editor), in order; then the base's
    BaseLot base;                           // <map>/base.base (base_file.h)
    std::vector<Road> roads;                // game/roads/*.road (drawn in the editor); the shapes are in terrain.roads
    std::vector<Patrol> patrols;            // game/patrols/*.patrol (drawn in the editor), in name order
    PatrolSoldier patrol_soldier;           // patrols{} of the level: what walks each route
    std::vector<Indicator> indicators;      // indicator{} of the level
    std::vector<Adjustment> adjustments;    // adjust{} (placed.lua)
    // Game numbers the owner changes without code (tuning.lua; the editor changes them live). tunable{}
    // declares those shown in the game's tuning panel (tuning.cpp).
    std::map<std::string, Value> tuning;
    std::vector<Tunable> tunables;
    std::vector<TestSwitch> test_switches;  // test_switch{}: the owner's test tools (test_switches.h)
    std::vector<Gizmo> gizmos;              // gizmo{}: shapes drawn while a switch is on
    std::map<std::string, bool> views;      // view switches that are on (picture only, not the match)
    Strings strings;
    StartMenu start_menu;
    std::vector<SoundRecipe> sound_recipes;
    std::vector<PendingSound> pending_sounds;                     // game.sound(): a aplicacao toca e limpa
    std::vector<std::pair<uint64_t, std::string>> played_sounds;  // ultimos 50 (passo, nome), para a conversa
    // Navmesh: built at load end from static geometry (rebuilt by the editor).
    NavConfig nav_config;
    // steep { max = "MAX_SLOPE", marks = "STEEP_MARKS", behavior = "player" }: names of two tunables. Ground steeper than
    // 'max' degrees: no path goes over it, game.steep() tells the behaviors, and around those objects (as far as
    // 'marks' meters; 0 = none) it shows arrows up the slope crossed in red (steep.cpp).
    struct Steep { std::string max, marks, behavior; } steep;
    Navigation navigation;
    bool loading = true;  // fase sendo carregada: box{} e sphere{} criam na hora
    // Pedidos feitos pelos comportamentos durante o passo; valem no fim dele, nesta ordem.
    std::vector<Object> to_create;
    std::vector<std::string> to_destroy;
};

// Foto do mundo inteiro: estado + bytes da fisica.
struct Snapshot {
    State state;
    std::string physics;
};

constexpr double STEP_SECONDS = 1.0 / 60.0;

Snapshot snapshot(const World& m);
void restore(World& m, const Snapshot& f);
uint64_t fingerprint(const World& m);  // resume o mundo inteiro num numero
Object* find_object(World& m, const std::string& name);

// Creates the object (and its body) now. Use while loading; during a match, via create requests.
void add_object(World& m, Object o);
// The physics body of an object (number 'index'): its shape, or its model's triangles (ShapeKind::mesh).
uint32_t create_body(World& m, const Object& o, uint32_t index);
// Is that test switch (test_switch{}) on? View switches in 'views', the others in the state (test_switches.cpp).
bool switch_is_on(const World& w, const std::string& name);
// steep.cpp: the steepest ground one goes up, in degrees (90: no limit), and whether the terrain at x, z is steeper:
// then ux, uz = the way up (length 1). steepness: 0 = easy, growing to 1 (too steep) in the last STEEP_EASE degrees, where
// going up loses its strength little by little; the paths keep to what is easy, so who follows them never gets stuck.
constexpr double STEEP_EASE = 5;
double steepest(const World& w);
double steepness(const World& w, double x, double z, double& ux, double& uz);
bool too_steep(const World& w, double x, double z, double& ux, double& uz);
// Builds the navmesh if the level has navigation{}. Errors throw. Again after the editor moves pieces.
void build_navigation(World& m);
// tuning.cpp: every tunable back to the game's number (the game's tests: the owner's tuning.lua does not count);
// one number changed ("" = done, else why not); the owner's tuning.lua text (only what differs from the game).
void reset_tuning(World& m);
std::string set_tuning(World& m, const std::string& name, double value);
std::string tuning_file(const World& m);
// The triangles the map is made from: the ground, sidewalks and still objects inside the map's square.
void navigation_input(const World& m, const NavConfig& cfg, std::vector<float>& v, std::vector<int>& t);
// Applies the step's requests: destroy first, then create, in request order.
void apply_requests(World& m);

// Terrain: creates and destroys chunks around the focus object (at most terrain.loads_per_step per call,
// or all at once). Called every step and after loading the level.
void update_terrain(World& m, bool all_now);
// The loaded chunks among 'chunks' made again from the terrain as it is now (the sculpting changed them).
void refresh_chunks(World& m, const std::vector<std::pair<int, int>>& chunks);
