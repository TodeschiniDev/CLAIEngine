#pragma once
#include "video.h"

// Making the game, not playing it (owner, 17/12/2026): every key and tool only for creating the game goes through
// here, so the shipped game (GameConfig::editor false) has none of them. New creation-only thing: clear it here
// (or refuse it on cfg.editor) and say so in docs/decisoes/ferramentas-de-criacao.md.
// Now: Tab (editor and all its keys), F3 (numbers on screen), F5-F8 (test switches), F9 (start again).
void strip_creation(Controls& c, bool tools);
