#include "TileMap.h"
#include <cmath>
#include <fstream>
#include <queue>
#include <sstream>
#include "Config.h"

bool TileMap::load(const std::string& mapName) {
    std::ifstream in("assets/maps/" + mapName + ".txt");
    if (!in) return false;
    std::stringstream ss;
    ss << in.rdbuf();
    if (!loadFromString(ss.str())) return false;
    name = mapName;
    return true;
}

bool TileMap::loadFromString(const std::string& text) {
    *this = TileMap();  // 清空所有狀態
    std::istringstream in(text);
    std::string line;
    bool inGrid = false;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (!inGrid) {
            if (line == "---") { inGrid = true; continue; }
            std::istringstream ls(line);
            std::string key;
            if (!(ls >> key)) continue;
            if (key == "title") { std::getline(ls >> std::ws, title); }
            else if (key == "music") ls >> music;
            else if (key == "theme") ls >> theme;
            else if (key == "boss") ls >> bossKind;
            else if (key == "npc") { std::string id; ls >> id; npcIds.push_back(id); }
            else if (key == "sign") { std::string s; std::getline(ls >> std::ws, s); signs.push_back(s); }
            else if (key == "exit") {
                MapExit e;
                std::string idStr;
                ls >> idStr >> e.target >> e.tx >> e.ty;
                e.id = idStr.empty() ? '?' : idStr[0];
                ls >> e.needFlag;
                exits.push_back(e);
            }
        } else {
            if (line.empty()) continue;
            grid.push_back(line);
        }
    }
    h = (int)grid.size();
    w = 0;
    for (const std::string& r : grid) w = std::max(w, (int)r.size());
    for (std::string& r : grid) r.resize(w, '#');  // 補齊成矩形
    pressed.assign(w * h, 0);
    return w > 0 && h > 0;
}

char TileMap::at(int tx, int ty) const {
    if (!inside(tx, ty)) return '#';
    return grid[ty][tx];
}

void TileMap::setTile(int tx, int ty, char c) {
    if (inside(tx, ty)) grid[ty][tx] = c;
}

bool TileMap::isWallLike(int tx, int ty) const {
    char c = at(tx, ty);
    if (c == '#' || c == '%') return true;
    if (c >= 'A' && c <= 'C') return !gates[c - 'A'];
    return false;
}

bool TileMap::isTallDecor(char c) const {
    // S 存檔終端、T 時間之門、? 告示牌也是實心的（和 make_maps.py 的檢查一致）
    return c == 'p' || c == 'k' || c == 't' || c == '*' || c == 'S' || c == 'T' || c == '?';
}

bool TileMap::solidForPlayer(int tx, int ty) const {
    return isWallLike(tx, ty) || isTallDecor(at(tx, ty));
}

bool TileMap::solidForEnemy(int tx, int ty) const {
    char c = at(tx, ty);
    return solidForPlayer(tx, ty) || c == '~' || (c >= 'X' && c <= 'Z');
}

bool TileMap::blocksSight(int tx, int ty) const { return isWallLike(tx, ty); }

bool TileMap::boxBlocked(float x, float y, float half, bool enemy) const {
    // 檢查方形的四個角落落在哪一格
    const float xs[2] = {x - half, x + half};
    const float ys[2] = {y - half, y + half};
    for (float px : xs)
        for (float py : ys) {
            int tx = (int)std::floor(px / cfg::TILE);
            int ty = (int)std::floor(py / cfg::TILE);
            if (enemy ? solidForEnemy(tx, ty) : solidForPlayer(tx, ty)) return true;
        }
    return false;
}

bool TileMap::lineOfSight(float x0, float y0, float x1, float y1) const {
    float dx = x1 - x0, dy = y1 - y0;
    float len = std::sqrt(dx * dx + dy * dy);
    int steps = (int)(len / 4.0f) + 1;
    for (int i = 0; i <= steps; i++) {
        float t = (float)i / steps;
        int tx = (int)std::floor((x0 + dx * t) / cfg::TILE);
        int ty = (int)std::floor((y0 + dy * t) / cfg::TILE);
        if (blocksSight(tx, ty)) return false;
    }
    return true;
}

