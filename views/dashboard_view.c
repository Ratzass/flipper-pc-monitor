#include "dashboard_view.h"

/*
 * 2x2 dashboard, every tile is 63x31 px:
 *
 *  +-------------+ +-------------+
 *  | CPU     42% | | GPU     17% |
 *  | 54°▅▇▅▃▂▁▂▃ | | 61°▂▁▁▃▅▂▁▁ |   <- temperature + last 55 seconds
 *  +-------------+ +-------------+
 *  | RAM     63% | | NET         |
 *  | 10.1/16.0 GB| | ↓ 12.3 MB/s |
 *  | [######   ] | | ↑ 0.4 MB/s  |
 *  +-------------+ +-------------+
 */

#define TILE_W     63
#define TILE_H     31
#define TILE_GAP   2
#define TILE_PAD   4
#define INNER_W    (TILE_W - TILE_PAD * 2) // 55, same as HISTORY_SIZE
#define GRAPH_TOP  13
#define GRAPH_H    14

static const char* const net_units[] = {"KB/s", "MB/s", "GB/s"};
static const char* const net_units_compact[] = {"K", "M", "G"};

void format_net_speed(char* out, size_t size, uint16_t packed, bool compact) {
    uint8_t unit = packed >> 14;
    uint16_t tenths = packed & 0x3FFF;

    if(packed == NET_SPEED_UNAVAILABLE || unit > 2) {
        snprintf(out, size, "n/a");
        return;
    }

    const char* sep = compact ? "" : " ";
    const char* name = compact ? net_units_compact[unit] : net_units[unit];
    if(tenths >= 1000) {
        // 100 and more: drop the decimal so the text keeps its width
        snprintf(out, size, "%u%s%s", tenths / 10, sep, name);
    } else {
        snprintf(out, size, "%u.%u%s%s", tenths / 10, tenths % 10, sep, name);
    }
}

void draw_arrow_down(Canvas* canvas, int32_t x, int32_t y) {
    canvas_draw_line(canvas, x + 2, y, x + 2, y + 4);
    canvas_draw_line(canvas, x, y + 2, x + 2, y + 4);
    canvas_draw_line(canvas, x + 4, y + 2, x + 2, y + 4);
}

void draw_arrow_up(Canvas* canvas, int32_t x, int32_t y) {
    canvas_draw_line(canvas, x + 2, y, x + 2, y + 4);
    canvas_draw_line(canvas, x, y + 2, x + 2, y);
    canvas_draw_line(canvas, x + 4, y + 2, x + 2, y);
}

// Frame + title in the top-left corner + optional big value in the top-right
static void draw_tile(Canvas* canvas, int32_t x, int32_t y, const char* title, const char* value) {
    canvas_draw_rframe(canvas, x, y, TILE_W, TILE_H, 3);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, x + TILE_PAD, y + 9, title);

    if(value) {
        canvas_set_font(canvas, FontPrimary);
        canvas_draw_str_aligned(
            canvas, x + TILE_W - TILE_PAD, y + 2, AlignRight, AlignTop, value);
    }
}

// "54°" in the top-left corner of the graph, where the oldest samples are.
// Drawn on a white patch so the graph doesn't run through the digits.
// 0 = no sensor, then nothing is drawn.
static void draw_temperature(Canvas* canvas, int32_t x, int32_t y, uint8_t temp) {
    if(temp == 0) return;
    char str[5];
    snprintf(str, sizeof(str), "%u", temp);
    canvas_set_font(canvas, FontSecondary);

    int32_t tx = x + TILE_PAD;
    int32_t ty = y + GRAPH_TOP - 1; // top of the patch
    int32_t w = canvas_string_width(canvas, str) + 5; // digits + degree ring

    canvas_set_color(canvas, ColorWhite);
    canvas_draw_box(canvas, tx, ty, w + 1, 9);
    canvas_set_color(canvas, ColorBlack);

    canvas_draw_str(canvas, tx, ty + 8, str);
    // Degree sign: the Flipper fonts don't have one, so draw a tiny ring
    int32_t dx = tx + w - 4;
    canvas_draw_line(canvas, dx + 1, ty + 1, dx + 2, ty + 1);
    canvas_draw_line(canvas, dx + 1, ty + 4, dx + 2, ty + 4);
    canvas_draw_line(canvas, dx, ty + 2, dx, ty + 3);
    canvas_draw_line(canvas, dx + 3, ty + 2, dx + 3, ty + 3);
}

static void draw_no_data(Canvas* canvas, int32_t x, int32_t y) {
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(
        canvas, x + TILE_W / 2, y + 20, AlignCenter, AlignCenter, "not available");
}

