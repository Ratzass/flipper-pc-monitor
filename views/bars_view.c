#include "bars_view.h"

void draw_bars_view(Canvas* canvas, void* ctx) {
    PcMonitorApp* app = ctx;

    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontKeyboard);

    uint8_t line = 0;
    uint8_t spacing = app->lines_count ? SCREEN_HEIGHT / app->lines_count : 0;
    uint8_t margin_top = spacing ? (spacing - LINE_HEIGHT) / 2 : 0;
    char str[32];

    if(app->data.cpu_usage <= 100) {
        if(app->lines_count) {
            canvas_draw_str(canvas, 1, margin_top + line * spacing + 9, "CPU");
            snprintf(str, 32, "%d%%", app->data.cpu_usage);
            elements_progress_bar_with_text(
                canvas,
                BAR_X,
                margin_top + line * spacing,
                BAR_WIDTH,
                app->data.cpu_usage / 100.0f,
                str);
        }

        line++;
    }

    if(app->data.ram_usage <= 100) {
        if(app->lines_count) {
            canvas_draw_str(canvas, 1, margin_top + line * spacing + 9, "RAM");
            snprintf(
                str,
                32,
                "%.1f/%.1f %s",
                (double)(app->data.ram_max * 0.1f * app->data.ram_usage * 0.01f),
                (double)(app->data.ram_max * 0.1f),
                app->data.ram_unit);
            elements_progress_bar_with_text(
                canvas,
                BAR_X,
                margin_top + line * spacing,
                BAR_WIDTH,
                app->data.ram_usage * 0.01f,
                str);
        }

        line++;
    }

    if(app->data.gpu_usage <= 100) {
        if(app->lines_count) {
            canvas_draw_str(canvas, 1, margin_top + line * spacing + 9, "GPU");
            snprintf(str, 32, "%d%%", app->data.gpu_usage);
            elements_progress_bar_with_text(
                canvas,
                BAR_X,
                margin_top + line * spacing,
                BAR_WIDTH,
                app->data.gpu_usage / 100.0f,
                str);
        }

        line++;
    }

    if(app->data.vram_usage <= 100) {
        if(app->lines_count) {
            canvas_draw_str(canvas, 1, margin_top + line * spacing + 9, "VRAM");
            snprintf(
                str,
                32,
                "%.1f/%.1f %s",
                (double)(app->data.vram_max * 0.1f * app->data.vram_usage * 0.01f),
                (double)(app->data.vram_max * 0.1f),
                app->data.vram_unit);
            elements_progress_bar_with_text(
                canvas,
                BAR_X,
                margin_top + line * spacing,
                BAR_WIDTH,
                app->data.vram_usage * 0.01f,
                str);
        }

        line++;
    }

    if(app->data.net_rx != NET_SPEED_UNAVAILABLE || app->data.net_tx != NET_SPEED_UNAVAILABLE) {
        if(app->lines_count) {
            int32_t y = margin_top + line * spacing;
            canvas_draw_str(canvas, 1, y + 9, "NET");
            canvas_draw_rframe(canvas, BAR_X, y, BAR_WIDTH, LINE_HEIGHT, 3);

            // Two halves: download on the left, upload on the right
            const int32_t half = BAR_WIDTH / 2;
            canvas_set_font(canvas, FontSecondary);

            // Same text style as the other bars: centered in each half
            format_net_speed(str, 32, app->data.net_rx, true);
            int32_t w = canvas_string_width(canvas, str) + 7; // arrow + gap
            int32_t x = BAR_X + (half - w) / 2;
            draw_arrow_down(canvas, x, y + 3);
            canvas_draw_str(canvas, x + 7, y + 9, str);

            format_net_speed(str, 32, app->data.net_tx, true);
            w = canvas_string_width(canvas, str) + 7;
            x = BAR_X + half + (BAR_WIDTH - half - w) / 2;
            draw_arrow_up(canvas, x, y + 3);
            canvas_draw_str(canvas, x + 7, y + 9, str);

            // Thin divider between download and upload
            canvas_draw_line(canvas, BAR_X + half, y + 2, BAR_X + half, y + LINE_HEIGHT - 3);

            canvas_set_font(canvas, FontKeyboard);
        }

        line++;
    }

    if(line == 0) app->bt_state = BtStateNoData;
    app->lines_count = line;
}
