// What the editor needs from the models: sizes of the pieces, and the one in the hand drawn under the mouse.
#pragma once
#include "editor.h"
#include "model.h"
#include "scene.h"

// Sets editor.measure and editor.centered. world: the match's world now (it changes when the match restarts).
void connect_models(Editor& editor, Video& video, ModelCache& models, std::function<World&()> world);
// The piece about to be placed (Editor::ghost), lit from inside so it reads as not there yet.
void add_ghost(const Editor& editor, Video& video, ModelCache& models, const World& w, const SceneMeshes& meshes, std::vector<DrawItem>& scene);
