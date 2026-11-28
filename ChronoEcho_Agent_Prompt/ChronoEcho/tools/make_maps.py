"""
地圖產生與檢查工具（離線，開發用）。

遊戲讀的是 assets/maps/*.txt —— 那些文字檔可以直接手動編輯。
這個腳本只是第一次製作時用來「挖房間、放物件」，並自動檢查：
  1. 每列寬度一致
  2. 從出生點 @ 走得到所有出口、NPC、寶箱、存檔點、Boss、敵人
     （閘門與隱藏牆視為可通過，因為遊戲中可以打開）

用法： python tools/make_maps.py
"""
from collections import deque
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "maps"


class Map:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.g = [["#"] * w for _ in range(h)]
        self.header = []
        self.chests = []   # (x, y, content)
        self.npcs = []     # (x, y, id)
        self.signs = []    # (x, y, text)

    def carve(self, x0, y0, x1, y1, ch="."):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.g[y][x] = ch

    def put(self, x, y, ch):
        assert 0 <= x < self.w and 0 <= y < self.h, (x, y, ch)
        self.g[y][x] = ch

    def many(self, ch, points):
        for x, y in points:
            self.put(x, y, ch)

    def chest(self, x, y, content):
        self.put(x, y, "$")
        self.chests.append((x, y, content))

    def npc(self, x, y, spec):
        self.put(x, y, "N")
        self.npcs.append((x, y, spec))

    def sign(self, x, y, text):
        self.put(x, y, "?")
        self.signs.append((x, y, text))

    def text(self):
        lines = list(self.header)
        # 依「由上到下、由左到右」排序，和遊戲載入時的順序一致
        for x, y, spec in sorted(self.npcs, key=lambda t: (t[1], t[0])):
            lines.append(f"npc {spec}")
        for x, y, t in sorted(self.signs, key=lambda t: (t[1], t[0])):
            lines.append(f"sign {t}")
        for x, y, c in sorted(self.chests, key=lambda t: (t[1], t[0])):
            lines.append(f"chest {c}")
        lines.append("---")
        lines += ["".join(r) for r in self.g]
        return "\n".join(lines) + "\n"


SOLID = set("#pkt*ST?")


