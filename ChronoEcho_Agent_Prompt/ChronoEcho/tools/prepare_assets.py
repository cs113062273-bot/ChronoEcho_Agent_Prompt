"""
離線素材處理工具（只在開發時執行，遊戲本身不依賴 Python）。

用法：
    python tools/prepare_assets.py <下載資料夾>

<下載資料夾> 內需要有：
    scifi_tileset.png             Thetra00 SciFi Dungeon Tileset (CC0)
    ex/scifi, ex/impact, ex/ui     Kenney 音效包解壓後 (CC0)
    ex/particles                   Kenney Particle Pack 解壓後 (CC0)
    music/*.ogg, music/darkpack/ogg/*.ogg   OpenGameArt CC0 配樂
    fonts/Cubic_11.ttf, fonts/Oxanium.ttf   OFL 字型

做的事情：複製、改成有意義的檔名、縮小粒子貼圖、配樂音量標準化。
"""
import shutil
import subprocess
import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
ASSETS = ROOT / "assets"
SRC = ROOT / "assets_src"


def copy(src: Path, dst: Path):
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(src, dst)
    print("copy", src.name, "->", dst.relative_to(ROOT))


def main(dl: Path):
    # ---------- 圖片 ----------
    copy(dl / "scifi_tileset.png", ASSETS / "sprites" / "tileset.png")
    copy(dl / "scifi_tileset.png", SRC / "scifi_tileset_original.png")

    particles = dl / "ex" / "particles" / "PNG (Transparent)"
    fx = {  # 遊戲內名稱 : (Kenney 檔名, 輸出尺寸)
        "glow": ("light_01.png", 128),
        "ring": ("circle_05.png", 128),
        "slash": ("slash_02.png", 128),
        "spark": ("spark_01.png", 64),
        "star": ("star_04.png", 64),
        "smoke": ("smoke_04.png", 64),
        "magic": ("magic_02.png", 128),
        "twirl": ("twirl_02.png", 128),
        "flare": ("flare_01.png", 128),
        "scorch": ("scorch_01.png", 64),
        "trace": ("trace_01.png", 64),
        "symbol": ("symbol_01.png", 128),
    }
    for name, (file, size) in fx.items():
        im = Image.open(particles / file).convert("RGBA")
        im = im.resize((size, size), Image.LANCZOS)
        out = ASSETS / "fx" / f"{name}.png"
        out.parent.mkdir(parents=True, exist_ok=True)
        im.save(out)
        print("fx", file, "->", out.relative_to(ROOT))

    # ---------- 音效 ----------
    sci = dl / "ex" / "scifi" / "Audio"
    imp = dl / "ex" / "impact" / "Audio"
    ui = dl / "ex" / "ui" / "Audio"
    sfx = {
        "hit": imp / "impactPunch_medium_000.ogg",
        "hit_heavy": imp / "impactPlate_heavy_001.ogg",
        "shield": imp / "impactMetal_heavy_002.ogg",
        "swing": sci / "forceField_000.ogg",
        "shoot": sci / "laserRetro_000.ogg",
        "enemy_shoot": sci / "laserSmall_002.ogg",
        "laser": sci / "laserLarge_001.ogg",
        "dash": sci / "forceField_002.ogg",
        "echo": sci / "forceField_003.ogg",
        "explode": sci / "explosionCrunch_000.ogg",
        "boom": sci / "lowFrequency_explosion_000.ogg",
        "parry": imp / "impactBell_heavy_000.ogg",
        "shard": ui / "drop_002.ogg",
        "heal": ui / "maximize_003.ogg",
        "select": ui / "select_002.ogg",
        "confirm": ui / "confirmation_002.ogg",
        "back": ui / "back_002.ogg",
        "error": ui / "error_004.ogg",
        "door": sci / "doorOpen_001.ogg",
        "plate": ui / "switch_003.ogg",
        "levelup": ui / "maximize_008.ogg",
        "quest": ui / "question_002.ogg",
        "hurt": imp / "impactSoft_heavy_001.ogg",
        "step": imp / "footstep_concrete_001.ogg",
        "rift": sci / "forceField_004.ogg",
        "blip": ui / "click_002.ogg",
        "shockwave": sci / "laserLarge_003.ogg",
        "chest": ui / "open_002.ogg",
        "teleport": sci / "forceField_001.ogg",
        "buy": ui / "confirmation_004.ogg",
    }
    for name, path in sfx.items():
        copy(path, ASSETS / "audio" / "sfx" / f"{name}.ogg")

    # ---------- 配樂（ffmpeg 音量標準化並轉成 ogg） ----------
    music_dir = dl / "music"
    dark = music_dir / "darkpack" / "ogg"
    music = {
        "menu": dark / "title.ogg",
        "hub": music_dir / "ObservingTheStar.ogg",
        "city": music_dir / "OutThere.ogg",
        "lab": music_dir / "MyVeryOwnDeadShip.ogg",
        "factory": music_dir / "Factory.ogg",
        "core": music_dir / "GalacticTemple.ogg",
        "boss": dark / "urgent.ogg",
        "final_boss": music_dir / "Pressure.ogg",
        "ending": dark / "sector.ogg",
        "victory": dark / "victory.ogg",
        "gameover": dark / "pulse.ogg",
    }
    for name, path in music.items():
        out = ASSETS / "audio" / "music" / f"{name}.ogg"
        out.parent.mkdir(parents=True, exist_ok=True)
        subprocess.run(
            ["ffmpeg", "-y", "-loglevel", "error", "-i", str(path),
             "-af", "loudnorm=I=-18:TP=-2", "-ar", "44100", "-ac", "2",
             "-c:a", "libvorbis", "-q:a", "3", str(out)],
            check=True)
        print("music", path.name, "->", out.relative_to(ROOT))

    # ---------- 字型與授權 ----------
    copy(dl / "fonts" / "Cubic_11.ttf", ASSETS / "fonts" / "Cubic_11.ttf")
    copy(dl / "fonts" / "Oxanium.ttf", ASSETS / "fonts" / "Oxanium.ttf")
    copy(dl / "fonts" / "Cubic_OFL.txt", SRC / "licenses" / "Cubic_11_OFL.txt")
    copy(dl / "fonts" / "Oxanium_OFL.txt", SRC / "licenses" / "Oxanium_OFL.txt")
    copy(dl / "ex" / "scifi" / "License.txt", SRC / "licenses" / "Kenney_SciFi_Sounds_CC0.txt")
    copy(dl / "ex" / "impact" / "License.txt", SRC / "licenses" / "Kenney_Impact_Sounds_CC0.txt")
    copy(dl / "ex" / "ui" / "License.txt", SRC / "licenses" / "Kenney_Interface_Sounds_CC0.txt")
    copy(dl / "ex" / "particles" / "License.txt", SRC / "licenses" / "Kenney_Particle_Pack_CC0.txt")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(1)
    main(Path(sys.argv[1]))
