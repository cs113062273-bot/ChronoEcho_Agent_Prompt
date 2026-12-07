#pragma once
// ============================================================
//  劇情與 NPC 對話文字（遊戲內文字全部為英文）
//  talkTo() 會依照目前進度回傳不同台詞，並在需要時推進任務。
// ============================================================
#include <string>
#include <vector>
#include "Progress.h"

struct DialogLine {
    std::string speaker;    // 顯示名稱
    std::string portrait;   // 立繪 id（assets/portraits/<id>.png；沒有就用像素圖代替）
    std::string text;
};

struct Conversation {
    std::vector<DialogLine> lines;
    std::string after;      // 對話結束後要做的事："shop"、"rescue"、"" …
    std::string reward;     // 對話結束後顯示的獲得物品文字
};

Conversation talkTo(const std::string& npcId, Progress& p);

std::vector<std::string> introStory();                 // 開場劇情（逐頁）
std::vector<DialogLine> bossLastWords(int bossKind);   // 前三隻 Boss 倒下後的對話（Boss 遺言 + 艾莉絲通訊）
std::vector<DialogLine> chronosFinalWords();           // 最終 Boss 倒下後
std::vector<std::string> endingStory(bool trueEnding); // 結局文字
const char* chapterName(int chapter);
