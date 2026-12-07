#include "Draw.h"
#include "Lang.h"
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

// 所有文字在畫之前都先經過 tr()：中文模式時會換成中文（見 Lang.h）
void text(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& s) {
    al_draw_text(f, c, x, y, align, tr(s).c_str());
}

void textShadow(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, int align, const std::string& raw) {
    std::string s = tr(raw);
    al_draw_text(f, hex(0x000000, 0.75f * c.a), x + 2, y + 2, align, s.c_str());
    al_draw_text(f, c, x, y, align, s.c_str());
}

// UTF-8：一個字元佔幾個位元組（中文字是 3 個）
static size_t utf8Len(unsigned char lead) { return lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1; }

// 自動換行，回傳每一行在原字串裡的範圍 [start, end)。
// 英文以「單字」為單位（不能從單字中間切開）；中文沒有空白，所以每個字都可以換行。
struct LineRange { size_t start, end; };
static std::vector<LineRange> splitLines(ALLEGRO_FONT* f, float maxW, const std::string& s) {
    std::vector<LineRange> lines;
    size_t lineStart = 0, lineEnd = 0;
    bool lineEmpty = true;
    size_t i = 0;
    while (i < s.size()) {
        unsigned char ch = s[i];
        if (ch == '\n') {
            lines.push_back(lineEmpty ? LineRange{i, i} : LineRange{lineStart, lineEnd});
            lineEmpty = true;
            i++;
            continue;
        }
        if (ch == ' ') { i++; continue; }
        // 找出下一個「詞」：英文一路到空白或中文字為止；中文一個字就是一個詞
        size_t j = i;
        if (ch >= 0x80) j = std::min(s.size(), i + utf8Len(ch));
        else while (j < s.size() && s[j] != ' ' && s[j] != '\n' && (unsigned char)s[j] < 0x80) j++;
        // 中文標點（。，、！？：；）」）不能放在行首：一律黏在上一行後面
        static const std::string noLineStart = "。，、！？：；）」』…";
        bool punct = ch >= 0x80 && noLineStart.find(s.substr(i, j - i)) != std::string::npos;
        if (lineEmpty) {
            lineStart = i;
            lineEnd = j;
            lineEmpty = false;
        } else if (!punct && al_get_text_width(f, s.substr(lineStart, j - lineStart).c_str()) > maxW) {
            lines.push_back({lineStart, lineEnd});   // 放不下了，換到下一行
            lineStart = i;
            lineEnd = j;
        } else {
            lineEnd = j;
        }
        i = j;
    }
    if (!lineEmpty || lines.empty()) lines.push_back(lineEmpty ? LineRange{s.size(), s.size()} : LineRange{lineStart, lineEnd});
    return lines;
}

int lineCount(ALLEGRO_FONT* f, float maxW, const std::string& s) { return (int)splitLines(f, maxW, tr(s)).size(); }

// 自動換行。maxChars >= 0 時只畫前 maxChars 個位元組（對話框的打字機效果）
void wrapped(ALLEGRO_FONT* f, ALLEGRO_COLOR c, float x, float y, float maxW, float lineH,
             const std::string& raw, int maxChars) {
    std::string s = tr(raw);
    size_t visible = (maxChars >= 0 && maxChars < (int)s.size()) ? (size_t)maxChars : s.size();
    // 先用完整字串決定斷行位置，打字時文字才不會跳行
    float cy = y;
    for (const LineRange& l : splitLines(f, maxW, s)) {
        if (visible <= l.start && visible < s.size()) break;
        size_t e = std::min(l.end, visible);
        while (e > l.start && e < s.size() && ((unsigned char)s[e] & 0xC0) == 0x80) e--;   // 不要切在中文字中間
        al_draw_text(f, c, x, cy, 0, s.substr(l.start, e - l.start).c_str());
        cy += lineH;
    }
}

void sprite(ALLEGRO_BITMAP* sheet, int sx, int sy, int sw, int sh, float x, float y,
            bool flip, ALLEGRO_COLOR tint, float scale) {
    if (!sheet) return;
    al_draw_tinted_scaled_bitmap(sheet, tint, sx, sy, sw, sh, x, y, sw * scale, sh * scale,
                                 flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
}

void cell(ALLEGRO_BITMAP* atlas, int cellSize, int col, int row, float x, float footY, float scale,
          bool flip, ALLEGRO_COLOR tint) {
    if (!atlas) return;
    float s = cellSize * scale;
    al_draw_tinted_scaled_bitmap(atlas, tint, col * cellSize, row * cellSize, cellSize, cellSize, x - s / 2,
                                 footY - s, s, s, flip ? ALLEGRO_FLIP_HORIZONTAL : 0);
}

void hero(ALLEGRO_BITMAP* sheet, int frame, float x, float footY, bool flip, ALLEGRO_COLOR tint, float scale) {
    cell(sheet, 32, frame, 0, x, footY, scale, flip, tint);
}

void glow(ALLEGRO_BITMAP* tex, float x, float y, float size, ALLEGRO_COLOR c, float angle) {
    if (!tex) return;
    float w = (float)al_get_bitmap_width(tex), h = (float)al_get_bitmap_height(tex);
    additive();
    al_draw_tinted_scaled_rotated_bitmap(tex, c, w / 2, h / 2, x, y, size / w, size / h, angle, 0);
    normal();
}

}  // namespace draw
