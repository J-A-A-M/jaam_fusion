#pragma once
// Чиста логіка звуку без залежностей від Arduino — покрита host-тестами (test/test_sound_logic, `pio test -e native`)

// DF Player backend, selected at runtime by SOUND_SOURCE (only one physical module is ever wired up)
// SOUND_SOURCES table in JaamConfig.cpp uses these same constants as its item ids, so the two
// enumerations can never drift apart.
namespace DFBackend {
    constexpr int NONE = 0;
    constexpr int PRO = 1;
    constexpr int MINI = 2;

    inline bool isDFPlayerSource(int source) {
        return source == PRO || source == MINI;
    }
}

// Апаратна межа гучності модуля DFPlayer
constexpr int DF_MAX_VOLUME_LIMIT = 30;

inline bool isValidDFMaxVolume(int value) {
    return value >= 0 && value <= DF_MAX_VOLUME_LIMIT;
}

// Кількість файлів, якій довіряє прошивка (довші картки обрізаємо): захист від сміттєвого getTotalFile()/readFileCounts()
// при глюку UART чи пошкодженій таблиці SD. Це ж верхня межа збереженого номера треку
constexpr int DF_MAX_TRUSTED_FILES_COUNT = 50;

// Збережений номер треку: 0 лишаємо дозволеним (старі значення/бекапи), але вище за довіру - ні:
// список треків у UI будується до max(збережені), тож безмежне значення вичерпує heap
inline bool isValidTrackSetting(int value) {
    return value >= 0 && value <= DF_MAX_TRUSTED_FILES_COUNT;
}

// DFPlayer не підтримує номер треку 0 (і менше)
inline bool isPlayableTrack(int trackNumber) {
    return trackNumber > 0;
}

// DFPlayer Mini readState(): старший байт - пристрій (0x02 = microSD), молодший - стан (0 стоп, 1 грає, 2 пауза).
// Порівнювати треба лише молодший байт: на SD повертається 0x0201, а не 1.
inline bool isDFMiniBusy(int state) {
    return state >= 0 && (state & 0xFF) == 1;
}

// Перцептивна (степенева, gamma≈2) шкала гучності: людський слух сприймає гучність
// логарифмічно, лінійний map() на низьких % дає завелику гучність
inline int jaamExpMap(int x, int in_min, int in_max, int out_min, int out_max) {
    if (in_max == in_min) return out_min;
    float normalized = (float)(x - in_min) / (float)(in_max - in_min);
    if (normalized < 0.0f) normalized = 0.0f;
    if (normalized > 1.0f) normalized = 1.0f;
    float scaled = normalized * normalized; // gamma≈2
    return (int)(scaled * (out_max - out_min) + out_min);
}
