#pragma once
#include <deque>
#include <vector>
#include "Config.h"

// 殘影要重播的「一個影格」主角狀態
enum EchoAction { ACT_NONE, ACT_ATTACK, ACT_SKILL, ACT_DASH };

struct EchoFrame {
    float x = 0, y = 0;     // 腳底位置
    float aim = 0;          // 瞄準角度（弧度）
    int facing = 1;         // 1 朝右，-1 朝左
    int animFrame = 0;      // hero.png 的格子編號
    int action = ACT_NONE;  // 這一格是否「開始」攻擊/技能/衝刺（只記錄開始那一格，避免重複觸發）
    int weapon = 0;
    int combo = 0;          // 連擊第幾段
};

// 記錄最近 N 個影格（預設 5 秒 × 60 FPS = 300 格）。
// 為什麼用 deque？新資料從尾端加入、舊資料從前端移除，兩端操作都是 O(1)；
// vector 從前端刪除需要搬移全部元素（O(n)）。
class EchoRecorder {
public:
    explicit EchoRecorder(size_t capacity = cfg::ECHO_FRAMES) : capacity(capacity) {}

    void record(const EchoFrame& f) {
        frames.push_back(f);
        while (frames.size() > capacity) frames.pop_front();
    }

    // 召喚殘影時複製一份（殘影之後重播自己的副本，本體可以繼續記錄）
    std::vector<EchoFrame> snapshot() const { return std::vector<EchoFrame>(frames.begin(), frames.end()); }

    // 取得 n 格之前的影格（倒帶之心使用）；資料不足時回傳最舊的一格
    const EchoFrame* framesAgo(size_t n) const {
        if (frames.empty()) return nullptr;
        if (n >= frames.size()) return &frames.front();
        return &frames[frames.size() - 1 - n];
    }

    void clear() { frames.clear(); }   // 換地圖時清空，避免殘影出現在上一張地圖的座標
    size_t size() const { return frames.size(); }
    size_t getCapacity() const { return capacity; }
    bool canSummon() const { return frames.size() >= (size_t)cfg::ECHO_MIN_FRAMES; }

private:
    std::deque<EchoFrame> frames;
    size_t capacity;
};
