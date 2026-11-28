"""
原創主角與 NPC 像素圖產生器（離線工具，遊戲執行時不需要）。

主角「時間修復者」：兜帽、琥珀色外套、青色護目鏡與圍巾。
每格 16x16，朝右；遊戲中朝左時水平翻轉。

輸出：
    assets/sprites/hero.png   12 格橫排（見 FRAMES）
    assets/sprites/npcs.png   每列一位 NPC，2 格待機動畫

若之後拿到 ChatGPT 生成或手繪的正式主角圖，只要維持相同的格子排列，
直接覆蓋 hero.png 即可，不需改程式。
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent

# 上半身（第 0~11 列）
UPPER_IDLE = [
    "................",
    "......KKKK......",
    ".....KhhhhK.....",
    "....KhHHHHHK....",
    "....KHHHKVVK....",
    "....KHHKVvVK....",
    "....KHHHKKKK....",
    "...KKSSSSSSK....",
    "..KsSSSSSSSsK...",
    "..Ks.KCCGCCK....",
    ".....KCCGCcK....",
    ".....KcCCCcK....",
]
UPPER_RUN = UPPER_IDLE[:7] + [
    "...KKSSSSSSK....",
    ".KssSSSSSSSsK...",
    "Kss..KCCGCCK....",
    ".....KCCGCcK....",
    ".....KcCCCcK....",
]
UPPER_ATTACK = UPPER_IDLE[:9] + [
    "..Ks.KCCGCCCCCK.",
    ".....KCCGCcKKKK.",
    ".....KcCCCcK....",
]

# 腿（第 12~15 列）
LEGS_IDLE = [
    ".....KLLKLLK....",
    ".....KLK.KLK....",
    ".....KBK.KBK....",
    ".....KKK.KKK....",
]
LEGS_RUN_A = [
    "....KLLKKLLK....",
    "....KLK..KLKK...",
    "...KBK....KBK...",
    "...KKK....KKK...",
]
LEGS_RUN_B = [
    ".....KLLLLK.....",
    "......KLLK......",
    "......KBBK......",
    "......KKKK......",
]
LEGS_RUN_C = [
    "....KLLKKLLK....",
    "...KKLK..KLK....",
    "...KBK....KBK...",
    "...KKK....KKK...",
]

# (上半身, 腿, dx, dy)
FRAMES = [
    (UPPER_IDLE, LEGS_IDLE, 0, 0),    # 0 idle
    (UPPER_IDLE, LEGS_IDLE, 0, 0),    # 1 idle
    (UPPER_IDLE, LEGS_IDLE, 0, 1),    # 2 idle（呼吸下沉）
    (UPPER_IDLE, LEGS_IDLE, 0, 1),    # 3 idle
    (UPPER_RUN, LEGS_RUN_A, 0, 0),    # 4 run
    (UPPER_RUN, LEGS_RUN_B, 0, -1),   # 5 run
    (UPPER_RUN, LEGS_RUN_C, 0, 0),    # 6 run
    (UPPER_RUN, LEGS_RUN_B, 0, -1),   # 7 run
    (UPPER_ATTACK, LEGS_IDLE, 1, 0),  # 8 attack
    (UPPER_ATTACK, LEGS_RUN_A, 0, 0), # 9 attack
    (UPPER_RUN, LEGS_RUN_B, 1, 0),    # 10 dash
    (UPPER_IDLE, LEGS_IDLE, -1, 0),   # 11 hurt
]

HERO = {
    "K": "#14101c", "H": "#34465a", "h": "#56718c",
    "V": "#78f4df", "v": "#e0fffa", "S": "#3fd0bf", "s": "#23877f",
    "C": "#e9b76f", "c": "#b67a3c", "G": "#fff0c4",
    "L": "#2a2433", "B": "#5a3a2a",
}

# NPC 調色盤（同一套身形，不同服裝與臉）
NPCS = [
    # 艾瑞絲長老：白紫袍
    {"H": "#d9d2f0", "h": "#ffffff", "V": "#f0c8a0", "v": "#4a3050",
     "S": "#e9c46f", "s": "#a07d30", "C": "#7d5fb8", "c": "#523c80", "G": "#d8c8ff"},
    # 工程師凱：橘色工作服、黃色護目鏡
    {"H": "#8a5a32", "h": "#b07a48", "V": "#ffd84a", "v": "#fff6c0",
     "S": "#d94a4a", "s": "#902a2a", "C": "#5d7286", "c": "#3d4c5c", "G": "#aabbcc"},
    # 倖存者米娜：綠帽、米色外套
    {"H": "#3f7a52", "h": "#5fa070", "V": "#f2cfa8", "v": "#3a2a20",
     "S": "#ef849c", "s": "#a84a62", "C": "#e8dcc0", "c": "#b0a080", "G": "#ffffff"},
    # 倖存者：研究員（白袍）
    {"H": "#c8d4dc", "h": "#eef4f8", "V": "#f2cfa8", "v": "#2a2a40",
     "S": "#6aa8ff", "s": "#3a68b0", "C": "#f0f0f0", "c": "#b8c0c8", "G": "#ffffff"},
    # 倖存者：工廠工人（黃色安全帽）
    {"H": "#f0c030", "h": "#ffe070", "V": "#e8b890", "v": "#302018",
     "S": "#ff8040", "s": "#b05020", "C": "#4a5a3a", "c": "#303a24", "G": "#c0c080"},
    # 倖存者：時間核心守望者（深藍）
    {"H": "#283070", "h": "#4050a0", "V": "#b49aeb", "v": "#ffffff",
     "S": "#b49aeb", "s": "#6a50a8", "C": "#1c2450", "c": "#10183a", "G": "#8090ff"},
]


def rgba(hexstr):
    hexstr = hexstr.lstrip("#")
    return tuple(int(hexstr[i:i + 2], 16) for i in (0, 2, 4)) + (255,)


def check(rows, name):
    for i, r in enumerate(rows):
        assert len(r) == 16, f"{name} row {i} has {len(r)} chars: {r!r}"


def draw_frame(img, ox, oy, upper, legs, dx, dy, pal):
    def put(rows, base_y, sx, sy):
        for y, row in enumerate(rows):
            for x, ch in enumerate(row):
                if ch == ".":
                    continue
                px, py = x + sx, base_y + y + sy
                if 0 <= px < 16 and 0 <= py < 16:
                    img.putpixel((ox + px, oy + py), rgba(pal[ch]))
    put(legs, 12, 0, 0)
    put(upper, 0, dx, dy)


def main():
    for name, rows in [("UPPER_IDLE", UPPER_IDLE), ("UPPER_RUN", UPPER_RUN),
                       ("UPPER_ATTACK", UPPER_ATTACK), ("LEGS_IDLE", LEGS_IDLE),
                       ("LEGS_RUN_A", LEGS_RUN_A), ("LEGS_RUN_B", LEGS_RUN_B),
                       ("LEGS_RUN_C", LEGS_RUN_C)]:
        check(rows, name)

    out = ROOT / "assets" / "sprites"
    out.mkdir(parents=True, exist_ok=True)

    hero = Image.new("RGBA", (16 * len(FRAMES), 16), (0, 0, 0, 0))
    for i, (u, l, dx, dy) in enumerate(FRAMES):
        draw_frame(hero, i * 16, 0, u, l, dx, dy, HERO)
    hero.save(out / "hero.png")

    npc = Image.new("RGBA", (32, 16 * len(NPCS)), (0, 0, 0, 0))
    for row, p in enumerate(NPCS):
        pal = dict(HERO)
        pal.update(p)
        draw_frame(npc, 0, row * 16, UPPER_IDLE, LEGS_IDLE, 0, 0, pal)
        draw_frame(npc, 16, row * 16, UPPER_IDLE, LEGS_IDLE, 0, 1, pal)
    npc.save(out / "npcs.png")

    # 放大預覽（只給人看，不進遊戲）
    hero.resize((hero.width * 8, hero.height * 8), Image.NEAREST).save(ROOT / "assets_src" / "hero_preview_x8.png")
    npc.resize((npc.width * 8, npc.height * 8), Image.NEAREST).save(ROOT / "assets_src" / "npcs_preview_x8.png")
    print("hero.png / npcs.png written")


if __name__ == "__main__":
    main()
