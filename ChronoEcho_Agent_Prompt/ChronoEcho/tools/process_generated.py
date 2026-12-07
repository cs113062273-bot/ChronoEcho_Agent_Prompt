"""
ChatGPT 生成圖片的後製工具（離線工具，遊戲執行時不需要）。

用法：
    python tools/process_generated.py            產生所有遊戲素材
    python tools/process_generated.py --preview  另外輸出 contact sheet 到 assets_src/preview/

原圖放在 assets_src/generated/（檔名照 ART ID，見 ASSET_MANIFEST.md）。原圖不會被修改。

做的事情只有三種：
1. 插畫（背景、Logo、立繪、CG）→ 等比例縮放。
2. 角色動畫（主角、NPC、Boss）→ 從大圖裁出每一格，用「同一個縮放比例」縮小，
   對齊腳底（或浮空 Boss 的身體），排成固定大小的格子：一列 = 一個動作。
3. 遺物 → 每個遺物一列待機動畫（第 0 格就是背包圖示）＋一列特效動畫。

遊戲端只要知道「格子邊長」和「第幾列第幾格」就能畫（見 Draw.h 的 draw::cell）。
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
GEN = ROOT / "assets_src" / "generated"
ASSETS = ROOT / "assets"
PREVIEW = ROOT / "assets_src" / "preview"


# ------------------------------------------------------------
#  基本工具
# ------------------------------------------------------------
def load(name):
    """讀原圖，並把半透明的背景霧氣（alpha < 128）清成完全透明。"""
    im = Image.open(GEN / name).convert("RGBA")
    a = np.array(im)
    a[a[:, :, 3] < 128] = 0
    return Image.fromarray(a)


def save(im, rel):
    out = ASSETS / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    im.save(out)
    print(f"  -> {out.relative_to(ROOT)}  {im.size[0]}x{im.size[1]}")


def shrink(im, scale):
    """縮小並保持像素感：先用預乘 alpha 做面積平均，再把透明度二值化。"""
    w, h = max(1, round(im.width * scale)), max(1, round(im.height * scale))
    small = im.convert("RGBa").resize((w, h), Image.BOX).convert("RGBA")
    a = np.array(small)
    a[:, :, 3] = np.where(a[:, :, 3] >= 110, 255, 0)
    a[a[:, :, 3] == 0] = 0
    return Image.fromarray(a)


def bbox(im):
    """不透明像素的外框 (x0, y0, x1, y1)；全透明時回傳 None。"""
    return im.getchannel("A").getbbox()


def mass_center(im):
    """alpha 的重心，用來對齊特效（不受零星粒子影響）。"""
    a = np.array(im.getchannel("A"), dtype=float)
    ys, xs = np.nonzero(a)
    return (xs.mean(), ys.mean()) if len(xs) else (im.width / 2, im.height / 2)


def match_offset(template, frame):
    """在 frame 中找出和 template 最像的位置（二值遮罩的互相關，用 FFT 計算）。
    用在浮空 Boss：讓每一格的身體都對齊待機第 0 格，動畫才不會抖。"""
    k = 4  # 先縮小 4 倍加速
    t = np.array(template.getchannel("A").reduce(k), dtype=float) > 0
    f = np.array(frame.getchannel("A").reduce(k), dtype=float) > 0
    H, W = f.shape[0] + t.shape[0], f.shape[1] + t.shape[1]
    corr = np.fft.irfft2(np.fft.rfft2(f, (H, W)) * np.conj(np.fft.rfft2(t, (H, W))), (H, W))
    corr = corr[: f.shape[0], : f.shape[1]]   # 只取 template 左上角落在 frame 內的位移
    y, x = np.unravel_index(np.argmax(corr), corr.shape)
    return x * k, y * k


def place(frame, scale, anchor, cell, dst):
    """把 frame 縮小 scale 倍，讓 frame 裡的 anchor 點落在格子的 dst 點。"""
    small = shrink(frame, scale)
    out = Image.new("RGBA", (cell, cell))
    ox, oy = round(dst[0] - anchor[0] * scale), round(dst[1] - anchor[1] * scale)
    out.alpha_composite(small, (max(0, ox), max(0, oy)),
                        (max(0, -ox), max(0, -oy), small.width, small.height))
    return out


def pack(rows, cell):
    """rows = [[格子圖, ...], ...] → 一張 atlas（一列一個動作）。"""
    cols = max(len(r) for r in rows)
    sheet = Image.new("RGBA", (cols * cell, len(rows) * cell))
    for r, frames in enumerate(rows):
        for c, img in enumerate(frames):
            sheet.alpha_composite(img, (c * cell, r * cell))
    return sheet


def cover(im, w, h):
    """等比例縮放並裁切成 w x h（像 CSS 的 background-size: cover）。"""
    s = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS)
    left, top = (im.width - w) // 2, (im.height - h) // 2
    return im.crop((left, top, left + w, top + h))


def preview(sheet, name, cell, zoom=2):
    """輸出放大的 contact sheet（深色底 + 格線）方便人工檢查。"""
    if "--preview" not in sys.argv:
        return
    PREVIEW.mkdir(parents=True, exist_ok=True)
    bg = Image.new("RGBA", sheet.size, (34, 38, 56, 255))
    bg.alpha_composite(sheet)
    big = bg.resize((sheet.width * zoom, sheet.height * zoom), Image.NEAREST)
    px = big.load()
    for x in range(0, big.width, cell * zoom):
        for y in range(big.height):
            px[x, y] = (90, 90, 120, 255)
    for y in range(0, big.height, cell * zoom):
        for x in range(big.width):
            px[x, y] = (90, 90, 120, 255)
    big.save(PREVIEW / name)


# ------------------------------------------------------------
#  1. 插畫
# ------------------------------------------------------------
def illustrations():
    print("[illustrations]")
    save(cover(Image.open(GEN / "ART-02.png").convert("RGB"), 1920, 1080), "ui/menu_bg.png")
    logo = Image.open(GEN / "ART-03.png").convert("RGBa")
    logo = logo.resize((1200, round(logo.height * 1200 / logo.width)), Image.LANCZOS).convert("RGBA")
    save(logo, "ui/logo.png")
    for i, pid in enumerate(["hero", "iris", "kai", "mina", "bolt", "researcher", "worker", "watcher"]):
        im = Image.open(GEN / f"ART-2{i}.png").convert("RGBa")
        im = im.resize((round(im.width * 720 / im.height), 720), Image.LANCZOS).convert("RGBA")
        save(im, f"portraits/{pid}.png")
    for i, name in enumerate(["chapter0", "chapter1", "chapter2", "chapter3", "chapter4", "ending_true", "ending_normal"]):
        save(cover(Image.open(GEN / f"ART-3{i}.png").convert("RGB"), 1920, 1080), f"cg/{name}.png")


# ------------------------------------------------------------
#  2. 主角與 NPC（格子 32 px；腳底對齊格子底邊往上 1 px）
# ------------------------------------------------------------
CHAR_CELL = 32


def hero():
    print("[hero]")
    sheet = load("ART-01.png")
    colw = sheet.width / 12          # 原圖是 12 格平均排開
    scale = 31 / 175                 # 最高的一格約 175 px → 縮成 31 px
    frames = []
    for c in range(12):
        box = (round(c * colw), 200, round((c + 1) * colw), 470)
        frame = sheet.crop(box)
        anchor = (colw / 2, 443 - 200)  # 格子中心、腳底 y=443
        frames.append(place(frame, scale, anchor, CHAR_CELL, (CHAR_CELL / 2, CHAR_CELL - 1)))
    out = pack([frames], CHAR_CELL)
    save(out, "sprites/hero.png")
    preview(out, "hero.png", CHAR_CELL, 4)


def npcs():
    print("[npcs]")
    sheet = load("ART-50.png")       # 2 欄 x 6 列，每格約 362 px
    cw, ch = sheet.width / 2, sheet.height / 6
    scale = 30 / 340
    rows = []
    for r in range(6):
        row = []
        for c in range(2):
            frame = sheet.crop((round(c * cw), round(r * ch), round((c + 1) * cw), round((r + 1) * ch)))
            b = bbox(frame)
            row.append(place(frame, scale, (cw / 2, b[3]), CHAR_CELL, (CHAR_CELL / 2, CHAR_CELL - 1)))
        rows.append(row)
    # 遊戲讀取的版面：2 欄（待機兩格）x 6 列（iris, kai, mina, researcher, worker, watcher）
    out = pack(rows, CHAR_CELL)
    save(out, "sprites/npcs.png")
    preview(out, "npcs.png", CHAR_CELL, 4)


# ------------------------------------------------------------
#  3. Boss（格子 256 px；所有 Boss 的 atlas 列順序相同，對應 Boss.h 的 BossAnim）
#     0 IDLE 待機  1 MOVE 移動  2 WINDUP 蓄力  3 ATTACK 出招  4 DASH 衝鋒
#     5 CAST 範圍招式/召喚  6 HURT 受創/暈眩  7 DEATH 死亡
#  沒有對應動作的 Boss 就重複使用別列，讓程式碼不用特例。
# ------------------------------------------------------------
BOSS_CELL = 256
FLOAT_GAP = 72   # 浮空 Boss 身體底部離格子底邊幾 px（要和 Boss::footY 一致）
ANIMS = ["IDLE", "MOVE", "WINDUP", "ATTACK", "DASH", "CAST", "HURT", "DEATH"]


def golem_boss(src):
    """ART-10（守衛）、ART-13（熔爐守衛）：同樣是 7 欄 x 4 列的規則格子，腳底對齊。"""
    sheet = load(src)
    cw, ch = sheet.width / 7, sheet.height / 4
    baseline = [223, 456, 690, 925]          # 每一列的腳底 y
    scale = 84 / 215                         # 身高約 215 px → 84 px（遊戲中約 56 世界像素）

    def f(r, c):
        box = (round(c * cw), round(r * ch), round((c + 1) * cw), round((r + 1) * ch))
        frame = sheet.crop(box)
        anchor = (cw / 2, baseline[r] - box[1])
        return place(frame, scale, anchor, BOSS_CELL, (BOSS_CELL / 2, BOSS_CELL - 8))

    return {
        "IDLE": [f(0, 0), f(0, 1), f(0, 2), f(0, 3)],
        "MOVE": [f(0, 5), f(0, 6), f(1, 0), f(1, 1)],
        "WINDUP": [f(1, 2), f(1, 3), f(1, 4)],
        "ATTACK": [f(1, 5), f(1, 6)],
        "DASH": [f(2, 0), f(2, 1), f(2, 2)],
        "CAST": [f(2, 3), f(2, 4), f(2, 5)],
        "HURT": [f(2, 6), f(3, 0), f(3, 1), f(3, 2)],
        "DEATH": [f(3, 3), f(3, 4), f(3, 5), f(3, 6)],
    }


def boss_warden():
    return golem_boss("ART-10.png")


def boss_forge():
    return golem_boss("ART-13.png")


def floating_boss(src, cells, scale):
    """浮空 Boss：原圖不是規則格子，所以手動指定每一格的範圍，
    再用 match_offset 讓每格身體對齊待機第 0 格。
    cells 裡的每一格可以是原圖上的範圍 (x0, y0, x1, y1)，或是已經裁好的圖（補圖用）。"""
    sheet = load(src)
    first = sheet.crop(cells["IDLE"][0])
    fb = bbox(first)
    template = first.crop(fb)
    # 錨點 = 待機第 0 格身體外框的「底邊中心」→ 放在格子底邊往上 FLOAT_GAP px（下面留空間給地面法陣）
    t_anchor = ((fb[2] - fb[0]) / 2, fb[3] - fb[1])
    out = {}
    for anim, boxes in cells.items():
        frames = []
        for box in boxes:
            frame = sheet.crop(box) if isinstance(box, tuple) else box
            # 只拿上半部（身體）來比對，避免地上的法陣影響對齊
            top = bbox(frame)[1]
            body = frame.crop((0, top, frame.width, min(frame.height, top + round(template.height * 1.1))))
            dx, dy = match_offset(template, body)
            dy += top
            frames.append(place(frame, scale, (dx + t_anchor[0], dy + t_anchor[1]), BOSS_CELL,
                                (BOSS_CELL / 2, BOSS_CELL - FLOAT_GAP)))
        out[anim] = frames
    return out


def boss_paradox():
    r0 = [(50, 0, 360, 245), (375, 0, 690, 245), (695, 0, 1010, 245), (1020, 0, 1340, 245)]
    charge = [(10, 245, 300, 490), (295, 245, 575, 490), (570, 245, 860, 490)]
    hurt = [(30, 760, 290, 1000), (290, 760, 530, 1000), (530, 760, 790, 1000)]
    # 召喚動作用補圖 ART-11_cast.png（4 格平均排開）。補圖的原始比例和主圖不同，
    # 先依「身體寬度」縮放成和主圖待機格一樣大，再交給同一套對齊流程
    cast_sheet = load("ART-11_cast.png")
    cw = cast_sheet.width / 4
    casts = [cast_sheet.crop((round(c * cw), 0, round((c + 1) * cw), cast_sheet.height)) for c in range(4)]
    idle_w = bbox(load("ART-11.png").crop(r0[0]))
    ratio = (idle_w[2] - idle_w[0]) / (bbox(casts[0])[2] - bbox(casts[0])[0])
    casts = [c.resize((round(c.width * ratio), round(c.height * ratio)), Image.LANCZOS) for c in casts]
    return floating_boss("ART-11.png", {
        "IDLE": r0, "MOVE": r0, "WINDUP": charge[:2], "ATTACK": charge[2:],
        "DASH": r0, "CAST": casts, "HURT": hurt, "DEATH": hurt,
    }, 100 / 225)


def boss_chronos():
    r0 = [(20, 0, 380, 235), (380, 0, 750, 235), (750, 0, 1110, 235), (1110, 0, 1530, 235)]
    charge = [(20, 235, 380, 455), (380, 235, 750, 455), (750, 235, 1110, 455), (1110, 235, 1530, 455)]
    death = [(20, 665, 380, 890), (380, 665, 750, 890), (750, 665, 1110, 890), (1110, 665, 1530, 890)]
    return floating_boss("ART-12.png", {
        "IDLE": r0, "MOVE": r0, "WINDUP": charge, "ATTACK": [(10, 450, 340, 665)],
        "DASH": r0, "CAST": [(760, 445, 1130, 680)], "HURT": [(1140, 450, 1510, 665)],
        "DEATH": death,
    }, 120 / 215)


def bosses():
    print("[bosses]  frames per row (must match src/BossFrames.h)")
    for name, make in [("warden", boss_warden), ("paradox", boss_paradox), ("chronos", boss_chronos),
                       ("forge", boss_forge)]:
        clips = make()
        counts = [len(clips[a]) for a in ANIMS]
        print(f"  {name:8s} {counts}")
        out = pack([clips[a] for a in ANIMS], BOSS_CELL)
        save(out, f"sprites/boss_{name}.png")
        preview(out, f"boss_{name}.png", BOSS_CELL, 1)


# ------------------------------------------------------------
#  4. 遺物（ui/relics.png：12 列 x 6 格待機動畫，第 0 格 = 圖示）
#          （fx/relic_vfx.png：12 列 x 8 格特效動畫，沒有特效的列是空的）
# ------------------------------------------------------------
ICON_CELL, ICON_FRAMES = 64, 6
VFX_CELL, VFX_FRAMES = 96, 8

# 每個遺物：待機格的範圍（原圖座標）、特效格的範圍
# 待機格通常是第一列平均排開；特效格從實際圖片量出來（tools 的分析結果）
RELICS = [
    # 00 Echo Battery：第 1 列待機、第 3 列充能脈衝（圖片最下方有白色雜點，範圍刻意避開）
    dict(idle=[(c * 278 + 110, 10, c * 278 + 300, 300) for c in range(6)],
         vfx=[(60, 640, 175, 848), (240, 640, 395, 848), (440, 615, 625, 860), (640, 615, 855, 870),
              (855, 615, 1090, 872), (1090, 615, 1310, 860), (1330, 640, 1525, 848), (1550, 660, 1730, 848)]),
    # 01 Phantom Blade：第 4 列是「幽靈刀＋新月斬」
    dict(idle=[(c * 256, 0, c * 256 + 256, 215) for c in range(6)],
         vfx=[(c * 256, 590, c * 256 + 256, 770) for c in range(6)], vfx_center=True),
    # 02 Fractured Clock：第 3 列是時鐘法陣展開
    dict(idle=[(c * 256, 0, c * 256 + 256, 280) for c in range(6)],
         vfx=[(20 + c * 187, 545, 20 + (c + 1) * 187, 760) for c in range(8)]),
    # 03 Golden Circuit：六角形護盾組合 → 消散
    dict(idle=[(c * 256, 0, c * 256 + 256, 260) for c in range(6)],
         vfx=[(0, 560, 150, 770), (150, 560, 385, 770), (385, 560, 575, 770), (575, 560, 765, 770),
              (765, 560, 960, 770), (960, 560, 1150, 770), (1150, 560, 1340, 770)]),
    # 04 Phase Engine：雙噴射尾焰
    dict(idle=[(c * 234, 90, c * 234 + 234, 290) for c in range(6)],
         vfx=[(40, 690, 150, 830), (150, 690, 310, 830), (310, 690, 490, 830), (490, 690, 685, 830),
              (685, 690, 890, 830), (890, 690, 1075, 830), (1075, 690, 1260, 830), (1260, 690, 1420, 830)]),
    # 05 Bloodless Core（結晶心臟）：紅色脈衝環
    dict(idle=[(60 + c * 295, 30, 60 + (c + 1) * 295, 330) for c in range(5)],
         vfx=[(60, 700, 200, 950), (200, 700, 410, 950), (410, 700, 635, 950), (635, 700, 895, 950),
              (895, 700, 1110, 950), (1110, 700, 1320, 950), (1320, 700, 1500, 950)]),
    # 06 Quantum Lens：特效是另外補的一張圖 ART-40_relic_06_vfx.png（8 格平均排開）
    dict(idle=[(c * 300, 40, c * 300 + 300, 340) for c in range(4)],
         vfx=[(round(c * 271.5), 200, round((c + 1) * 271.5), 520) for c in range(8)],
         vfx_src="ART-40_relic_06_vfx.png", vfx_center=True),
    # 07 Resonance Crystal：紫色共鳴法陣
    dict(idle=[(c * 245 + 30, 20, c * 245 + 275, 250) for c in range(6)],
         vfx=[(30 + c * 212, 520, 30 + (c + 1) * 212, 700) for c in range(7)]),
    # 08 Chrono Magnet：綠色磁力弧
    dict(idle=[(30 + c * 230, 130, 30 + (c + 1) * 230, 380) for c in range(6)],
         vfx=[(40, 800, 180, 950), (180, 800, 340, 950), (340, 800, 490, 950), (490, 800, 645, 950),
              (645, 800, 800, 950), (800, 800, 955, 950), (955, 800, 1110, 950), (1110, 800, 1240, 950)]),
    # 09 Thorn Matrix：粉紅尖刺爆發
    dict(idle=[(60 + c * 270, 40, 60 + (c + 1) * 270, 280) for c in range(5)],
         vfx=[(70, 600, 200, 860), (200, 600, 390, 860), (390, 600, 590, 860), (590, 600, 850, 860),
              (850, 600, 1060, 860), (1060, 600, 1250, 860), (1250, 600, 1400, 860)]),
    # 10 Rewind Heart：金色倒轉箭頭
    dict(idle=[(200 + c * 280, 20, 200 + (c + 1) * 280, 280) for c in range(5)],
         vfx=[(50, 630, 260, 860), (290, 630, 510, 860), (520, 630, 760, 860), (770, 630, 1010, 860),
              (1020, 630, 1260, 860), (1260, 630, 1520, 860), (1520, 630, 1730, 860)]),
    # 11 Overclock Coil：橘青色電弧
    dict(idle=[(80 + c * 333, 60, 80 + (c + 1) * 333, 290) for c in range(5)],
         vfx=[(60, 640, 230, 850), (260, 640, 480, 850), (500, 640, 730, 850), (735, 640, 985, 850),
              (985, 640, 1250, 850), (1260, 640, 1510, 850), (1540, 640, 1720, 850)]),
]


def even_pick(frames, n):
    """把 k 格平均展開成 n 格（格數不夠時某些格會停留久一點）。"""
    return [frames[min(len(frames) - 1, i * len(frames) // n)] for i in range(n)]


def relics():
    print("[relics]")
    icon_rows, vfx_rows = [], []
    for i, spec in enumerate(RELICS):
        sheet = load(f"ART-40_relic_{i:02d}.png")
        crops = [sheet.crop(box) for box in spec["idle"]]
        # 同一個遺物的所有待機格用同一個縮放比例（以最大的一格為準），並以 alpha 重心對齊
        size = max(max(b[2] - b[0], b[3] - b[1]) for b in (bbox(c) for c in crops))
        scale = (ICON_CELL - 4) / size
        row = [place(c, scale, mass_center(c), ICON_CELL, (ICON_CELL / 2, ICON_CELL / 2)) for c in crops]
        icon_rows.append(even_pick(row, ICON_FRAMES))

        vrow = []
        if spec["vfx"]:
            vsheet = load(spec["vfx_src"]) if "vfx_src" in spec else sheet
            crops = [vsheet.crop(box) for box in spec["vfx"]]
            size = max(max(b[2] - b[0], b[3] - b[1]) for b in (bbox(c) for c in crops))
            scale = (VFX_CELL - 4) / size
            for c, box in zip(crops, spec["vfx"]):
                center = ((box[2] - box[0]) / 2, (box[3] - box[1]) / 2) if spec.get("vfx_center") else mass_center(c)
                vrow.append(place(c, scale, center, VFX_CELL, (VFX_CELL / 2, VFX_CELL / 2)))
            vrow = even_pick(vrow, VFX_FRAMES)
        vfx_rows.append(vrow or [Image.new("RGBA", (VFX_CELL, VFX_CELL))])
    icons = pack(icon_rows, ICON_CELL)
    save(icons, "ui/relics.png")
    preview(icons, "relics.png", ICON_CELL, 2)
    vfx = pack(vfx_rows, VFX_CELL)
    save(vfx, "fx/relic_vfx.png")
    preview(vfx, "relic_vfx.png", VFX_CELL, 1)


# ------------------------------------------------------------
#  5. 地圖道具（sprites/props.png，格子 48 px，腳底對齊）
#     列 0：時間錨（存檔點）待機  列 1：時間錨啟動（存檔時播放一次）  列 2：古書（告示牌）待機
# ------------------------------------------------------------
PROP_CELL = 48


def props():
    print("[props]")
    anchor = load("ART-60_save_anchor.png")
    book = load("ART-61_lore_book.png")

    def row(sheet, boxes, height):
        crops = [sheet.crop(b) for b in boxes]
        scale = height / max(bbox(c)[3] - bbox(c)[1] for c in crops)
        out = []
        for c in crops:
            b = bbox(c)
            out.append(place(c, scale, ((c.width) / 2, b[3]), PROP_CELL, (PROP_CELL / 2, PROP_CELL - 2)))
        return out

    cw = anchor.width / 6
    idle = row(anchor, [(round(c * cw), 20, round((c + 1) * cw), 300) for c in range(6)], 40)
    active = row(anchor, [(round(c * cw), 300, round((c + 1) * cw), 580) for c in range(6)], 40)
    bw = book.width / 5
    books = row(book, [(round(c * bw), 0, round((c + 1) * bw), 260) for c in range(5)], 30)
    out = pack([idle, active, even_pick(books, 6)], PROP_CELL)
    save(out, "sprites/props.png")
    preview(out, "props.png", PROP_CELL, 3)


def main():
    if not GEN.exists():
        print("Put generated images in", GEN.relative_to(ROOT), "and run again.")
        return
    illustrations()
    hero()
    npcs()
    bosses()
    relics()
    props()
    print("Done. Run the game and check each image, then update ASSET_MANIFEST.md.")


if __name__ == "__main__":
    main()
