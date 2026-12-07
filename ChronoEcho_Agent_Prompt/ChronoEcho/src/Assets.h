#pragma once
#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <map>
#include <string>

// 擁有所有圖片與字型（RAII：解構時統一釋放）。
// 其他物件只「借用」指標，不可以自己 destroy。
class Assets {
public:
    Assets() = default;
    ~Assets();
    Assets(const Assets&) = delete;             // 禁止複製，避免重複釋放
    Assets& operator=(const Assets&) = delete;

    bool loadAll();  // 載入必要素材；缺少必要檔案時回傳 false

    // 取得圖片；名稱例如 "tileset"、"fx/glow"、"portraits/iris"
    // 選用素材（例如 ChatGPT 生成的立繪）不存在時回傳 nullptr。
    ALLEGRO_BITMAP* bmp(const std::string& name) const;

    ALLEGRO_FONT* small = nullptr;   // 內文（像素中文字）
    ALLEGRO_FONT* medium = nullptr;  // 標題、選單
    ALLEGRO_FONT* large = nullptr;   // 大標題
    ALLEGRO_FONT* title = nullptr;   // Logo 英文字
    ALLEGRO_FONT* number = nullptr;  // 數字、HUD
    ALLEGRO_FONT* titleCjk = nullptr;   // Oxanium 沒有中文字：缺字時改用這兩個 Cubic 字型（fallback）
    ALLEGRO_FONT* numberCjk = nullptr;

private:
    bool loadBitmap(const std::string& name, bool required);
    std::map<std::string, ALLEGRO_BITMAP*> bitmaps;
};
