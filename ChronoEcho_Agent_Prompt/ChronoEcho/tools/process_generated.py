"""
ChatGPT 生成圖片的後製工具（離線工具，遊戲執行時不需要）。

用法：
    python tools/process_generated.py

把生成的圖片照 ASSET_REQUESTS.md 的檔名放進 assets_src/generated/，
這個工具會把「有找到的」每一張圖處理好，放到 assets/ 的最終路徑：
    像素圖（主角、Boss、NPC、遺物）→ nearest-neighbor 縮小 8 倍、透明度二值化
    插畫（立繪、背景、CG）         → 高品質縮放成遊戲需要的大小
找不到的檔案會跳過，所以可以分批執行。原始檔不會被修改。
"""
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
GEN = ROOT / "assets_src" / "generated"
ASSETS = ROOT / "assets"


def load(name):
    path = GEN / name
    if not path.exists():
        return None
    print("found", name)
    return Image.open(path).convert("RGBA")


def pixelize(im, w, h):
    """把放大 8 倍的像素圖縮回原尺寸：取每格中心像素，並讓透明度只有 0 或 255。"""
    small = im.resize((w, h), Image.NEAREST)
    px = small.load()
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            px[x, y] = (r, g, b, 255 if a >= 128 else 0)
    return small


def cover(im, w, h):
    """等比例縮放並裁切成 w x h（像 CSS 的 background-size: cover）。"""
    s = max(w / im.width, h / im.height)
    im = im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS)
    left, top = (im.width - w) // 2, (im.height - h) // 2
    return im.crop((left, top, left + w, top + h))


def save(im, rel):
    out = ASSETS / rel
    out.parent.mkdir(parents=True, exist_ok=True)
    im.save(out)
    print("  ->", out.relative_to(ROOT), im.size)


def main():
    if not GEN.exists():
        GEN.mkdir(parents=True)
        print("Put generated images in", GEN.relative_to(ROOT), "and run again.")
        return

    # 批次 A
    im = load("ART-01_hero_sheet.png")
    if im:
        save(pixelize(im, 192, 16), "sprites/hero.png")
    im = load("ART-02_menu_bg.png")
    if im:
        save(cover(im, 1920, 1080).convert("RGB"), "ui/menu_bg.png")
    im = load("ART-03_logo.png")
    if im:
        save(im, "ui/logo.png")

    # 批次 B：Boss
    for art, name, size in [("ART-10", "warden", 64), ("ART-11", "paradox", 64), ("ART-12", "chronos", 96)]:
        im = load(f"{art}_boss_{name}.png")
        if im:
            save(pixelize(im, size, size), f"sprites/boss_{name}.png")

    # 批次 C：立繪（高度 720 已經夠清楚，遊戲中顯示 360）
    for i, pid in enumerate(["hero", "iris", "kai", "mina", "bolt", "researcher", "worker", "watcher"]):
        im = load(f"ART-2{i}_portrait_{pid}.png")
        if im:
            h = 720
            save(im.resize((round(im.width * h / im.height), h), Image.LANCZOS), f"portraits/{pid}.png")

    # 批次 D：CG
    for i, name in enumerate(["chapter0", "chapter1", "chapter2", "chapter3", "chapter4", "ending_true", "ending_normal"]):
        im = load(f"ART-3{i}_{name}.png")
        if im:
            save(cover(im, 1920, 1080).convert("RGB"), f"cg/{name}.png")

    # 批次 E：12 個遺物圖示 → 384x32 橫條（缺的格子會是空白，最好 12 張都到齊再執行）
    icons = [load(f"ART-40_relic_{i:02d}.png") for i in range(12)]
    if any(icons):
        sheet = Image.new("RGBA", (32 * 12, 32), (0, 0, 0, 0))
        for i, im in enumerate(icons):
            if im:
                sheet.paste(pixelize(im, 32, 32), (i * 32, 0))
        save(sheet, "ui/relics.png")

    # 批次 F：NPC（2 欄 x 6 列）
    im = load("ART-50_npcs.png")
    if im:
        save(pixelize(im, 32, 96), "sprites/npcs.png")

    print("Done. Run the game and check each image, then update ASSET_REQUESTS.md / ASSET_MANIFEST.md.")


if __name__ == "__main__":
    main()
