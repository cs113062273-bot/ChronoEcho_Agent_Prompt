#pragma once
#include <allegro5/allegro.h>
#include <string>
#include <vector>

class Assets;

// 粒子：位置、速度、生命週期
struct Particle {
    float x, y, vx, vy;
    float life, maxLife;
    float size;
    ALLEGRO_COLOR color;
    int texture;     // 0 = 實心方塊（像素感）, 1 = 光暈, 2 = 火花, 3 = 煙霧
    float drag;      // 每秒速度衰減
};

// 浮動文字（傷害數字、提示）
struct FloatText {
    float x, y, vy, life;
    std::string text;
    ALLEGRO_COLOR color;
    bool big;
};

// 殘像（衝刺、殘影的拖影）
struct AfterImage {
    float x, y;
    int frame;
    bool flip;
    float life, maxLife;
    ALLEGRO_COLOR color;
};

// 擴散光環（純視覺）
struct RingFx {
    float x, y, r0, r1, life, maxLife, width;
    ALLEGRO_COLOR color;
};

// 斬擊光弧（純視覺）
struct SlashFx {
    float x, y, angle, size, life, maxLife;
    ALLEGRO_COLOR color;
    bool flip;
};

class Effects {
public:
    void update(float dt);
    void drawWorld(const Assets& a) const;                          // 在世界座標系中畫
    void drawTexts(const Assets& a, float camX, float camY) const;  // 在螢幕座標系中畫文字

    void burst(float x, float y, int count, ALLEGRO_COLOR c, float speed, float size = 1.5f,
               float life = 0.4f, int texture = 0);
    void text(float x, float y, const std::string& s, ALLEGRO_COLOR c, bool big = false);
    void ring(float x, float y, float r0, float r1, float life, ALLEGRO_COLOR c, float width = 2);
    void afterImage(float x, float y, int frame, bool flip, ALLEGRO_COLOR c, float life = 0.25f);
    void slash(float x, float y, float angle, float size, ALLEGRO_COLOR c, bool flip = false);

    void shake(float amount) { if (amount > shakeAmount) shakeAmount = amount; }
    void hitstop(int frames) { if (frames > hitstopFrames) hitstopFrames = frames; }
    void flash(ALLEGRO_COLOR c, float alpha) { flashColor = c; flashAlpha = alpha; }
    void clear();

    float shakeAmount = 0;
    int hitstopFrames = 0;   // 大於 0 時世界暫停（打擊停頓）
    ALLEGRO_COLOR flashColor = al_map_rgb(255, 255, 255);
    float flashAlpha = 0;

    std::vector<Particle> particles;
    std::vector<FloatText> texts;
    std::vector<AfterImage> afterImages;
    std::vector<RingFx> rings;
    std::vector<SlashFx> slashes;
};
