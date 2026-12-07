#include "Panels.h"
#include <allegro5/allegro_primitives.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "Config.h"
#include "Draw.h"
#include "Enemy.h"
#include "Game.h"
#include "PlayScene.h"

using namespace draw;

static const float CX = cfg::SCREEN_W / 2.0f;

static std::string fmt(const char* f, double v) {
    char buf[64];
    std::snprintf(buf, sizeof buf, f, v);
    return buf;
}

// 共用：標題列
static void header(Game& g, float x, float y, float w, const std::string& title, unsigned color = TIME) {
    textShadow(g.assets.medium, hex(color), x + w / 2, y + 14, ALLEGRO_ALIGN_CENTRE, title);
    al_draw_line(x + 30, y + 58, x + w - 30, y + 58, hex(color, 0.4f), 2);
}

static void footer(Game& g, float y, const std::string& s) {
    text(g.assets.small, hex(0x8FA8B0), CX, y, ALLEGRO_ALIGN_CENTRE, s);
}

// ============================================================
//  圖示
// ============================================================
void drawWeaponIcon(Game& g, int weapon, float cx, float cy, float scale) {
    const WeaponInfo& w = weaponInfo(weapon);
    draw::sprite(g.assets.bmp("sprites/tileset"), w.iconX, w.iconY, w.iconW, w.iconH, cx - w.iconW * scale / 2,
                 cy - w.iconH * scale / 2, false, al_map_rgb(255, 255, 255), scale);
}

void drawItemIcon(Game& g, int item, float cx, float cy, float scale) {
    const ItemInfo& it = itemInfo(item);
    draw::sprite(g.assets.bmp("sprites/tileset"), it.iconX, it.iconY, 16, 16, cx - 8 * scale, cy - 8 * scale, false,
                 al_map_rgb(255, 255, 255), scale);
}

void drawRelicIcon(Game& g, int relic, float cx, float cy, float size) {
    const RelicInfo& r = relicInfo(relic);
    ALLEGRO_BITMAP* sheet = g.assets.bmp("ui/relics");
    unsigned rc = rarityColor(r.rarity);
    al_draw_filled_circle(cx, cy, size * 0.5f, hex(0x0B1821, 0.9f));
    if (sheet) {
        // relics.png：第 relic 列是這個遺物的 6 格待機動畫（每格 64 x 64），每秒 8 格無限循環
        int frame = (int)(al_get_time() * 8) % 6;
        al_draw_scaled_bitmap(sheet, frame * 64, relic * 64, 64, 64, cx - size * 0.42f, cy - size * 0.42f,
                              size * 0.84f, size * 0.84f, 0);
    } else {
        // 暫時圖示：用粒子貼圖組合，依稀有度上色（見 ASSET_REQUESTS.md ART-40）
        static const char* tex[4] = {"fx/magic", "fx/twirl", "fx/star", "fx/flare"};
        glow(g.assets.bmp(tex[relic % 4]), cx, cy, size * 1.1f, hex(rc, 0.9f), relic * 0.7f);
        glow(g.assets.bmp("fx/glow"), cx, cy, size * 0.6f, hex(0xFFFFFF, 0.5f));
    }
    al_draw_circle(cx, cy, size * 0.5f, hex(rc), 2);
}

// ============================================================
//  對話
// ============================================================
DialogPanel::DialogPanel(Conversation c, std::string npcId) : convo(std::move(c)), npc(std::move(npcId)) {
    // 先把整段對話翻好：打字機效果是用「翻譯後」的字串長度計算
    for (DialogLine& l : convo.lines) {
        l.speaker = tr(l.speaker);
        l.text = tr(l.text);
    }
}

bool DialogPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    if (convo.lines.empty()) return false;
    const std::string& t = convo.lines[line].text;
    float before = chars;
    chars += cfg::DT * 55.0f;   // 每秒 55 個字
    blipTimer -= cfg::DT;
    if ((int)chars != (int)before && chars < t.size() && blipTimer <= 0) {
        g.audio.play("blip", 0.25f);
        blipTimer = 0.05f;
    }
    if (g.input.confirm() || g.input.mousePressed(1)) {
        if (chars < t.size()) chars = (float)t.size();   // 先顯示完整句子
        else {
            line++;
            chars = 0;
            if (line >= convo.lines.size()) {
                s.onDialogueFinished(convo.after, npc, convo.reward);
                return false;
            }
        }
    }
    if (g.input.back()) {
        s.onDialogueFinished(convo.after, npc, convo.reward);
        return false;
    }
    return true;
}

// 立繪：有正式插畫就用插畫，沒有就把像素圖放大當暫時立繪
static void drawPortrait(Game& g, const std::string& id, float x, float y, float h) {
    ALLEGRO_BITMAP* art = id.empty() ? nullptr : g.assets.bmp("portraits/" + id);
    if (art) {
        float bw = (float)al_get_bitmap_width(art), bh = (float)al_get_bitmap_height(art);
        float sc = h / bh;
        al_draw_scaled_bitmap(art, 0, 0, bw, bh, x, y + h - bh * sc, bw * sc, bh * sc, 0);
        return;
    }
    float size = 176;
    float px = x + 20, py = y + h - size - 20;
    panel(px - 8, py - 8, size + 16, size + 16, hex(HERO), 0.9f);
    glow(g.assets.bmp("fx/glow"), px + size / 2, py + size / 2, size * 1.2f, hex(TIME, 0.25f));
    static const char* rows[] = {"iris", "kai", "mina", "researcher", "worker", "watcher"};
    int row = -1;
    for (int i = 0; i < 6; i++)
        if (id == rows[i]) row = i;
    ALLEGRO_BITMAP* npcs = g.assets.bmp("sprites/npcs");
    float sc = size / 16.0f * 0.8f;
    float sx = px + size * 0.1f, sy = py + size * 0.1f;
    float footX = px + size / 2, footY = py + size * 0.95f;
    if (row >= 0) draw::cell(npcs, cfg::CHAR_CELL, 0, row, footX, footY, size / cfg::CHAR_CELL);
    else if (id == "hero") draw::hero(g.assets.bmp("sprites/hero"), 0, footX, footY, false, al_map_rgb(255, 255, 255), size / 32.0f);
    else if (id == "bolt") draw::sprite(g.assets.bmp("sprites/tileset"), 0, 176, 16, 16, sx, sy, false, al_map_rgb(255, 255, 255), sc);
    else glow(g.assets.bmp("fx/symbol"), px + size / 2, py + size / 2, size, hex(GOLD, 0.8f), (float)al_get_time() * 0.3f);
}

void DialogPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    if (convo.lines.empty()) return;
    const DialogLine& l = convo.lines[line];
    bool isHero = l.portrait == "hero";
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.35f));
    if (isHero) drawPortrait(g, l.portrait, cfg::SCREEN_W - 380, 150, 360);
    else drawPortrait(g, l.portrait, 40, 150, 360);

    float bx = 120, by = 500, bw = 1040, bh = 190;
    panel(bx, by, bw, bh, hex(isHero ? HERO : TIME));
    // 名牌
    float nameW = al_get_text_width(g.assets.medium, tr(l.speaker).c_str()) + 40;
    float nx = isHero ? bx + bw - nameW - 30 : bx + 30;
    al_draw_filled_rounded_rectangle(nx, by - 26, nx + nameW, by + 14, 4, 4, hex(0x0B1821));
    al_draw_rounded_rectangle(nx, by - 26, nx + nameW, by + 14, 4, 4, hex(isHero ? HERO : TIME), 2);
    text(g.assets.medium, hex(isHero ? HERO : TIME), nx + nameW / 2, by - 24, ALLEGRO_ALIGN_CENTRE, l.speaker);

    wrapped(g.assets.medium, hex(WHITE), bx + 40, by + 36, bw - 80, 42, l.text, (int)chars);
    if (chars >= l.text.size()) {
        float bob = std::sin((float)al_get_time() * 6) * 4;
        al_draw_filled_triangle(bx + bw - 40, by + bh - 34 + bob, bx + bw - 24, by + bh - 34 + bob,
                                bx + bw - 32, by + bh - 24 + bob, hex(GOLD));
    }
    text(g.assets.small, hex(0x6F8890), bx + bw - 60, by + bh - 34, ALLEGRO_ALIGN_RIGHT,
         std::to_string(line + 1) + "/" + std::to_string(convo.lines.size()));
}

// ============================================================
//  訊息、選項
// ============================================================
bool MessagePanel::update(PlayScene& s) {
    timer += cfg::DT;
    Game& g = s.getGame();
    return !(timer > 0.25f && (g.input.confirm() || g.input.back() || g.input.mousePressed(1)));
}

void MessagePanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    // 框的高度跟著文字行數變化（標題 84 + 每行 40 + 底部提示 60），並保持在畫面中間
    float w = 700, x = CX - w / 2;
    float h = std::max(230.0f, 84 + lineCount(g.assets.medium, w - 80, text) * 40.0f + 60);
    float y = (cfg::SCREEN_H - h) / 2;
    float k = std::min(1.0f, timer * 6);
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.4f * k));
    glow(g.assets.bmp("fx/glow"), CX, y + h / 2, 700 * k, hex(color, 0.15f));
    panel(x, y, w, h, hex(color));
    header(g, x, y, w, title, color);
    wrapped(g.assets.medium, hex(WHITE), x + 40, y + 84, w - 80, 40, text);
    footer(g, y + h - 36, "[F] Continue");
}

bool ChoicePanel::update(PlayScene& s) {
    Game& g = s.getGame();
    if (g.input.up()) { cursor = (cursor + (int)options.size() - 1) % (int)options.size(); g.audio.play("select", 0.5f); }
    if (g.input.downKey()) { cursor = (cursor + 1) % (int)options.size(); g.audio.play("select", 0.5f); }
    if (g.input.confirm()) {
        g.audio.play("confirm", 0.6f);
        onPick(s, cursor);
        return false;
    }
    return !g.input.back();
}

void ChoicePanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    float w = 560, h = 120 + options.size() * 56.0f, x = CX - w / 2, y = 360 - h / 2;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.45f));
    panel(x, y, w, h, hex(TIME));
    header(g, x, y, w, title);
    for (size_t i = 0; i < options.size(); i++) {
        float oy = y + 84 + i * 56.0f;
        bool sel = (int)i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(x + 30, oy - 6, x + w - 30, oy + 42, 4, 4, hex(TIME, 0.18f));
        text(g.assets.medium, hex(sel ? GOLD : WHITE), CX, oy, ALLEGRO_ALIGN_CENTRE, options[i]);
    }
}

// ============================================================
//  商店
// ============================================================
std::vector<ShopPanel::Entry> ShopPanel::entries() {
    std::vector<Entry> e;
    for (int i = 0; i < ITEM_COUNT; i++) e.push_back({0, i});
    for (int i = 1; i < WEAPON_COUNT; i++) e.push_back({1, i});
    for (int i = 0; i < RELIC_COUNT; i++)
        if (relicInfo(i).price > 0) e.push_back({2, i});
    e.push_back({3, 0});
    return e;
}

bool ShopPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    PlayerData& p = g.progress.player;
    std::vector<Entry> list = entries();
    flash -= cfg::DT;
    if (g.input.up()) { cursor = (cursor + (int)list.size() - 1) % (int)list.size(); g.audio.play("select", 0.5f); }
    if (g.input.downKey()) { cursor = (cursor + 1) % (int)list.size(); g.audio.play("select", 0.5f); }
    if (g.input.confirm()) {
        const Entry& en = list[cursor];
        bool ok = false;
        if (en.kind == 0) ok = buyItem(p, en.id);
        else if (en.kind == 1) ok = buyWeapon(p, en.id);
        else if (en.kind == 2) ok = buyRelic(p, en.id);
        else ok = buyHpUpgrade(p);
        g.audio.play(ok ? "buy" : "error", 0.7f);
        message = ok ? "PURCHASE COMPLETE. PLEASURE DOING BUSINESS." : "TRANSACTION DENIED.";
        flash = 1.5f;
        if (ok && en.kind == 2 && p.relicCount() >= 6 && g.progress.unlock(ACH_RELICS)) s.banner("Achievement: Relic Keeper");
    }
    return !g.input.back();
}

void ShopPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    PlayerData& p = g.progress.player;
    std::vector<Entry> list = entries();
    float x = 140, y = 70, w = 1000, h = 580;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.55f));
    panel(x, y, w, h, hex(GOLD));
    header(g, x, y, w, "BOLT-7 TRADING POST", GOLD);
    text(g.assets.medium, hex(0xB8FF6A), x + w - 40, y + 14, ALLEGRO_ALIGN_RIGHT, std::to_string(p.shards) + " shards");

    // 左側清單（可捲動）
    int visible = 9;
    int start = std::max(0, std::min(cursor - visible / 2, (int)list.size() - visible));
    for (int i = start; i < std::min((int)list.size(), start + visible); i++) {
        const Entry& en = list[i];
        float ry = y + 80 + (i - start) * 52.0f;
        bool sel = i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(x + 24, ry - 4, x + 520, ry + 44, 4, 4, hex(GOLD, 0.15f));
        std::string name;
        int price = 0;
        bool owned = false;
        if (en.kind == 0) { name = itemInfo(en.id).name; price = itemInfo(en.id).price; drawItemIcon(g, en.id, x + 56, ry + 20, 2); }
        else if (en.kind == 1) { name = weaponInfo(en.id).name; price = weaponInfo(en.id).price; owned = p.weapons[en.id]; drawWeaponIcon(g, en.id, x + 56, ry + 20, en.id == WEAPON_GUN ? 2.0f : 1.2f); }
        else if (en.kind == 2) { name = relicInfo(en.id).name; price = relicInfo(en.id).price; owned = p.relics[en.id]; drawRelicIcon(g, en.id, x + 56, ry + 20, 34); }
        else { name = "Core Reinforcement (+20 Max HP)"; price = hpUpgradePrice(p); owned = p.hpUpgrades >= 5; glow(g.assets.bmp("fx/glow"), x + 56, ry + 20, 40, hex(DANGER, 0.8f)); }
        unsigned c = owned ? 0x60707A : (p.shards >= price ? WHITE : 0xA07070);
        text(g.assets.small, hex(c), x + 96, ry + 8, 0, name);
        text(g.assets.small, hex(owned ? 0x60707A : 0xB8FF6A), x + 500, ry + 8, ALLEGRO_ALIGN_RIGHT,
             owned ? "OWNED" : std::to_string(price));
    }

    // 右側說明
    const Entry& en = list[cursor];
    float dx = x + 560, dy = y + 90;
    std::string title, desc, extra;
    if (en.kind == 0) { title = itemInfo(en.id).name; desc = itemInfo(en.id).desc; extra = "Carrying: " + std::to_string(p.items[en.id]) + " / 9"; }
    else if (en.kind == 1) {
        const WeaponInfo& wi = weaponInfo(en.id);
        title = wi.name; desc = wi.desc;
        extra = "Damage " + fmt("%.0f", p.attack * wi.damageMul) + " per hit   |   " + fmt("%.1f", 1.0 / wi.cooldown) + " hits/s";
    } else if (en.kind == 2) {
        const RelicInfo& r = relicInfo(en.id);
        title = r.name; desc = r.desc; extra = std::string("Rarity: ") + rarityName(r.rarity);
    } else { title = "Core Reinforcement"; desc = "BOLT-7 bolts extra plating onto your suit. Permanently raises Max HP by 20."; extra = "Purchased " + std::to_string(p.hpUpgrades) + " / 5"; }
    panel(dx, dy, 400, 300, hex(TIME), 0.6f);
    text(g.assets.medium, hex(GOLD), dx + 24, dy + 20, 0, title);
    wrapped(g.assets.small, hex(WHITE), dx + 24, dy + 76, 352, 30, desc);
    text(g.assets.small, hex(TIME), dx + 24, dy + 250, 0, extra);
    if (flash > 0) text(g.assets.small, hex(GOLD, std::min(1.0f, flash)), dx + 200, dy + 330, ALLEGRO_ALIGN_CENTRE, message);
    footer(g, y + h - 40, "[W/S] Browse   [F] Buy   [Esc] Leave");
}

// ============================================================
//  背包
// ============================================================
static void useItem(PlayScene& s, int item) {
    Game& g = s.getGame();
    PlayerData& p = g.progress.player;
    Player& pl = s.world.player;
    if (p.items[item] <= 0) { g.audio.play("error"); return; }
    bool used = true;
    switch (item) {
    case ITEM_REPAIR_KIT: if (p.hp >= p.maxHp) used = false; else p.hp = std::min(p.maxHp, p.hp + 45); break;
    case ITEM_ENERGY_CELL: if (p.energy >= p.maxEnergy) used = false; else p.energy = std::min(p.maxEnergy, p.energy + 60); break;
    case ITEM_CHRONO_TONIC: pl.skillCooldown = pl.echoCooldown = pl.dashCooldown = 0; pl.rift = std::min(100.0f, pl.rift + 50); break;
    case ITEM_AEGIS_CHIP: pl.aegisTimer = 6; break;
    default: break;
    }
    if (!used) { g.audio.play("error"); return; }
    p.items[item]--;
    g.audio.play("heal");
}