std::vector<std::pair<int, int>> TileMap::findAll(char c) const {
    std::vector<std::pair<int, int>> out;
    for (int y = 0; y < h; y++)
        for (int x = 0; x < w; x++)
            if (grid[y][x] == c) out.push_back({x, y});
    return out;
}

// ---------------- 週期性機關 ----------------
bool TileMap::laserOn(int tx, int ty) const {
    if (at(tx, ty) != '|') return false;
    float t = std::fmod(time + tx * 0.3f, 3.0f);  // 每 3 秒一循環，相鄰欄位錯開形成波浪
    (void)ty;
    return t < 1.5f;
}

static float ventPhase(float time, int tx, int ty) {
    return std::fmod(time + ((tx + ty) % 3) * 1.0f, 3.0f);
}
bool TileMap::ventWarning(int tx, int ty) const {
    if (at(tx, ty) != '^') return false;
    float t = ventPhase(time, tx, ty);
    return t >= 1.2f && t < 1.8f;
}
bool TileMap::ventFiring(int tx, int ty) const {
    if (at(tx, ty) != '^') return false;
    float t = ventPhase(time, tx, ty);
    return t >= 1.8f && t < 2.8f;
}

float TileMap::conveyor(int tx, int ty) const {
    char c = at(tx, ty);
    return c == '<' ? -1.0f : (c == '>' ? 1.0f : 0.0f);
}

int TileMap::updatePlates(const std::vector<std::pair<float, float>>& standers) {
    std::fill(pressed.begin(), pressed.end(), 0);
    for (const auto& s : standers) {
        int tx = (int)std::floor(s.first / cfg::TILE);
        int ty = (int)std::floor(s.second / cfg::TILE);
        char c = at(tx, ty);
        if (c >= 'a' && c <= 'c') pressed[ty * w + tx] = 1;
    }
    for (int g = 0; g < 3; g++) {
        if (gates[g]) continue;
        char plate = (char)('a' + g);
        int total = 0, down = 0;
        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (grid[y][x] == plate) {
                    total++;
                    down += pressed[y * w + x];
                }
        if (total > 0 && down == total) {
            gates[g] = true;  // 閘門打開後就保持開啟
            return g;
        }
    }
    return -1;
}

bool TileMap::platePressed(int tx, int ty) const {
    if (!inside(tx, ty)) return false;
    char c = at(tx, ty);
    if (c >= 'a' && c <= 'c' && gates[c - 'a']) return true;  // 已解開的顯示為亮起
    return pressed[ty * w + tx] != 0;
}

// ---------------- BFS 距離場 ----------------
void TileMap::buildDistanceField(int targetTx, int targetTy) {
    if (targetTx == distTx && targetTy == distTy && !dist.empty()) return;  // 玩家沒換格就不用重算
    distTx = targetTx;
    distTy = targetTy;
    dist.assign(w * h, -1);
    if (!inside(targetTx, targetTy)) return;
    std::queue<std::pair<int, int>> q;
    dist[targetTy * w + targetTx] = 0;
    q.push({targetTx, targetTy});
    const int dx[4] = {1, -1, 0, 0};
    const int dy[4] = {0, 0, 1, -1};
    while (!q.empty()) {
        auto [x, y] = q.front();
        q.pop();
        for (int i = 0; i < 4; i++) {
            int nx = x + dx[i], ny = y + dy[i];
            if (!inside(nx, ny) || solidForEnemy(nx, ny) || dist[ny * w + nx] >= 0) continue;
            dist[ny * w + nx] = dist[y * w + x] + 1;
            q.push({nx, ny});
        }
    }
}

int TileMap::distanceAt(int tx, int ty) const {
    if (!inside(tx, ty) || dist.empty()) return -1;
    return dist[ty * w + tx];
}
