#pragma once
#include <vector>
#include "EchoRecorder.h"
#include "Entity.h"

// 時間殘影：拿到一份過去 5 秒的影格副本，每個邏輯影格重播一筆。
// 位置、朝向、動畫直接照抄；遇到「攻擊/技能」事件就以殘影身分再做一次。
class Echo : public Entity {
public:
    Echo(std::vector<EchoFrame> frames, int loops);
    void update(World& w, float dt) override;
    void draw(World& w) override;
    bool isActive() const { return alive && !fading; }

private:
    std::vector<EchoFrame> frames;   // 擁有自己的副本
    size_t index = 0;
    int loopsLeft;
    bool fading = false;
    float fade = 1.0f;
    float trailTimer = 0;
    const EchoFrame& current() const { return frames[index < frames.size() ? index : frames.size() - 1]; }
};
