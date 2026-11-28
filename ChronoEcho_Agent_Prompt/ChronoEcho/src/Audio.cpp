#include "Audio.h"
#include <allegro5/allegro.h>
#include <cstdio>

Audio::~Audio() {
    stopMusic();
    for (auto& kv : samples) al_destroy_sample(kv.second);
}

bool Audio::init() {
    if (!al_reserve_samples(32)) {
        std::fprintf(stderr, "[Audio] no audio device, running silent\n");
        return false;
    }
    const char* names[] = {"hit", "hit_heavy", "shield", "swing", "shoot", "enemy_shoot", "laser",
                           "dash", "echo", "explode", "boom", "parry", "shard", "heal", "select",
                           "confirm", "back", "error", "door", "plate", "levelup", "quest", "hurt",
                           "step", "rift", "blip", "shockwave", "chest", "teleport", "buy"};
    for (const char* n : names) {
        std::string path = std::string("assets/audio/sfx/") + n + ".ogg";
        ALLEGRO_SAMPLE* s = al_load_sample(path.c_str());
        if (s) samples[n] = s;
        else std::fprintf(stderr, "[Audio] missing sfx %s\n", path.c_str());
    }
    ready = true;
    return true;
}

void Audio::playMusic(const std::string& name, bool loop) {
    if (!ready || name == current) return;
    stopMusic();
    std::string path = "assets/audio/music/" + name + ".ogg";
    stream = al_load_audio_stream(path.c_str(), 4, 2048);
    if (!stream) {
        std::fprintf(stderr, "[Audio] missing music %s\n", path.c_str());
        return;
    }
    al_set_audio_stream_playmode(stream, loop ? ALLEGRO_PLAYMODE_LOOP : ALLEGRO_PLAYMODE_ONCE);
    al_set_audio_stream_gain(stream, musicVolume);
    al_attach_audio_stream_to_mixer(stream, al_get_default_mixer());
    current = name;
}

void Audio::stopMusic() {
    if (stream) {
        al_destroy_audio_stream(stream);
        stream = nullptr;
    }
    current.clear();
}

void Audio::setMusicPaused(bool paused) {
    if (stream) al_set_audio_stream_playing(stream, !paused);
}

void Audio::setMusicVolume(float v) {
    musicVolume = v;
    if (stream) al_set_audio_stream_gain(stream, v);
}

void Audio::play(const std::string& sfx, float gain, float speed) {
    if (!ready) return;
    auto it = samples.find(sfx);
    if (it == samples.end()) return;
    al_play_sample(it->second, gain * sfxVolume, 0.0f, speed, ALLEGRO_PLAYMODE_ONCE, nullptr);
}
