#pragma once

#include <gui/gui.h>
#include "../pc_monitor.h"

void draw_dashboard_view(Canvas* canvas, void* ctx);

// Turns a packed network speed into text like "12.3 MB/s" (or "n/a").
// compact = true gives a shorter form like "12.3M" for tight spaces.
void format_net_speed(char* out, size_t size, uint16_t packed, bool compact);

// Small 5x5 arrows used next to network speeds
void draw_arrow_down(Canvas* canvas, int32_t x, int32_t y);
void draw_arrow_up(Canvas* canvas, int32_t x, int32_t y);
