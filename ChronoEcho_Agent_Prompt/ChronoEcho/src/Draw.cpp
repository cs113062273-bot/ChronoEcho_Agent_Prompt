#include "Draw.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <vector>

namespace draw {

const unsigned BG = 0x0B1821, ENV = 0x263D46, TIME = 0x78F4DF, HERO = 0xE9B76F,
               ENEMY = 0xEF849C, ANOMALY = 0xB49AEB, GOLD = 0xFFD27A, WHITE = 0xF4F7F8,
               DANGER = 0xFF5A6A;

ALLEGRO_COLOR col(int r, int g, int b, float a) {
    return al_map_rgba_f(r / 255.0f * a, g / 255.0f * a, b / 255.0f * a, a);
}

ALLEGRO_COLOR hex(unsigned rgb, float a) {
    return col((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, a);
}

ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR c, float a) {
    // c 已經是預乘過的顏色，先還原再乘上新的 alpha
    if (c.a <= 0.0001f) return al_map_rgba_f(0, 0, 0, 0);
    float k = a / c.a;
    return al_map_rgba_f(c.r * k, c.g * k, c.b * k, a);
}

ALLEGRO_COLOR lerp(ALLEGRO_COLOR a, ALLEGRO_COLOR b, float t) {
    return al_map_rgba_f(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                         a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
}

void additive() { al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_ONE); }
void normal() { al_set_blender(ALLEGRO_ADD, ALLEGRO_ONE, ALLEGRO_INVERSE_ALPHA); }

void panel(float x, float y, float w, float h, ALLEGRO_COLOR border, float alpha) {
    al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 6, 6, hex(0x0B1821, alpha));
    al_draw_filled_rectangle(x + 4, y + 4, x + w - 4, y + 10, withAlpha(border, 0.08f));
    al_draw_rounded_rectangle(x, y, x + w, y + h, 6, 6, withAlpha(border, 0.85f), 2);
    // 四角的小裝飾
    float c = 10;
    al_draw_line(x - 2, y + c, x - 2, y - 2, border, 2);
    al_draw_line(x - 2, y - 2, x + c, y - 2, border, 2);
    al_draw_line(x + w + 2, y + h - c, x + w + 2, y + h + 2, border, 2);
    al_draw_line(x + w + 2, y + h + 2, x + w - c, y + h + 2, border, 2);
}

void bar(float x, float y, float w, float h, float ratio, ALLEGRO_COLOR fill, ALLEGRO_COLOR back) {
    if (ratio < 0) ratio = 0;
    if (ratio > 1) ratio = 1;
    al_draw_filled_rectangle(x, y, x + w, y + h, back);
    al_draw_filled_rectangle(x, y, x + w * ratio, y + h, fill);
    al_draw_filled_rectangle(x, y, x + w * ratio, y + h * 0.35f, withAlpha(al_map_rgb(255, 255, 255), 0.25f));
    al_draw_rectangle(x - 1, y - 1, x + w + 1, y + h + 1, hex(0x000000, 0.8f), 2);
}

void text(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& s) {
    al_draw_text(f, c, x, y, align, s.c_str());
}

void textShadow(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& s) {
    al_draw_text(f, hex(0x000000, 0.75f * c.a), x + 2, y + 2, align, s.c_str());
    al_draw_text(f, c, x, y, align, s.c_str());
}

// 自動換行：以「單字」為單位斷行（英文不能從單字中間切開）
// maxChars >= 0 時只畫前 maxChars 個字元（對話框的打字機效果）
void wrapped(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, float maxW, float lineH,
             const std::string& s, int maxChars) {
    std::string visible = (maxChars >= 0 && maxChars < (int)s.size()) ? s.substr(0, maxChars) : s;
    // 先用完整字串決定斷行位置，打字時文字才不會跳行
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        std::string test = line.empty() ? word : line + " " + word;
        if (!line.empty() && al_get_text_width(f, test.c_str()) > maxW) {
            lines.push_back(line);
            line = word;
        } else {
            line = test;
        }
        word.clear();
    };
    for (char ch : s) {
        if (ch == ' ') flushWord();
        else if (ch == '\n') { flushWord(); lines.push_back(line); line.clear(); }
        else word += ch;
    }
    flushWord();
    lines.push_back(line);

    // 依照可見字元數逐行畫出
    int remaining = (int)visible.size();
    float cy = y;
    for (const std::string& l : lines) {
        if (remaining <= 0) break;
        std::string part = l.substr(0, std::min((int)l.size(), remaining));
        al_draw_text(f, c, x, cy, 0, part.c_str());
        remaining -= (int)l.size() + 1;  // +1 是斷行時吃掉的空白或換行
        cy += lineH;
    }
}

void sprite(ALLEGRO_BITMAP* sheet, int sx, int sy, int sw, int sh, float x, float y,
            bool flip, ALLEGRO_COLOR tint, float scale) {
    if (!sheet) return;
    al_draw_tinted_scaled_bitmap(sheet, tint, sx, sy, sw, sh, x, y, sw * scale, sh * scale,
                                 flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
}

void glow(ALLEGRO_BITMAP* tex, float x, float y, float size, ALLEGRO_COLOR c, float angle) {
    if (!tex) return;
    float w = (float)al_get_bitmap_width(tex), h = (float)al_get_bitmap_height(tex);
    additive();
    al_draw_tinted_scaled_rotated_bitmap(tex, c, w / 2, h / 2, x, y, size / w, size / h, angle, 0);
    normal();
}

}  // namespace draw