bool InventoryPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    PlayerData& p = g.progress.player;
    int counts[3] = {WEAPON_COUNT, RELIC_COUNT, ITEM_COUNT};
    if (g.input.left() || g.input.pressed(ALLEGRO_KEY_Q)) { tab = (tab + 2) % 3; cursor = 0; g.audio.play("select", 0.5f); }
    if (g.input.right() || g.input.pressed(ALLEGRO_KEY_E)) { tab = (tab + 1) % 3; cursor = 0; g.audio.play("select", 0.5f); }
    if (g.input.up()) { cursor = (cursor + counts[tab] - 1) % counts[tab]; g.audio.play("select", 0.4f); }
    if (g.input.downKey()) { cursor = (cursor + 1) % counts[tab]; g.audio.play("select", 0.4f); }
    if (g.input.confirm()) {
        if (tab == 0 && p.weapons[cursor]) { p.weapon = cursor; g.audio.play("confirm", 0.6f); }
        else if (tab == 2) useItem(s, cursor);
    }
    return !(g.input.back() || g.input.pressed(ALLEGRO_KEY_I));
}

void InventoryPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    PlayerData& p = g.progress.player;
    float x = 100, y = 60, w = 1080, h = 600;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.55f));
    panel(x, y, w, h, hex(TIME));
    const char* tabs[3] = {"WEAPONS", "RELICS", "ITEMS"};
    for (int i = 0; i < 3; i++) {
        float tx = x + 60 + i * 200;
        bool sel = i == tab;
        if (sel) al_draw_filled_rounded_rectangle(tx - 10, y + 16, tx + 170, y + 58, 4, 4, hex(TIME, 0.2f));
        text(g.assets.medium, hex(sel ? GOLD : 0x8FA8B0), tx + 80, y + 20, ALLEGRO_ALIGN_CENTRE, tabs[i]);
    }
    al_draw_line(x + 30, y + 66, x + 660, y + 66, hex(TIME, 0.4f), 2);

    std::string title, desc, extra;
    if (tab == 0) {
        for (int i = 0; i < WEAPON_COUNT; i++) {
            float ry = y + 90 + i * 90.0f;
            bool sel = i == cursor;
            if (sel) al_draw_filled_rounded_rectangle(x + 30, ry, x + 660, ry + 80, 4, 4, hex(TIME, 0.15f));
            if (p.weapons[i]) {
                drawWeaponIcon(g, i, x + 80, ry + 40, i == WEAPON_GUN ? 3.0f : 2.0f);
                text(g.assets.medium, hex(p.weapon == i ? GOLD : WHITE), x + 140, ry + 22, 0,
                     std::string(weaponInfo(i).name) + (p.weapon == i ? "  [EQUIPPED]" : ""));
            } else {
                text(g.assets.medium, hex(0x50606A), x + 140, ry + 22, 0, "??? (not found)");
            }
        }
        const WeaponInfo& sel = weaponInfo(cursor);
        const WeaponInfo& cur = weaponInfo(p.weapon);
        title = p.weapons[cursor] ? sel.name : "???";
        desc = p.weapons[cursor] ? sel.desc : "Sold by BOLT-7 in the Sanctuary.";
        float dps = p.attack * sel.damageMul / sel.cooldown, curDps = p.attack * cur.damageMul / cur.cooldown;
        extra = "DPS " + fmt("%.0f", dps) + "  (" + (dps >= curDps ? "+" : "") + fmt("%.0f", dps - curDps) + " vs equipped)";
    } else if (tab == 1) {
        for (int i = 0; i < RELIC_COUNT; i++) {
            float rx = x + 80 + (i % 6) * 100.0f, ry = y + 130 + (i / 6) * 130.0f;
            if (i == cursor) al_draw_filled_rounded_rectangle(rx - 44, ry - 44, rx + 44, ry + 44, 6, 6, hex(TIME, 0.2f));
            if (p.relics[i]) drawRelicIcon(g, i, rx, ry, 64);
            else {
                al_draw_circle(rx, ry, 32, hex(0x40505A), 2);
                text(g.assets.medium, hex(0x40505A), rx, ry - 16, ALLEGRO_ALIGN_CENTRE, "?");
            }
        }
        const RelicInfo& r = relicInfo(cursor);
        title = p.relics[cursor] ? r.name : "Unknown Relic";
        desc = p.relics[cursor] ? r.desc : (r.price > 0 ? "Sold by BOLT-7." : "Found in chests, rewards or bosses.");
        extra = p.relics[cursor] ? std::string("Rarity: ") + rarityName(r.rarity) : "";
        text(g.assets.small, hex(0x8FA8B0), x + 40, y + 420, 0,
             "Relics owned: " + std::to_string(p.relicCount()) + " / " + std::to_string(RELIC_COUNT));
    } else {
        for (int i = 0; i < ITEM_COUNT; i++) {
            float ry = y + 90 + i * 80.0f;
            bool sel = i == cursor;
            if (sel) al_draw_filled_rounded_rectangle(x + 30, ry, x + 660, ry + 70, 4, 4, hex(TIME, 0.15f));
            drawItemIcon(g, i, x + 80, ry + 35, 3);
            text(g.assets.medium, hex(p.items[i] > 0 ? WHITE : 0x60707A), x + 140, ry + 18, 0, itemInfo(i).name);
            text(g.assets.medium, hex(GOLD), x + 620, ry + 18, ALLEGRO_ALIGN_RIGHT, "x" + std::to_string(p.items[i]));
        }
        title = itemInfo(cursor).name;
        desc = itemInfo(cursor).desc;
        extra = "[F] Use";
    }

    // 右側：說明 + 角色屬性
    float dx = x + 690, dy = y + 30;
    panel(dx, dy, 360, 250, hex(HERO), 0.6f);
    text(g.assets.medium, hex(GOLD), dx + 20, dy + 16, 0, title);
    wrapped(g.assets.small, hex(WHITE), dx + 20, dy + 66, 320, 28, desc);
    text(g.assets.small, hex(TIME), dx + 20, dy + 210, 0, extra);

    float sy = dy + 280;
    panel(dx, sy, 360, 270, hex(TIME), 0.6f);
    text(g.assets.medium, hex(TIME), dx + 20, sy + 12, 0, "LEVEL " + std::to_string(p.level));
    std::string rows[] = {
        "Max HP        " + fmt("%.0f", p.maxHp), "Max Energy    " + fmt("%.0f", p.maxEnergy),
        "Attack        " + fmt("%.1f", p.attack), "Defense       " + fmt("%.1f", p.defense),
        "Speed         " + fmt("%.0f", p.speed), "Crit Chance   " + fmt("%.0f%%", p.crit * 100),
        "Echo Damage   " + fmt("%.0f%%", p.echoPower * (p.relics[RELIC_PHANTOM_BLADE] ? 100.0 : 50.0)),
    };
    for (int i = 0; i < 7; i++) text(g.assets.small, hex(WHITE), dx + 24, sy + 60 + i * 28, 0, rows[i]);
    footer(g, y + h - 36, "[A/D] Tabs   [W/S] Select   [F] Equip / Use   [Esc] Close");
}

