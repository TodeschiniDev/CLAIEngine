// Keys that only make the game (creation.h).
#include "creation.h"

void strip_creation(Controls& c, bool tools) {
    if (tools) return;
    c.edit_toggle = c.stats = c.restart_dev = false, c.test_key = 0;
    c.undo = c.redo = c.duplicate = c.select_all = c.bring = c.settle = c.grid_toggle = c.raise = c.lower = false;
}
