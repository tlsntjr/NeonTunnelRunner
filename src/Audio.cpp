#include "Audio.h"

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <vector>
#include <cmath>
#include <thread>
#include <atomic>
#include <cstring>

#pragma comment(lib, "winmm.lib")

static std::atomic<bool> g_bgmLoopRunning(false);
static std::thread g_bgmThread;

AudioManager& AudioManager::getInstance() {
    static AudioManager instance;
    return instance;
}

bool AudioManager::init() {
    initialized = true;
    return true;
}

// ==========================================
// 1. Windows MIDI 내장 음원 기반 BGM 루프 스레드
// ==========================================
void AudioManager::startBGM() {
    if (bgmRunning) return;
    bgmRunning = true;
    g_bgmLoopRunning = true;

    g_bgmThread = std::thread([]() {
        HMIDIOUT hMidi;
        if (midiOutOpen(&hMidi, 0, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return;

        // 채널 0: 38번 (Synth Bass 1), 채널 1: 80번 (Square Lead)
        midiOutShortMsg(hMidi, 0x0026C0); 
        midiOutShortMsg(hMidi, 0x0050C1); 

        int chordBaseNotes[4] = { 45, 41, 48, 43 }; // Am -> F -> C -> G

        while (g_bgmLoopRunning) {
            for (int chord = 0; chord < 4 && g_bgmLoopRunning; ++chord) {
                int baseNote = chordBaseNotes[chord];

                for (int step = 0; step < 8 && g_bgmLoopRunning; ++step) {
                    int noteOffset = 0;
                    if (step == 0 || step == 4) noteOffset = 0;
                    else if (step == 1 || step == 5) noteOffset = 12;
                    else if (step == 2 || step == 6) noteOffset = 7;
                    else if (step == 3 || step == 7) noteOffset = 19;

                    int bassNote = baseNote + noteOffset;
                    int leadNote = baseNote + 24 + ((step % 4) * 3);

                    DWORD noteOnBass = 0x000090 | (bassNote << 8) | (100 << 16);
                    DWORD noteOnLead = 0x000191 | (leadNote << 8) | (70 << 16);

                    midiOutShortMsg(hMidi, noteOnBass);
                    midiOutShortMsg(hMidi, noteOnLead);

                    Sleep(110);

                    DWORD noteOffBass = 0x000080 | (bassNote << 8) | (0 << 16);
                    DWORD noteOffLead = 0x000181 | (leadNote << 8) | (0 << 16);

                    midiOutShortMsg(hMidi, noteOffBass);
                    midiOutShortMsg(hMidi, noteOffLead);
                }
            }
        }

        midiOutReset(hMidi);
        midiOutClose(hMidi);
    });
}

void AudioManager::stopBGM() {
    if (!bgmRunning) return;
    g_bgmLoopRunning = false;
    if (g_bgmThread.joinable()) {
        g_bgmThread.join();
    }
    bgmRunning = false;
}

// ==========================================
// 2. 효과음 (PlaySoundA 비동기 메모리 재생)
// ==========================================
static void playSoundWithHeader(const std::vector<short>& pcmBuffer, int sampleRate = 22050) {
    int dataSize = static_cast<int>(pcmBuffer.size() * sizeof(short));
    int fileSize = 44 + dataSize;

    std::vector<char> wavHeader(fileSize);
    
    std::memcpy(&wavHeader[0], "RIFF", 4);
    *reinterpret_cast<int*>(&wavHeader[4]) = fileSize - 8;
    std::memcpy(&wavHeader[8], "WAVEfmt ", 8);
    *reinterpret_cast<int*>(&wavHeader[16]) = 16;
    *reinterpret_cast<short*>(&wavHeader[20]) = 1;
    *reinterpret_cast<short*>(&wavHeader[22]) = 1;
    *reinterpret_cast<int*>(&wavHeader[24]) = sampleRate;
    *reinterpret_cast<int*>(&wavHeader[28]) = sampleRate * 2;
    *reinterpret_cast<short*>(&wavHeader[32]) = 2;
    *reinterpret_cast<short*>(&wavHeader[34]) = 16;
    std::memcpy(&wavHeader[36], "data", 4);
    *reinterpret_cast<int*>(&wavHeader[40]) = dataSize;

    std::memcpy(&wavHeader[44], pcmBuffer.data(), dataSize);

    PlaySoundA(wavHeader.data(), NULL, SND_MEMORY | SND_ASYNC);
}

void AudioManager::playDashSFX() {
    const int sampleRate = 22050;
    const float duration = 0.15f;
    int totalSamples = static_cast<int>(sampleRate * duration);
    std::vector<short> buffer(totalSamples);

    float phase = 0.0f;
    for (int i = 0; i < totalSamples; ++i) {
        float progress = static_cast<float>(i) / totalSamples;
        float freq = 300.0f + progress * 900.0f;
        phase += 2.0f * 3.141592f * freq / sampleRate;
        float env = 1.0f - progress;
        buffer[i] = static_cast<short>(std::sin(phase) * 16000.0f * env);
    }

    playSoundWithHeader(buffer, sampleRate);
}

void AudioManager::playCrashSFX() {
    const int sampleRate = 22050;
    const float duration = 0.3f;
    int totalSamples = static_cast<int>(sampleRate * duration);
    std::vector<short> buffer(totalSamples);

    for (int i = 0; i < totalSamples; ++i) {
        float progress = static_cast<float>(i) / totalSamples;
        float noise = (static_cast<float>(rand()) / RAND_MAX) * 2.0f - 1.0f;
        float env = std::pow(1.0f - progress, 2.0f);
        buffer[i] = static_cast<short>(noise * 20000.0f * env);
    }

    playSoundWithHeader(buffer, sampleRate);
}

void AudioManager::cleanup() {
    stopBGM();
}

#else
AudioManager& AudioManager::getInstance() { static AudioManager instance; return instance; }
bool AudioManager::init() { return true; }
void AudioManager::startBGM() {}
void AudioManager::stopBGM() {}
void AudioManager::playDashSFX() {}
void AudioManager::playCrashSFX() {}
void AudioManager::cleanup() {}
#endif