// ============================================================
//  升級三選一
// ============================================================
bool LevelUpPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    anim += cfg::DT;
    if (anim < 0.4f) return true;
    if (g.input.left()) { cursor = (cursor + 2) % 3; g.audio.play("select", 0.5f); }
    if (g.input.right()) { cursor = (cursor + 1) % 3; g.audio.play("select", 0.5f); }
    if (g.input.confirm()) {
        applyUpgrade(g.progress.player, cards[cursor]);
        g.audio.play("levelup");
        s.banner(tr("Upgrade: ") + tr(upgradeText(cards[cursor])));
        return false;
    }
    return true;
}

void LevelUpPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.6f));
    textShadow(g.assets.large, hex(GOLD), CX, 70, ALLEGRO_ALIGN_CENTRE, "LEVEL UP");
    text(g.assets.small, hex(0x8FA8B0), CX, 130, ALLEGRO_ALIGN_CENTRE,
         "Level " + std::to_string(g.progress.player.level) + "  -  Choose one upgrade");
    static const char* typeNames[UP_COUNT] = {"VITALITY", "CAPACITY", "POWER", "ARMOR", "SWIFTNESS", "RESONANCE", "PRECISION"};
    static const char* icons[UP_COUNT] = {"fx/glow", "fx/magic", "fx/slash", "fx/ring", "fx/trace", "fx/twirl", "fx/star"};
    for (int i = 0; i < 3; i++) {
        float t = std::min(1.0f, std::max(0.0f, (anim - i * 0.08f) * 4));   // 依序彈出
        float cw = 300, ch = 400;
        float cx = CX + (i - 1) * 340.0f, cy = 400 + (1 - t) * 80;
        bool sel = i == cursor;
        float lift = sel ? -14 : 0;
        unsigned rc = rarityColor(cards[i].rarity);
        if (sel) glow(g.assets.bmp("fx/glow"), cx, cy + lift, 520, hex(rc, 0.25f * t));
        panel(cx - cw / 2, cy - ch / 2 + lift, cw, ch, hex(rc, t), 0.92f * t);
        glow(g.assets.bmp(icons[cards[i].type]), cx, cy - 80 + lift, 150, hex(rc, 0.9f * t), (float)al_get_time() * (sel ? 1.0f : 0.2f));
        text(g.assets.small, hex(rc, t), cx, cy - ch / 2 + 20 + lift, ALLEGRO_ALIGN_CENTRE, rarityName(cards[i].rarity));
        text(g.assets.medium, hex(WHITE, t), cx, cy + 30 + lift, ALLEGRO_ALIGN_CENTRE, typeNames[cards[i].type]);
        text(g.assets.medium, hex(GOLD, t), cx, cy + 90 + lift, ALLEGRO_ALIGN_CENTRE, upgradeText(cards[i]));
    }
    footer(g, 650, "[A/D] Choose   [F] Confirm");
}

// ============================================================
//  暫停選單
// ============================================================
bool PausePanel::update(PlayScene& s) {
    Game& g = s.getGame();
    const int n = 6;
    if (g.input.up()) { cursor = (cursor + n - 1) % n; g.audio.play("select", 0.5f); }
    if (g.input.downKey()) { cursor = (cursor + 1) % n; g.audio.play("select", 0.5f); }
    if (g.input.back()) return false;
    if (g.input.confirm()) {
        g.audio.play("confirm", 0.6f);
        switch (cursor) {
        case 0: return false;
        case 1: s.openPanel(std::make_unique<InventoryPanel>()); return false;
        case 2: s.openPanel(std::make_unique<QuestPanel>()); return false;
        case 3: s.openPanel(std::make_unique<CodexPanel>()); return false;
        case 4: s.openPanel(std::make_unique<SettingsPanel>()); return false;
        case 5: s.returnToTitle(); return false;
        }
    }
    return true;
}

void PausePanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.6f));
    textShadow(g.assets.large, hex(TIME), CX, 110, ALLEGRO_ALIGN_CENTRE, "PAUSED");
    const char* opts[] = {"Resume", "Inventory", "Quest Log", "Codex & Achievements", "Settings", "Save & Quit to Title"};
    for (int i = 0; i < 6; i++) {
        float y = 230 + i * 62.0f;
        bool sel = i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(CX - 260, y - 8, CX + 260, y + 44, 4, 4, hex(TIME, 0.18f));
        text(g.assets.medium, hex(sel ? GOLD : WHITE), CX, y, ALLEGRO_ALIGN_CENTRE, opts[i]);
    }
    std::string area = s.world.map.title;
    footer(g, 640, tr(area) + tr("   |   Play time " + std::to_string((int)g.progress.stats.playTime / 60) + " min"));
}

// ============================================================
//  任務日誌
// ============================================================
bool QuestPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    return !(g.input.back() || g.input.confirm() || g.input.pressed(ALLEGRO_KEY_L));
}

void QuestPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    Progress& p = g.progress;
    float x = 160, y = 60, w = 960, h = 600;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.55f));
    panel(x, y, w, h, hex(GOLD));
    header(g, x, y, w, "QUEST LOG", GOLD);
    float cy = y + 80;
    for (int pass = 0; pass < 2; pass++) {
        text(g.assets.small, hex(pass == 0 ? GOLD : TIME), x + 40, cy, 0, pass == 0 ? "MAIN STORY" : "SIDE QUESTS");
        cy += 34;
        for (int i = 0; i < QUEST_COUNT; i++) {
            const QuestInfo& q = questInfo(i);
            if (q.main != (pass == 0) || p.quest[i] == QUEST_LOCKED) continue;
            bool done = p.quest[i] == QUEST_DONE;
            unsigned c = done ? 0x60807A : WHITE;
            al_draw_rectangle(x + 46, cy + 6, x + 62, cy + 22, hex(done ? TIME : GOLD), 2);
            if (done) {
                al_draw_line(x + 49, cy + 14, x + 53, cy + 19, hex(TIME), 2);
                al_draw_line(x + 53, cy + 19, x + 60, cy + 8, hex(TIME), 2);
            }
            text(g.assets.small, hex(done ? 0x60807A : GOLD), x + 80, cy, 0, q.title);
            text(g.assets.small, hex(c), x + 330, cy, 0, q.desc);
            cy += 34;
        }
        cy += 14;
    }
    footer(g, y + h - 36, "[Esc] Close");
}

// ============================================================
//  圖鑑、成就、統計
// ============================================================
bool CodexPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    int counts[4] = {ENEMY_KINDS, BOSS_KINDS, ACH_COUNT, 1};
    if (g.input.left()) { tab = (tab + 3) % 4; cursor = 0; g.audio.play("select", 0.5f); }
    if (g.input.right()) { tab = (tab + 1) % 4; cursor = 0; g.audio.play("select", 0.5f); }
    if (g.input.up()) cursor = (cursor + counts[tab] - 1) % counts[tab];
    if (g.input.downKey()) cursor = (cursor + 1) % counts[tab];
    return !g.input.back();
}

void CodexPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    Progress& p = g.progress;
    float x = 100, y = 50, w = 1080, h = 620;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.6f));
    panel(x, y, w, h, hex(ANOMALY));
    const char* tabs[4] = {"ENEMIES", "BOSSES", "ACHIEVEMENTS", "STATS"};
    for (int i = 0; i < 4; i++) {
        float tx = x + 40 + i * 250;
        if (i == tab) al_draw_filled_rounded_rectangle(tx, y + 16, tx + 230, y + 58, 4, 4, hex(ANOMALY, 0.25f));
        text(g.assets.medium, hex(i == tab ? GOLD : 0x8FA8B0), tx + 115, y + 20, ALLEGRO_ALIGN_CENTRE, tabs[i]);
    }
    ALLEGRO_BITMAP* tiles = g.assets.bmp("sprites/tileset");
    float ly = y + 90;
    if (tab == 0) {
        for (int i = 0; i < ENEMY_KINDS; i++) {
            float ry = ly + i * 60.0f;
            bool known = p.enemySeen[i] || p.enemyKilled[i];
            if (i == cursor) al_draw_filled_rounded_rectangle(x + 30, ry - 4, x + 470, ry + 52, 4, 4, hex(ANOMALY, 0.2f));
            const EnemyInfo& info = enemyInfo(i);
            draw::sprite(tiles, info.sx, info.sy, 16, 16, x + 44, ry, false, known ? al_map_rgb(255, 255, 255) : col(0, 0, 0), 3);
            text(g.assets.small, hex(known ? WHITE : 0x50606A), x + 110, ry + 12, 0, known ? info.name : "???");
            text(g.assets.small, hex(GOLD), x + 450, ry + 12, ALLEGRO_ALIGN_RIGHT, "x" + std::to_string(p.enemyKilled[i]));
        }
        const EnemyInfo& info = enemyInfo(cursor);
        bool known = p.enemySeen[cursor] || p.enemyKilled[cursor];
        panel(x + 510, ly, 530, 470, hex(ANOMALY), 0.5f);
        if (known) {
            draw::sprite(tiles, info.sx, info.sy, 16, 16, x + 715, ly + 30, false, al_map_rgb(255, 255, 255), 7);
            text(g.assets.medium, hex(GOLD), x + 775, ly + 160, ALLEGRO_ALIGN_CENTRE, info.name);
            wrapped(g.assets.small, hex(WHITE), x + 540, ly + 220, 470, 30, info.lore);
            text(g.assets.small, hex(TIME), x + 540, ly + 400, 0,
                 "HP " + fmt("%.0f", info.hp) + "   Damage " + fmt("%.0f", info.damage) + "   Defeated " +
                     std::to_string(p.enemyKilled[cursor]));
        } else {
            text(g.assets.medium, hex(0x50606A), x + 775, ly + 200, ALLEGRO_ALIGN_CENTRE, "Not yet encountered");
        }
    } else if (tab == 1) {
        static const char* names[BOSS_KINDS] = {"The Warden", "The Paradox", "The Forge Warden", "Chronos"};
        static const char* lore[BOSS_KINDS] = {
            "Aurelia's prison guardian. Its charge is unstoppable, but it never learned to turn. Make it hit the wall.",
            "An observation engine that sees two timelines. Its twin shield nodes must be struck at the same moment.",
            "The Foundry's foreman unit, rebuilt in fire. Leaves molten pools wherever it slams.",
            "The guardian intelligence of the Chrono Core. It froze a city to save it, and calls that mercy."};
        for (int i = 0; i < BOSS_KINDS; i++) {
            float ry = ly + i * 110.0f;
            bool known = p.bossKilled[i] > 0;
            if (i == cursor) al_draw_filled_rounded_rectangle(x + 30, ry - 4, x + w - 30, ry + 100, 4, 4, hex(ANOMALY, 0.2f));
            text(g.assets.medium, hex(known ? GOLD : 0x50606A), x + 50, ry + 4, 0, known ? names[i] : "???");
            if (known) wrapped(g.assets.small, hex(WHITE), x + 50, ry + 46, w - 120, 26, lore[i]);
            text(g.assets.small, hex(TIME), x + w - 50, ry + 10, ALLEGRO_ALIGN_RIGHT, "Defeated x" + std::to_string(p.bossKilled[i]));
        }
    } else if (tab == 2) {
        for (int i = 0; i < ACH_COUNT; i++) {
            float ry = ly + i * 56.0f;
            bool got = p.achievement[i];
            glow(g.assets.bmp("fx/star"), x + 70, ry + 18, 40, hex(got ? GOLD : 0x30404A, got ? 1.0f : 0.6f));
            text(g.assets.medium, hex(got ? GOLD : 0x60707A), x + 110, ry, 0, achievementInfo(i).title);
            text(g.assets.small, hex(got ? WHITE : 0x60707A), x + 520, ry + 8, 0, achievementInfo(i).desc);
        }
    } else {
        const PlayStats& st = p.stats;
        int m = (int)st.playTime / 60, sec = (int)st.playTime % 60;
        std::string rows[] = {
            "Play time            " + std::to_string(m) + "m " + std::to_string(sec) + "s",
            "Enemies defeated     " + std::to_string(st.kills),
            "  ...by your Echo    " + std::to_string(st.echoKills),
            "Perfect parries      " + std::to_string(st.parries),
            "Damage dealt         " + std::to_string(st.damageDealt),
            "Damage taken         " + std::to_string(st.damageTaken),
            "Deaths               " + std::to_string(st.deaths),
            "Shards collected     " + std::to_string(st.shardsEarned),
            "Chests opened        " + std::to_string(st.chestsOpened),
            "Survivors rescued    " + std::to_string(p.survivorsRescued()) + " / 3",
        };
        for (int i = 0; i < 10; i++) text(g.assets.medium, hex(WHITE), x + 120, ly + i * 46, 0, rows[i]);
    }
    footer(g, y + h - 36, "[A/D] Tabs   [W/S] Browse   [Esc] Close");
}

