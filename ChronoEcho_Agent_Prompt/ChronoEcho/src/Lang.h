#pragma once
// ============================================================
//  語言（英文 / 繁體中文）。純 C++，不依賴 Allegro，所以可以單元測試。
//
//  做法很單純：程式裡的文字一律寫英文，畫到畫面上之前呼叫 tr() 查表。
//  - 英文模式：tr() 原樣回傳。
//  - 中文模式：在 assets/lang/zh_TW.txt 找對應的中文；找不到就顯示英文（不會當掉）。
//  - 字串裡的數字會自動變成 {}，例如 "LV 6" 會查 "LV {}"，再把 6 填回去。
//  draw::text、draw::wrapped 會自動呼叫 tr()，所以大部分程式碼不用改。
// ============================================================
#include <string>

enum Language { LANG_EN = 0, LANG_ZH = 1, LANG_COUNT };

void setLanguage(int lang);   // 超出範圍時當成英文
int language();
const char* languageName(int lang);   // "English" / "繁體中文"（選單顯示用）

// 讀取翻譯檔：每行「英文<Tab>中文」，# 開頭是註解，\n 代表換行。回傳讀到幾條。
int loadTranslations(const std::string& path);

// 把英文翻成目前的語言
std::string tr(const std::string& english);
