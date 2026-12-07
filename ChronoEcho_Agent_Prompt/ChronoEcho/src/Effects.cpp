#include "Effects.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include "Assets.h"
#include "Config.h"
#include "Draw.h"

static float frand(float a, float b) { return a + (b - a) * (std::rand() / (float)RAND_MAX); }

// 把「生命已結束」的元素從 vector 移除（erase-remove 慣用法）
template <typename T>
static void removeDead(std::vector<T>& v) {
    v.erase(std::remove_if(v.begin(), v.end(), [](const T& e) { return e.life <= 0; }), v.end());
}

void Effects::update(float dt) {
    for (Particle& p : particles) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        float k = std::max(0.0f, 1.0f - p.drag * dt);
        p.vx *= k;
        p.vy *= k;
        p.life -= dt;
    }
    for (FloatText& t : texts) {
        t.y += t.vy * dt;
        t.vy *= 0.92f;
        t.life -= dt;
    }
    for (AfterImage& a : afterImages) a.life -= dt;
    for (RingFx& r : rings) r.life -= dt;
    for (SlashFx& s : slashes) s.life -= dt;
    for (SpriteFx& s : sprites) s.life -= dt;
    removeDead(particles);
    removeDead(texts);
    removeDead(afterImages);
    removeDead(rings);
    removeDead(slashes);
    removeDead(sprites);

    shakeAmount = std::max(0.0f, shakeAmount - 30.0f * dt);
    flashAlpha = std::max(0.0f, flashAlpha - 2.5f * dt);
}

void Effects::clear() {
    particles.clear();
    texts.clear();
    afterImages.clear();
    rings.clear();
    slashes.clear();
    sprites.clear();
    shakeAmount = 0;
    hitstopFrames = 0;
    flashAlpha = 0;
}

void Effects::drawWorld(const Assets& a) const {
    for (const AfterImage& img : afterImages) {
        float t = img.life / img.maxLife;
        draw::additive();
        draw::cell(a.bmp(img.sheet), img.cellSize, img.col, img.row, img.x, img.y, img.scale, img.flip,
                   draw::withAlpha(img.color, 0.6f * t));
        draw::normal();
    }
    for (const SpriteFx& s : sprites) {
        float t = 1.0f - s.life / s.maxLife;                       // 0 → 1
        int frame = std::min(s.count - 1, (int)(t / 0.75f * s.count));
        float alpha = t < 0.75f ? 1.0f : (1.0f - t) / 0.25f;
        if (s.additive) draw::additive();
        draw::cell(a.bmp(s.sheet), s.cellSize, frame, s.row, s.x, s.footY, s.scale, s.flip,
                   draw::withAlpha(s.tint, alpha * s.tint.a));
        if (s.additive) draw::normal();
    }
    for (const SlashFx& s : slashes) {
        float t = 1.0f - s.life / s.maxLife;
        ALLEGRO_BITMAP* tex = a.bmp("fx/slash");
        if (!tex) continue;
        float w = (float)al_get_bitmap_width(tex);
        float scale = s.size * (0.8f + 0.4f * t) / w;
        draw::additive();
        al_draw_tinted_scaled_rotated_bitmap(tex, draw::withAlpha(s.color, 1.0f - t), w / 2, w / 2, s.x, s.y,
                                             scale, s.flip ? -scale : scale, s.angle, 0);
        draw::normal();
    }
    for (const RingFx& r : rings) {
        float t = 1.0f - r.life / r.maxLife;
        float rad = r.r0 + (r.r1 - r.r0) * t;
        draw::additive();
        al_draw_circle(r.x, r.y, rad, draw::withAlpha(r.color, 1.0f - t), r.width * (1.0f - t * 0.5f));
        draw::normal();
    }
    ALLEGRO_BITMAP* glow = a.bmp("fx/glow");
    ALLEGRO_BITMAP* spark = a.bmp("fx/spark");
    ALLEGRO_BITMAP* smoke = a.bmp("fx/smoke");
    for (const Particle& p : particles) {
        float t = p.life / p.maxLife;
        ALLEGRO_COLOR c = draw::withAlpha(p.color, p.color.a * t);
        if (p.texture == 0) {
            float s = p.size * (0.5f + 0.5f * t);
            draw::additive();
            al_draw_filled_rectangle(p.x - s, p.y - s, p.x + s, p.y + s, c);
            draw::normal();
        } else if (p.texture == 3) {
            draw::sprite(smoke, 0, 0, 64, 64, p.x - p.size, p.y - p.size, false, c, p.size / 32.0f);
        } else {
            draw::glow(p.texture == 1 ? glow : spark, p.x, p.y, p.size * (0.6f + 0.4f * t), c);
        }
    }
}

void Effects::drawTexts(const Assets& a, float camX, float camY) const {
    for (const FloatText& t : texts) {
        float sx = (t.x - camX) * cfg::PIXEL_SCALE;
        float sy = (t.y - camY) * cfg::PIXEL_SCALE;
        float alpha = std::min(1.0f, t.life * 2.5f);
        draw::textShadow(t.big ? a.medium : a.small, draw::withAlpha(t.color, alpha), sx, sy,
                         ALLEGRO_ALIGN_CENTRE, t.text);
    }
}

void Effects::burst(float x, float y, int count, ALLEGRO_COLOR c, float speed, float size, float life,
                    int texture) {
    for (int i = 0; i < count; i++) {
        float ang = frand(0, 6.2832f);
        float sp = frand(speed * 0.3f, speed);
        float l = frand(life * 0.6f, life);
        particles.push_back({x, y, std::cos(ang) * sp, std::sin(ang) * sp, l, l, size, c, texture, 4.0f});
    }
}

void Effects::text(float x, float y, const std::string& s, ALLEGRO_COLOR c, bool big) {
    texts.push_back({x + frand(-3, 3), y, -45.0f, big ? 1.1f : 0.8f, s, c, big});
}

void Effects::ring(float x, float y, float r0, float r1, float life, ALLEGRO_COLOR c, float width) {
    rings.push_back({x, y, r0, r1, life, life, width, c});
}

void Effects::afterImage(float x, float y, int frame, bool flip, ALLEGRO_COLOR c, float life) {
    afterImages.push_back({"sprites/hero", cfg::CHAR_CELL, frame, 0, cfg::SPRITE_SCALE, x, y, flip, life, life, c});
}

void Effects::slash(float x, float y, float angle, float size, ALLEGRO_COLOR c, bool flip) {
    slashes.push_back({x, y, angle, size, 0.18f, 0.18f, c, flip});
}