// ============================================================
//  時間之門（世界地圖）
// ============================================================
static bool chapterUnlocked(const Progress& p, int i) {
    switch (i) {
    case 0: return true;
    case 1: return p.quest[Q_MAIN_TALK] == QUEST_DONE;
    case 2: return p.has("boss_warden");
    case 3: return p.has("boss_paradox");
    default: return p.has("boss_forge");
    }
}

bool MapPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    anim += cfg::DT;
    if (g.input.left()) { cursor = (cursor + 4) % 5; g.audio.play("select", 0.5f); }
    if (g.input.right()) { cursor = (cursor + 1) % 5; g.audio.play("select", 0.5f); }
    if (g.input.confirm()) {
        if (!chapterUnlocked(g.progress, cursor)) { g.audio.play("error"); return true; }
        static const char* maps[5] = {"hub", "ch1", "ch2", "ch3", "core"};
        g.audio.play("teleport");
        s.travel(maps[cursor], -1, -1);
        return false;
    }
    return !g.input.back();
}

void MapPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    Progress& p = g.progress;
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, hex(0x05080C, 0.92f));
    glow(g.assets.bmp("fx/symbol"), CX, 330, 760, hex(TIME, 0.08f), anim * 0.1f);
    textShadow(g.assets.large, hex(TIME), CX, 40, ALLEGRO_ALIGN_CENTRE, "TIME GATE");
    static const float nx[5] = {180, 420, 640, 860, 1100};
    static const float ny[5] = {380, 260, 400, 250, 330};
    static const unsigned nc[5] = {0xFFD27A, 0x78F4DF, 0xB49AEB, 0xFF8A3A, 0x9FC8FF};
    static const char* flags[5] = {"", "boss_warden", "boss_paradox", "boss_forge", "boss_chronos"};
    for (int i = 0; i < 4; i++) {
        bool on = chapterUnlocked(p, i + 1);
        al_draw_line(nx[i], ny[i], nx[i + 1], ny[i + 1], hex(on ? TIME : 0x30404A, on ? 0.7f : 0.5f), on ? 3.0f : 2.0f);
        if (on) {
            float t = std::fmod(anim * 0.5f + i * 0.25f, 1.0f);
            glow(g.assets.bmp("fx/glow"), nx[i] + (nx[i + 1] - nx[i]) * t, ny[i] + (ny[i + 1] - ny[i]) * t, 30, hex(TIME));
        }
    }
    for (int i = 0; i < 5; i++) {
        bool open = chapterUnlocked(p, i);
        bool sel = i == cursor;
        float r = sel ? 34.0f : 26.0f;
        if (open) glow(g.assets.bmp("fx/glow"), nx[i], ny[i], sel ? 180.0f : 110.0f, hex(nc[i], 0.6f));
        al_draw_filled_circle(nx[i], ny[i], r, hex(0x0B1821));
        al_draw_circle(nx[i], ny[i], r, hex(open ? nc[i] : 0x40505A), sel ? 4.0f : 2.0f);
        if (i > 0 && p.has(flags[i])) glow(g.assets.bmp("fx/star"), nx[i], ny[i], 40, hex(GOLD));
        text(g.assets.small, hex(open ? WHITE : 0x50606A), nx[i], ny[i] + r + 10, ALLEGRO_ALIGN_CENTRE,
             open ? std::string(chapterName(i)).substr(std::string(chapterName(i)).find('-') + 2) : "LOCKED");
    }
    // 下方說明（有章節插畫就顯示）
    ALLEGRO_BITMAP* cg = g.assets.bmp("cg/chapter" + std::to_string(cursor));
    float by = 500;
    panel(140, by, 1000, 180, hex(nc[cursor]));
    float tx = 170;
    if (cg && chapterUnlocked(p, cursor)) {
        float bw = (float)al_get_bitmap_width(cg), bh = (float)al_get_bitmap_height(cg);
        al_draw_scaled_bitmap(cg, 0, 0, bw, bh, 160, by + 20, 250, 140, 0);
        tx = 440;
    }
    static const char* desc[5] = {
        "Return to the Sanctuary. Rest, trade with BOLT-7 and talk to the survivors.",
        "Overgrown streets frozen mid-step. Patrol units still walk their routes. Guarded by The Warden.",
        "Where the Core was born. Laser grids, double switches, and an Eye that sees two timelines.",
        "Furnaces that never cooled. Conveyor belts, fire vents and volatile barrels. Guarded by The Forge Warden.",
        "Floating ruins around the shattered heart of time. Chronos waits at the summit.",
    };
    text(g.assets.medium, hex(nc[cursor]), tx, by + 24, 0, chapterName(cursor));
    wrapped(g.assets.small, hex(chapterUnlocked(p, cursor) ? WHITE : 0x60707A), tx, by + 76, 1120 - tx, 28,
            chapterUnlocked(p, cursor) ? desc[cursor] : "Restore the previous Time Anchor to unlock this chapter.");
    footer(g, 690, "[A/D] Select   [F] Travel   [Esc] Close");
}