// Filled area graph of the last seconds, newest sample on the right
static void draw_history(
    Canvas* canvas,
    int32_t x,
    int32_t y,
    const uint8_t* history,
    uint8_t pos,
    uint8_t len) {
    int32_t left = x + TILE_PAD;
    int32_t bottom = y + GRAPH_TOP + GRAPH_H - 1;

    // Dotted baseline so an idle graph is still visible
    for(int32_t i = 0; i < INNER_W; i += 2) {
        canvas_draw_dot(canvas, left + i, bottom);
    }

    for(uint8_t i = 0; i < len; i++) {
        // i = 0 is the newest sample
        uint8_t value = history[(pos + HISTORY_SIZE - 1 - i) % HISTORY_SIZE];
        if(value > 100) continue; // no data for this second
        int32_t h = (value * (GRAPH_H - 1) + 50) / 100;
        int32_t col = left + INNER_W - 1 - i;
        if(h > 0) canvas_draw_line(canvas, col, bottom, col, bottom - h);
    }
}

static void draw_percent_tile(
    Canvas* canvas,
    PcMonitorApp* app,
    int32_t x,
    int32_t y,
    const char* title,
    uint8_t value,
    uint8_t temp,
    const uint8_t* history) {
    if(value > 100) {
        draw_tile(canvas, x, y, title, NULL);
        draw_no_data(canvas, x, y);
        return;
    }

    char str[8];
    snprintf(str, sizeof(str), "%u%%", value);
    draw_tile(canvas, x, y, title, str);
    draw_history(canvas, x, y, history, app->history_pos, app->history_len);
    draw_temperature(canvas, x, y, temp);
}

static void draw_ram_tile(Canvas* canvas, PcMonitorApp* app, int32_t x, int32_t y) {
    DataStruct* d = &app->data;
    if(d->ram_usage > 100) {
        draw_tile(canvas, x, y, "RAM", NULL);
        draw_no_data(canvas, x, y);
        return;
    }

    char str[24];
    snprintf(str, sizeof(str), "%u%%", d->ram_usage);
    draw_tile(canvas, x, y, "RAM", str);

    // "10.1/16.0 GB" - ram_max is sent multiplied by 10
    char unit[4] = {0};
    memcpy(unit, d->ram_unit, sizeof(d->ram_unit));
    float max = d->ram_max * 0.1f;
    float used = max * d->ram_usage * 0.01f;
    // 100+ GB would not fit with decimals, e.g. "127/128 GB"
    snprintf(
        str,
        sizeof(str),
        max >= 100.0f ? "%.0f/%.0f %s" : "%.1f/%.1f %s",
        (double)used,
        (double)max,
        unit);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, x + TILE_PAD, y + 19, str);

    // Usage bar
    int32_t bar_y = y + 22;
    canvas_draw_rframe(canvas, x + TILE_PAD, bar_y, INNER_W, 6, 2);
    int32_t fill = (d->ram_usage * (INNER_W - 4) + 50) / 100;
    if(fill > 0) canvas_draw_box(canvas, x + TILE_PAD + 2, bar_y + 2, fill, 2);
}

static void draw_net_tile(Canvas* canvas, PcMonitorApp* app, int32_t x, int32_t y) {
    DataStruct* d = &app->data;
    draw_tile(canvas, x, y, "NET", NULL);

    if(d->net_rx == NET_SPEED_UNAVAILABLE && d->net_tx == NET_SPEED_UNAVAILABLE) {
        draw_no_data(canvas, x, y);
        return;
    }

    char str[16];
    canvas_set_font(canvas, FontSecondary);

    draw_arrow_down(canvas, x + TILE_PAD, y + 13);
    format_net_speed(str, sizeof(str), d->net_rx, false);
    canvas_draw_str_aligned(canvas, x + TILE_W - TILE_PAD, y + 19, AlignRight, AlignBottom, str);

    draw_arrow_up(canvas, x + TILE_PAD, y + 22);
    format_net_speed(str, sizeof(str), d->net_tx, false);
    canvas_draw_str_aligned(canvas, x + TILE_W - TILE_PAD, y + 28, AlignRight, AlignBottom, str);
}

void draw_dashboard_view(Canvas* canvas, void* ctx) {
    PcMonitorApp* app = ctx;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);

    const int32_t right = TILE_W + TILE_GAP;
    const int32_t bottom = TILE_H + TILE_GAP;

    draw_percent_tile(
        canvas, app, 0, 0, "CPU", app->data.cpu_usage, app->data.cpu_temp, app->cpu_history);
    draw_percent_tile(
        canvas, app, right, 0, "GPU", app->data.gpu_usage, app->data.gpu_temp, app->gpu_history);
    draw_ram_tile(canvas, app, 0, bottom);
    draw_net_tile(canvas, app, right, bottom);
}
