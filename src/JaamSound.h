#pragma once
#if DFPLAYER_ENABLED
#include <functional>
#endif
#if BUZZER_ENABLED
#include <melody_player.h>
#include <melody_factory.h>
#endif
#if DFPLAYER_ENABLED
#include <DFRobot_DF1201S.h>
#include <DFRobotDFPlayerMini.h>
#include <HardwareSerial.h>
#endif
#include "JaamConfig.h"
#include "JaamSoundLogic.h"

class JaamSound {
    private:
        int expMap(int x, int in_min, int in_max, int out_min, int out_max) {
            return jaamExpMap(x, in_min, in_max, out_min, out_max);
        }
    #if DFPLAYER_ENABLED
        // Повторює begin() до 5 разів з паузою 1с; спільна для DFPlayer PRO/Mini, які мають різні begin()
        bool retryDFBegin(std::function<bool()> begin, const char* name);
    #endif
    #if BUZZER_ENABLED
        MelodyPlayer* player;
    #endif
    #if DFPLAYER_ENABLED
        HardwareSerial dfSerial;
        DFRobot_DF1201S dfplayerPro;
        DFRobotDFPlayerMini dfplayerMini;
        int dfPlayerMaxVolume;
        int dfBackend; // DFBackend::NONE / PRO / MINI - which module is currently initialised
        bool dfMiniPlaying;
        unsigned long dfMiniPlayStartedAt; // millis() коли стартував play() на MINI - для fallback-таймауту
        unsigned long dfMiniLastStateCheckAt; // millis() останньої readState() перевірки - троттлінг блокуючого запиту
        bool dfProPlayingCached; // останній відомий стан PRO: грає, якщо поточний час треку змінився між двома опитуваннями
        unsigned long dfProLastStateCheckAt; // millis() останнього опитування getCurTime() на PRO
        uint16_t dfProLastCurTime; // попереднє значення getCurTime(); 0xFFFF - бази ще немає (щойно стартував трек)
        bool dfInitAttempted; // true, якщо initDFPlayer() вже викликався (щоб відрізнити "ще не пробували" від "не знайдено")
    #endif
        int buzzerPin;
        int dfRxPin;
        int dfTxPin;

    public:
        int dfTotalFiles;
        int volumeCurrent;
        int volumeDay;
        int volumeNight;
        int soundSource;// -1 Вимкнено, 0 Buzzer, 1 DF Player PRO, 2 DF Player Mini
        int beepHour;

        JaamSound() :
        #if DFPLAYER_ENABLED
            dfSerial(2),
            dfPlayerMaxVolume(15),
            dfBackend(DFBackend::NONE),
            dfMiniPlaying(false),
            dfMiniPlayStartedAt(0),
            dfMiniLastStateCheckAt(0),
            dfProPlayingCached(false),
            dfProLastStateCheckAt(0),
            dfProLastCurTime(0xFFFF),
            dfInitAttempted(false),
        #endif
            dfTotalFiles(0),
            buzzerPin(-1),
            dfRxPin(-1),
            dfTxPin(-1),
            beepHour(-1),
            soundSource(-1)
        {};
        void init(int buzzerPin, int rxPin, int txPin, int volCurrent, int volDay, int volNight);
        void setVolumeCurrent(int volume);
        void setVolumeDay(int volume);
        void setVolumeNight(int volume);
        void setSoundSource(int source);
        void setBeepHour(int hour);
    #if DFPLAYER_ENABLED
        void setDFMaxVolume(int maxVolume);
    #endif
    #if BUZZER_ENABLED
        void initBuzzer();
        void playBuzzer(const char* melodyRtttl);
        void setBuzzerVolume(int volume);
    #endif
    #if DFPLAYER_ENABLED
        void initDFPlayer(int backend);
        // Скидає стан з'єднання без спроби ініціалізації - коли DFPlayer не пробується цього циклу
        // (піни знято або джерело не DF), щоб isDFPlayerEnabled()/getDFBackend() не лишали stale PRO/MINI
        void resetDFPlayerState();
        void playDFPlayer(int trackNumber);
        void setDFPlayerVolume(int volume);
        int getDFPlayerFilesCount();
    #endif
        bool isBuzzerConnected();
        bool isBuzzerEnabled();
        bool isBuzzerPlaying();
        bool isDFPlayerConnected();
        bool isDFPlayerPlaying();
        bool isDFPlayerEnabled();
        int getDFBackend(); // DFBackend::NONE / PRO / MINI - what is currently connected
        bool wasDFPlayerInitAttempted();
};