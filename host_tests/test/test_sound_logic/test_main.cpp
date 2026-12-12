#include <unity.h>
#include "JaamSoundLogic.h"

void setUp() {}
void tearDown() {}

void test_backend_ids_match_sound_source_table() {
    TEST_ASSERT_EQUAL(0, DFBackend::NONE);
    TEST_ASSERT_EQUAL(1, DFBackend::PRO);
    TEST_ASSERT_EQUAL(2, DFBackend::MINI);
}

void test_is_df_source() {
    TEST_ASSERT_FALSE(DFBackend::isDFPlayerSource(-1)); // вимкнено
    TEST_ASSERT_FALSE(DFBackend::isDFPlayerSource(0));  // buzzer
    TEST_ASSERT_TRUE(DFBackend::isDFPlayerSource(1));
    TEST_ASSERT_TRUE(DFBackend::isDFPlayerSource(2));
    TEST_ASSERT_FALSE(DFBackend::isDFPlayerSource(3));
}

void test_df_max_volume_range() {
    TEST_ASSERT_TRUE(isValidDFMaxVolume(0));
    TEST_ASSERT_TRUE(isValidDFMaxVolume(15));
    TEST_ASSERT_TRUE(isValidDFMaxVolume(30));
    TEST_ASSERT_FALSE(isValidDFMaxVolume(-1));
    TEST_ASSERT_FALSE(isValidDFMaxVolume(31));
}

void test_playable_track() {
    TEST_ASSERT_FALSE(isPlayableTrack(-1));
    TEST_ASSERT_FALSE(isPlayableTrack(0));
    TEST_ASSERT_TRUE(isPlayableTrack(1));
    TEST_ASSERT_TRUE(isPlayableTrack(34));
}

void test_exp_map_endpoints() {
    TEST_ASSERT_EQUAL(0, jaamExpMap(0, 0, 100, 0, 30));
    TEST_ASSERT_EQUAL(30, jaamExpMap(100, 0, 100, 0, 30));
}

void test_exp_map_is_quadratic() {
    // 50% при стелі 30 -> 0.25*30 = 7, а не лінійні 15
    TEST_ASSERT_EQUAL(7, jaamExpMap(50, 0, 100, 0, 30));
    TEST_ASSERT_EQUAL(63, jaamExpMap(50, 0, 100, 0, 255));
}

void test_exp_map_clamps_and_degenerate() {
    TEST_ASSERT_EQUAL(0, jaamExpMap(-10, 0, 100, 0, 30));
    TEST_ASSERT_EQUAL(30, jaamExpMap(150, 0, 100, 0, 30));
    TEST_ASSERT_EQUAL(0, jaamExpMap(50, 0, 100, 0, 0));   // стеля 0 -> завжди 0
    TEST_ASSERT_EQUAL(5, jaamExpMap(10, 7, 7, 5, 30));    // in_max==in_min -> out_min
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_backend_ids_match_sound_source_table);
    RUN_TEST(test_is_df_source);
    RUN_TEST(test_df_max_volume_range);
    RUN_TEST(test_playable_track);
    RUN_TEST(test_exp_map_endpoints);
    RUN_TEST(test_exp_map_is_quadratic);
    RUN_TEST(test_exp_map_clamps_and_degenerate);
    return UNITY_END();
}
