// The editor's panels drawn over the game window (Dear ImGui on SDL_GPU). Only editor_panel.cpp sees ImGui's
// window and GPU parts; what the panels show is in editor_ui.cpp.
#pragma once
#include "image.h"
#include "video.h"
#include <functional>
#include <memory>

// 'ui' is called once per drawn frame, between ImGui's frame start and end, to build the panels.
std::unique_ptr<FrameLayer> make_editor_layer(Video& video, std::function<void()> ui);

// The picture copied in the system (Win+Shift+S), empty when what was copied is not one.
Image copied_image();
