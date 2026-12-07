#include "Lang.h"
#include <cctype>
#include <fstream>
#include <unordered_map>
#include <vector>

static int currentLang = LANG_EN;
static std::unordered_map<std::string, std::string> zh;   // 英文 → 中文

void setLanguage(int lang) { currentLang = (lang >= 0 && lang < LANG_COUNT) ? lang : LANG_EN; }
int language() { return currentLang; }
const char* languageName(int lang) { return lang == LANG_ZH ? "繁體中文" : "English"; }

// 把翻譯檔裡的 \n 換成真正的換行
static std::string unescape(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == 'n') { out += '\n'; i++; }
        else out += s[i];
    }
    return out;
}

int loadTranslations(const std::string& path) {
    std::ifstream in(path);
    if (!in) return 0;
    zh.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();   // Windows 換行
        if (line.empty() || line[0] == '#') continue;
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        zh[unescape(line.substr(0, tab))] = unescape(line.substr(tab + 1));
    }
    return (int)zh.size();
}

std::string tr(const std::string& english) {
    if (currentLang == LANG_EN || english.empty()) return english;
    auto it = zh.find(english);
    if (it != zh.end()) return it->second;

    // 找不到原句：把數字（例如 6、3.2）換成 {} 再查一次，查到就把數字依序填回去
    std::string key;
    std::vector<std::string> numbers;
    for (size_t i = 0; i < english.size();) {
        if (std::isdigit((unsigned char)english[i])) {
            size_t j = i;
            while (j < english.size() && (std::isdigit((unsigned char)english[j]) ||
                                          (english[j] == '.' && j + 1 < english.size() &&
                                           std::isdigit((unsigned char)english[j + 1]))))
                j++;
            numbers.push_back(english.substr(i, j - i));
            key += "{}";
            i = j;
        } else {
            key += english[i++];
        }
    }
    if (numbers.empty()) return english;
    it = zh.find(key);
    if (it == zh.end()) return english;
    std::string out;
    const std::string& t = it->second;
    size_t n = 0;
    for (size_t i = 0; i < t.size(); i++) {
        if (t[i] == '{' && i + 1 < t.size() && t[i + 1] == '}' && n < numbers.size()) {
            out += numbers[n++];
            i++;
        } else {
            out += t[i];
        }
    }
    return out;
}
