#include "Entity.h"
#include <algorithm>
#include "TileMap.h"

bool Entity::moveBy(const TileMap& map, float dx, float dy, bool enemy) {
    bool blocked = false;
    // 移動量太大時切成小步，避免高速衝刺穿牆
    int steps = (int)(std::max(std::fabs(dx), std::fabs(dy)) / 4.0f) + 1;
    float sx = dx / steps, sy = dy / steps;
    float half = radius;
    for (int i = 0; i < steps; i++) {
        if (!map.boxBlocked(x + sx, y - 2, half, enemy)) x += sx;
        else blocked = true;
        if (!map.boxBlocked(x, y + sy - 2, half, enemy)) y += sy;
        else blocked = true;
    }
    return blocked;
}
