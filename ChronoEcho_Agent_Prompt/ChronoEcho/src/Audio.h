#pragma once
#include <allegro5/allegro_audio.h>
#include <map>
#include <string>

// 背景音樂（串流播放、循環）與音效。
// 擁有所有 ALLEGRO_SAMPLE 與目前的 ALLEGRO_AUDIO_STREAM。
class Audio {
public:
    ~Audio();
    bool init();

    void playMusic(const std::string& name, bool loop = true);  // 同一首不會重新開始
    void stopMusic();
    void setMusicPaused(bool paused);
    void play(const std::string& sfx, float gain = 1.0f, float speed = 1.0f);

    void setMusicVolume(float v);
    void setSfxVolume(float v) { sfxVolume = v; }
    float getMusicVolume() const { return musicVolume; }
    float getSfxVolume() const { return sfxVolume; }
    const std::string& currentMusic() const { return current; }

private:
    std::map<std::string, ALLEGRO_SAMPLE*> samples;
    ALLEGRO_AUDIO_STREAM* stream = nullptr;
    std::string current;
    float musicVolume = 0.6f;
    float sfxVolume = 0.8f;
    bool ready = false;
};
