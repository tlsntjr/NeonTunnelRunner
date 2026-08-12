#pragma once

class AudioManager {
public:
    static AudioManager& getInstance();

    bool init();
    void cleanup();

    // BGM 제어 (스레드 기반 무한 루프)
    void startBGM();
    void stopBGM();

    // 효과음 (SFX)
    void playDashSFX();   // 톤 피치 스위프
    void playCrashSFX();  // 화이트 노이즈 폭발음

private:
    AudioManager() = default;
    bool initialized = false;
    bool bgmRunning = false;
};