def check(name, m):
    rows = ["".join(r) for r in m.g]
    assert all(len(r) == m.w for r in rows), name
    start = None
    for y, r in enumerate(rows):
        if "@" in r:
            start = (r.index("@"), y)
    assert start, f"{name}: no @"
    seen = {start}
    q = deque([start])
    while q:
        x, y = q.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            nx, ny = x + dx, y + dy
            if not (0 <= nx < m.w and 0 <= ny < m.h) or (nx, ny) in seen:
                continue
            if rows[ny][nx] in SOLID:
                continue
            seen.add((nx, ny))
            q.append((nx, ny))
    # 可互動的實心物件（S T ?）只要旁邊走得到即可
    problems = []
    for y, r in enumerate(rows):
        for x, c in enumerate(r):
            if c in "XYZNW$x12345678d" and (x, y) not in seen:
                problems.append((c, x, y))
            if c in "ST?":
                if not any((x + dx, y + dy) in seen for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    problems.append((c, x, y))
    if problems:
        raise SystemExit(f"{name}: unreachable {problems}")
    print(f"{name}: {m.w}x{m.h} OK ({len(seen)} reachable tiles)")


# ======================================================================
#  Chapter 0 — 最後庇護所
# ======================================================================
def hub():
    m = Map(40, 18)
    m.header = ["title The Last Sanctuary", "music hub", "theme 0"]
    m.carve(1, 1, 38, 16)
    # 時間之門小廳（北邊中央）
    m.carve(14, 1, 25, 4, "#")
    m.carve(17, 1, 22, 4)
    m.carve(17, 4, 22, 5)
    m.put(19, 2, "T")
    m.many("*", [(17, 1), (22, 1)])
    # 西側：長老的書房；東側：市場
    m.carve(1, 7, 7, 7, "#")
    m.carve(32, 7, 38, 7, "#")
    m.many("p", [(2, 1), (6, 1), (2, 5)])
    m.many("t", [(4, 1), (9, 1)])
    m.many("k", [(33, 1), (35, 1), (37, 3), (33, 5)])
    m.many("*", [(1, 1), (12, 1), (27, 1), (38, 1), (13, 8), (26, 8), (1, 16), (38, 16)])
    m.npc(6, 3, "iris")
    m.npc(34, 3, "bolt")
    # 中央廣場
    m.put(20, 7, "S")
    m.sign(16, 7, "SANCTUARY LOG: The Time Gate leads to every district you have unlocked. Save terminals fully restore you.")
    m.chest(23, 10, "item 0 2")
    # 西南：訓練場
    m.carve(1, 10, 10, 10, ",")
    m.many("d", [(3, 12), (6, 13), (3, 15)])
    m.sign(9, 11, "TRAINING YARD: Hit a dummy, summon your Echo (E), then hit it again as your past self does. Two hits within 0.4s = Resonance.")
    # 東南：凱的工坊、倖存者
    m.many("t", [(33, 15), (36, 15)])
    m.many("p", [(38, 12)])
    m.npc(32, 11, "kai")
    m.npc(27, 14, "mina@rescued_mina")
    m.npc(30, 15, "researcher@rescued_researcher")
    m.npc(35, 13, "worker@rescued_worker")
    for p in [(5, 4), (11, 3), (28, 5), (15, 12), (24, 14), (19, 9), (36, 9)]:
        m.put(*p, ",")
    m.put(20, 12, "@")
    return m


# ======================================================================
#  Chapter 1 — 沉寂之城
# ======================================================================
def ch1():
    m = Map(64, 36)
    m.header = ["title The Silent City", "music city", "theme 1",
                "exit X hub 19 6", "exit Y ch1_boss 12 16"]
    # A 出生廣場
    m.carve(1, 1, 14, 10)
    m.put(2, 2, "X")
    m.put(5, 6, "@")
    m.many("*", [(1, 9), (14, 1)])
    m.many("p", [(9, 1), (11, 1)])
    m.sign(7, 2, "CITY NOTICE: Patrol units guard the avenue. Dash (Space) through attacks and parry (Right Click) just before a hit.")
    # A → B
    m.carve(15, 4, 18, 6)
    # B 大道
    m.carve(19, 1, 44, 11)
    m.many("p", [(22, 1), (28, 1), (34, 1), (40, 1)])
    m.many("*", [(19, 11), (44, 11), (31, 6)])
    m.many("k", [(25, 8), (26, 8), (37, 3), (38, 3)])
    m.many("1", [(24, 4), (33, 9)])
    m.many("3", [(41, 5)])
    m.many("2", [(36, 8)])
    for p in [(20, 3), (27, 5), (30, 9), (35, 2), (42, 9), (23, 10), (39, 7)]:
        m.put(*p, ",")
    # B → C
    m.carve(45, 5, 46, 7)
    # C 東區（米娜）
    m.carve(47, 1, 62, 12)
    m.carve(47, 8, 54, 8, "#")
    m.many("p", [(48, 1), (52, 1)])
    m.many("k", [(60, 1), (61, 1), (62, 3)])
    m.many("1", [(52, 4)])
    m.many("3", [(58, 6)])
    m.npc(50, 11, "mina!rescued_mina")
    m.chest(61, 11, "shards 40")
    # B → D
    m.carve(22, 12, 24, 15)
    # D 市場廣場：壓力板謎題
    m.carve(1, 16, 40, 26)
    m.carve(17, 19, 17, 23, "#")   # 中間的矮牆，兩塊壓力板之間要繞一下
    m.put(10, 21, "a")
    m.put(24, 21, "a")
    m.sign(17, 17, "PRESSURE LOCK: Both plates must be held at once. Stand on one, walk to the other within 5 seconds, then summon your Echo (E).")
    m.many("1", [(6, 18), (30, 24)])
    m.many("2", [(34, 18)])
    m.many("3", [(4, 25)])
    m.many("p", [(1, 16), (40, 16)])
    m.many("*", [(12, 16), (28, 16)])
    m.many("x", [(31, 19), (32, 19)])
    for p in [(5, 20), (13, 24), (21, 18), (27, 25), (36, 22), (9, 17)]:
        m.put(*p, ",")
    # D → E（閘門 A）
    m.carve(41, 20, 44, 22)
    m.carve(42, 20, 42, 22, "A")
    # E 前往 Boss
    m.carve(45, 15, 62, 34)
    m.put(47, 17, "S")
    m.many("4", [(55, 24)])
    m.many("3", [(60, 19), (48, 30)])
    m.many("2", [(52, 31)])
    m.many("p", [(62, 15), (45, 34)])
    m.many("*", [(50, 15), (58, 15), (62, 28)])
    m.put(61, 33, "Y")
    m.chest(46, 33, "gear")
    # F 西南巷弄 + 隱藏房間
    m.carve(12, 27, 14, 27)
    m.carve(1, 28, 30, 34)
    m.many("5", [(8, 31), (20, 30)])
    m.many("1", [(25, 33)])
    m.chest(2, 33, "item 1 2")
    m.sign(28, 29, "A cracked wall... Old maintenance notes say a Shockwave (Q) can break through.")
    m.put(31, 31, "%")
    m.carve(32, 29, 38, 33)
    m.chest(37, 30, "relic 3")
    m.many("*", [(32, 29), (38, 33)])
    return m


def boss_arena(name, title, theme, music, bosskind, w=26, h=20, exit_needed=True, extra=None):
    m = Map(w, h)
    m.header = [f"title {title}", f"music {music}", f"theme {theme}", f"boss {bosskind}"]
    if exit_needed:
        m.header.append(f"exit X hub 19 6 boss_{bosskind}")
    m.carve(1, 1, w - 2, h - 2)
    cx = w // 2
    # Boss 與主角距離約 8 格，鏡頭取中點時兩者都在畫面內
    m.put(cx, 8 if h <= 20 else 10, "W")
    m.put(cx, h - 4, "@")
    if exit_needed:
        m.put(cx, 2, "X")
    m.many("*", [(1, 1), (w - 2, 1), (1, h - 2), (w - 2, h - 2)])
    if extra:
        extra(m)
    return m


# ======================================================================
#  Chapter 2 — 禁忌實驗室
# ======================================================================
def ch2():
    m = Map(64, 36)
    m.header = ["title The Forbidden Lab", "music lab", "theme 2",
                "exit X hub 19 6", "exit Y ch2_boss 13 16"]
    # A 入口
    m.carve(1, 1, 12, 9)
    m.put(2, 2, "X")
    m.put(5, 5, "@")
    m.many("p", [(1, 8), (12, 1), (12, 8)])
    m.many("t", [(7, 1), (9, 1)])
    m.sign(4, 1, "LAB MEMO: Laser grids cycle on and off. Watch the emitters, then move between pulses.")
    # 雷射走廊
    m.carve(13, 4, 34, 6)
    for x in (17, 20, 23, 26, 29):
        m.carve(x, 4, x, 6, "|")
    # B 樣本大廳
    m.carve(35, 1, 62, 12)
    m.many("p", [(36, 1), (39, 1), (42, 1), (45, 1), (48, 1), (51, 1)])
    m.many("t", [(58, 1), (60, 1)])
    m.many("6", [(44, 8)])
    m.many("7", [(55, 5)])
    m.many("3", [(50, 10), (60, 9)])
    m.many("*", [(35, 12), (62, 12)])
    m.chest(61, 3, "gear")
    for p in [(38, 6), (47, 4), (53, 9), (41, 11), (57, 7)]:
        m.put(*p, ",")
    # B → C
    m.carve(47, 13, 49, 15)
    # C 雙重開關室
    m.carve(30, 16, 62, 26)
    m.carve(45, 18, 46, 24, "#")
    m.put(34, 24, "a")
    m.put(56, 18, "a")
    for y in range(18, 25):
        m.put(50, y, "|")
    m.sign(32, 17, "DUAL LOCK: Two plates, one moment. Your Echo can hold the far plate for you.")
    m.many("8", [(40, 20)])
    m.many("7", [(58, 24)])
    m.many("6", [(38, 25)])
    m.many("p", [(30, 16), (62, 16)])
    m.many("*", [(30, 26), (62, 26)])
    # C → D（閘門 A）
    m.carve(26, 21, 29, 23)
    m.carve(27, 21, 27, 23, "A")
    # D 研究員的隔離區
    m.carve(1, 14, 25, 24)
    m.carve(1, 14, 8, 17, "#")
    m.npc(3, 22, "researcher!rescued_researcher")
    m.many("t", [(2, 24), (5, 24)])
    m.many("8", [(14, 18)])
    m.many("3", [(20, 23)])
    m.chest(10, 15, "item 3 1")
    m.put(16, 14, "S")
    for p in [(12, 20), (18, 16), (22, 21), (7, 20)]:
        m.put(*p, ",")
    # D → E
    m.carve(11, 25, 13, 27)
    # E 前往 Boss：第二道雷射與閘門 B
    m.carve(1, 28, 50, 34)
    for x in (16, 19, 22):
        m.carve(x, 28, x, 34, "|")
    m.put(6, 30, "b")
    m.put(30, 33, "b")
    m.carve(40, 28, 40, 34, "B")
    m.sign(3, 29, "WARNING: Containment door B requires two operators.")
    m.many("6", [(28, 30)])
    m.many("7", [(34, 29)])
    m.many("2", [(36, 33)])
    m.many("p", [(1, 34), (50, 28)])
    m.chest(48, 34, "shards 60")
    m.put(49, 31, "Y")
    return m


# ======================================================================
#  Chapter 3 — 熔火工廠
# ======================================================================
def ch3():
    m = Map(64, 38)
    m.header = ["title The Molten Foundry", "music factory", "theme 3",
                "exit X hub 19 6", "exit Y ch3_boss 12 16"]
    # A 入口平台
    m.carve(1, 1, 12, 10)
    m.put(2, 2, "X")
    m.put(5, 6, "@")
    m.many("k", [(10, 1), (11, 1), (12, 3)])
    m.sign(7, 1, "FOUNDRY SAFETY: Vents flare orange before they erupt. Barrels explode. Explosions hurt everyone.")
    # A → B 輸送帶走廊
    m.carve(13, 3, 30, 6)
    m.carve(13, 4, 30, 4, ">")
    m.carve(13, 5, 30, 5, "<")
    # B 熔爐大廳（岩漿與窄橋）
    m.carve(31, 1, 62, 14)
    m.carve(35, 4, 58, 11, "~")
    m.carve(35, 7, 58, 8)            # 中央橋
    m.carve(46, 4, 47, 11)           # 縱向橋
    m.many("^", [(40, 7), (43, 8), (50, 7), (54, 8)])
    m.many("4", [(33, 12)])
    m.many("5", [(52, 2), (60, 12)])
    m.many("3", [(46, 13)])
    m.many("x", [(38, 2), (39, 2), (56, 13), (57, 13)])
    m.many("*", [(31, 1), (62, 1), (31, 14), (62, 14)])
    m.chest(61, 7, "gear")
    # B → C
    m.carve(44, 15, 46, 17)
    # C 輸送帶工作區：壓力板謎題
    m.carve(20, 18, 62, 28)
    m.carve(24, 20, 58, 20, ">")
    m.carve(24, 26, 58, 26, "<")
    m.many("^", [(30, 23), (36, 23), (42, 23), (48, 23), (54, 23)])
    m.put(22, 23, "a")
    m.put(38, 22, "a")
    m.sign(21, 19, "LINE CONTROL: Hold both plates at once to release the freight door.")
    m.many("4", [(50, 24)])
    m.many("1", [(32, 19), (58, 27)])
    m.many("7", [(44, 27)])
    m.many("x", [(27, 24), (55, 22), (56, 22)])
    m.put(60, 19, "S")
    # C → D（閘門 A）
    m.carve(16, 22, 19, 24)
    m.carve(17, 22, 17, 24, "A")
    # D 工人的避難室 + 前往 Boss
    m.carve(1, 14, 15, 36)
    m.carve(16, 30, 50, 36)
    m.npc(3, 16, "worker!rescued_worker")
    m.many("k", [(1, 14), (2, 14), (14, 14)])
    m.many("5", [(8, 24), (26, 33)])
    m.many("4", [(10, 32)])
    m.many("3", [(36, 31)])
    m.many("^", [(20, 32), (24, 34), (30, 32), (34, 34), (40, 32)])
    m.many("x", [(12, 28), (13, 28), (44, 35)])
    m.chest(14, 20, "shards 70")
    m.put(49, 33, "Y")
    # 隱藏房間
    m.put(50, 31, "%")
    m.carve(51, 30, 58, 34)
    m.chest(57, 32, "relic 1")
    m.many("*", [(51, 30), (58, 34)])
    m.sign(47, 30, "Heat has cracked the east wall. Something glints behind it.")
    return m


# ======================================================================
#  Final Chapter — 時間核心
# ======================================================================
def core():
    m = Map(56, 36)
    m.header = ["title The Time Core", "music core", "theme 4",
                "exit X hub 19 6", "exit Y core_boss 15 18"]
    m.carve(1, 1, 54, 34, "~")       # 四周都是虛空
    # 平台們
    m.carve(2, 2, 12, 10)            # A 起點
    m.put(3, 3, "X")
    m.put(6, 6, "@")
    m.put(11, 9, "S")
    m.carve(13, 5, 20, 6)            # 橋
    m.carve(21, 1, 36, 12)           # B
    m.many("1", [(25, 4)])
    m.many("6", [(32, 9)])
    m.many("8", [(29, 3)])
    m.many("*", [(21, 1), (36, 1), (21, 12), (36, 12)])
    m.carve(37, 6, 42, 6)            # 橋
    m.carve(43, 2, 53, 14)           # C 守望者
    m.npc(50, 4, "watcher")
    m.many("7", [(46, 10)])
    m.many("3", [(52, 12)])
    m.chest(52, 2, "shards 80")
    m.carve(28, 13, 29, 18)          # B → D
    m.carve(48, 15, 49, 19)          # C → D
    m.carve(14, 19, 53, 26)          # D 中央大平台：最後的開關
    m.carve(30, 21, 32, 24, "~")
    m.put(18, 22, "a")
    m.put(44, 22, "a")
    m.sign(16, 20, "THE LAST LOCK: Two hearts, one heartbeat. Hold both seals at once.")
    m.many("2", [(24, 24)])
    m.many("4", [(38, 20)])
    m.many("5", [(50, 25)])
    m.many("7", [(36, 25)])
    m.carve(22, 27, 24, 28)          # D → E（閘門 A）
    m.carve(22, 28, 24, 28, "A")
    m.carve(4, 29, 40, 33)           # E 前往山頂
    m.many("6", [(12, 31)])
    m.many("8", [(30, 30)])
    m.many("3", [(36, 32)])
    m.chest(5, 33, "item 2 2")
    m.carve(4, 12, 6, 28)            # A → E 的長橋（另一條路，被閘門擋住之前可以撿寶箱）
    m.put(5, 20, "1")
    m.put(39, 31, "Y")
    m.put(37, 29, "S")
    return m


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    maps = {
        "hub": hub(),
        "ch1": ch1(),
        "ch1_boss": boss_arena("ch1_boss", "Warden's Yard", 1, "boss", "warden"),
        "ch2": ch2(),
        "ch2_boss": boss_arena("ch2_boss", "Observation Deck", 2, "boss", "paradox", w=28),
        "ch3": ch3(),
        "ch3_boss": boss_arena("ch3_boss", "The Crucible", 3, "boss", "forge",
                               extra=lambda m: (m.many("x", [(4, 4), (21, 4), (4, 15), (21, 15)]),
                                                m.carve(2, 8, 3, 11, "~"), m.carve(22, 8, 23, 11, "~"))),
        "core_boss": boss_arena("core_boss", "The Shattered Hour", 4, "final_boss", "chronos",
                                w=31, h=24, exit_needed=False,
                                extra=lambda m: (m.carve(1, 1, 2, 22, "~"), m.carve(28, 1, 29, 22, "~"))),
    }
    maps["core"] = core()
    for name, m in maps.items():
        check(name, m)
        (OUT / f"{name}.txt").write_text(m.text(), encoding="utf-8")


if __name__ == "__main__":
    main()