// ============================================================
//  設定（共用）
// ============================================================
bool updateSettingsUI(Game& g, int& cursor) {
    const int n = 5;
    Input& in = g.input;
    if (in.up()) { cursor = (cursor + n - 1) % n; g.audio.play("select", 0.5f); }
    if (in.downKey()) { cursor = (cursor + 1) % n; g.audio.play("select", 0.5f); }
    int dir = (in.right() ? 1 : 0) - (in.left() ? 1 : 0);
    bool toggle = in.confirm() || dir != 0;
    Settings& s = g.settings;
    if (cursor == 0 && dir) s.musicVolume = std::clamp(s.musicVolume + dir * 0.1f, 0.0f, 1.0f);
    if (cursor == 1 && dir) { s.sfxVolume = std::clamp(s.sfxVolume + dir * 0.1f, 0.0f, 1.0f); g.audio.setSfxVolume(s.sfxVolume); g.audio.play("shard"); }
    if (cursor == 2 && toggle) s.screenShake = !s.screenShake;
    if (cursor == 3 && toggle) s.fullscreen = !s.fullscreen;
    g.applySettings();
    if ((cursor == 4 && in.confirm()) || in.back()) {
        s.save(cfg::SETTINGS_FILE);
        g.audio.play("back", 0.6f);
        return false;
    }
    return true;
}

void drawSettingsUI(Game& g, int cursor, float x, float y) {
    const Settings& s = g.settings;
    std::string labels[5] = {"Music Volume", "Sound Effects", "Screen Shake", "Fullscreen", "Back"};
    for (int i = 0; i < 5; i++) {
        float ry = y + i * 64.0f;
        bool sel = i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(x - 20, ry - 8, x + 620, ry + 46, 4, 4, hex(TIME, 0.18f));
        text(g.assets.medium, hex(sel ? GOLD : WHITE), x, ry, 0, labels[i]);
        if (i < 2) {
            float v = i == 0 ? s.musicVolume : s.sfxVolume;
            bar(x + 330, ry + 12, 220, 14, v, hex(TIME), hex(0x1A2A30));
            text(g.assets.small, hex(WHITE), x + 600, ry + 6, ALLEGRO_ALIGN_RIGHT, std::to_string((int)std::round(v * 100)) + "%");
        } else if (i < 4) {
            bool on = i == 2 ? s.screenShake : s.fullscreen;
            text(g.assets.medium, hex(on ? TIME : 0x8FA8B0), x + 600, ry, ALLEGRO_ALIGN_RIGHT, on ? "ON" : "OFF");
        }
    }
}

bool SettingsPanel::update(PlayScene& s) { return updateSettingsUI(s.getGame(), cursor); }

void SettingsPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, col(0, 0, 0, 0.65f));
    panel(300, 120, 680, 440, hex(TIME));
    header(g, 300, 120, 680, "SETTINGS");
    drawSettingsUI(g, cursor, 340, 210);
    footer(g, 600, "[W/S] Select   [A/D] Adjust   [Esc] Back");
}

// ============================================================
//  Game Over
// ============================================================
bool GameOverPanel::update(PlayScene& s) {
    Game& g = s.getGame();
    anim += cfg::DT;
    if (anim < 1.0f) return true;
    if (g.input.up() || g.input.downKey()) { cursor = 1 - cursor; g.audio.play("select", 0.5f); }
    if (g.input.confirm()) {
        g.audio.play("confirm");
        if (cursor == 0) s.retry();
        else s.returnToTitle();
        return false;
    }
    return true;
}

void GameOverPanel::draw(PlayScene& s) {
    Game& g = s.getGame();
    float k = std::min(1.0f, anim);
    al_draw_filled_rectangle(0, 0, cfg::SCREEN_W, cfg::SCREEN_H, hex(0x14040A, 0.75f * k));
    glow(g.assets.bmp("fx/symbol"), CX, 260, 600, hex(DANGER, 0.15f * k), anim * 0.2f);
    textShadow(g.assets.title, hex(DANGER, k), CX, 170, ALLEGRO_ALIGN_CENTRE, "TIMELINE COLLAPSED");
    text(g.assets.small, hex(0xC0A0A8, k), CX, 290, ALLEGRO_ALIGN_CENTRE, "Your echo fades... but the Gauntlet remembers.");
    const char* opts[2] = {s.challenge() ? "Retry Boss Rush" : "Rewind to Last Checkpoint", "Return to Title"};
    for (int i = 0; i < 2; i++) {
        float y = 400 + i * 70.0f;
        bool sel = i == cursor;
        if (sel) al_draw_filled_rounded_rectangle(CX - 280, y - 8, CX + 280, y + 46, 4, 4, hex(DANGER, 0.25f * k));
        text(g.assets.medium, hex(sel ? GOLD : WHITE, k), CX, y, ALLEGRO_ALIGN_CENTRE, opts[i]);
    }
}
