#include "unity.h"

#include "rc_domain/mixing.h"

void setUp(void)
{
}

void tearDown(void)
{
}

static rc_channel_mix_t make_cfg(int src)
{
    rc_channel_mix_t c;
    rc_channel_mix_init(&c);
    c.source = (int8_t)src;
    return c;
}

static void test_defaults_identity(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_X);
    TEST_ASSERT_EQUAL_UINT16(0, rc_mixing_map_channel(&c, RC_Q15_MIN));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, 0));
    TEST_ASSERT_EQUAL_UINT16(2047, rc_mixing_map_channel(&c, RC_Q15_MAX));
}

static void test_none_and_null_neutral(void)
{
    rc_channel_mix_t c = make_cfg(RC_SOURCE_NONE);
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MIN));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(NULL, RC_Q15_MAX));
}

static void test_reverse(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_RIGHT_Y);
    c.reverse = true;
    TEST_ASSERT_EQUAL_UINT16(0, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(2047, rc_mixing_map_channel(&c, RC_Q15_MIN));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, 0));
}

static void test_dual_rate_zero_centers(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_X);
    c.dual_rate = 0;
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MIN));
}

static void test_dual_rate_half(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_X);
    c.dual_rate = 16384; /* 50% */
    TEST_ASSERT_UINT_WITHIN(1, 1535, rc_mixing_map_channel(&c, RC_Q15_MAX));
}

static void test_endpoint_zero_centers(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_X);
    c.endpoint_low = 0;
    c.endpoint_high = 0;
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, RC_Q15_MIN));
}

static void test_endpoint_asymmetric(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_X);
    c.endpoint_high = 16383; /* 正半行程约 50% */
    TEST_ASSERT_UINT_WITHIN(1, 1535, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(0, rc_mixing_map_channel(&c, RC_Q15_MIN));
}

static void test_deadzone(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_RIGHT_X);
    c.deadzone = 3276; /* 约 10% */
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, 0));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, 1000));
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, rc_mixing_map_channel(&c, -3276));
    TEST_ASSERT_EQUAL_UINT16(2047, rc_mixing_map_channel(&c, RC_Q15_MAX));
    TEST_ASSERT_EQUAL_UINT16(0, rc_mixing_map_channel(&c, RC_Q15_MIN));
}

static void test_expo_softens_center(void)
{
    rc_channel_mix_t lin = make_cfg(RC_RAW_RIGHT_X);
    rc_channel_mix_t cub = make_cfg(RC_RAW_RIGHT_X);
    cub.expo = RC_Q15_MAX; /* 纯三次 */

    const uint16_t half_lin = rc_mixing_map_channel(&lin, 16384);
    const uint16_t half_cub = rc_mixing_map_channel(&cub, 16384);
    TEST_ASSERT_TRUE(half_cub < half_lin);
    TEST_ASSERT_TRUE(half_cub > RC_CHANNEL_NEUTRAL);
}

static void test_subtrim_offsets(void)
{
    rc_channel_mix_t up = make_cfg(RC_RAW_RIGHT_X);
    rc_channel_mix_t down = make_cfg(RC_RAW_RIGHT_X);
    up.subtrim = 3276;
    down.subtrim = -3276;
    TEST_ASSERT_TRUE(rc_mixing_map_channel(&up, 0) > RC_CHANNEL_NEUTRAL);
    TEST_ASSERT_TRUE(rc_mixing_map_channel(&down, 0) < RC_CHANNEL_NEUTRAL);
}

static void test_monotonic(void)
{
    rc_channel_mix_t c = make_cfg(RC_RAW_LEFT_Y);
    uint16_t prev = 0;
    for (int raw = RC_Q15_MIN; raw <= RC_Q15_MAX; raw += 500) {
        const uint16_t out = rc_mixing_map_channel(&c, (int16_t)raw);
        TEST_ASSERT_TRUE(out >= prev);
        prev = out;
    }
}

static void test_default_aetr_sources(void)
{
    rc_mix_profile_t p;
    rc_mix_profile_default_aetr(&p);
    TEST_ASSERT_EQUAL_INT(RC_RAW_RIGHT_X, p.channel[0].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_RIGHT_Y, p.channel[1].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_LEFT_Y, p.channel[2].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_LEFT_X, p.channel[3].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_SW1, p.channel[4].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_SW2, p.channel[5].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_KNOB1, p.channel[6].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_KNOB2, p.channel[7].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_BTN1, p.channel[8].source);
    TEST_ASSERT_EQUAL_INT(RC_RAW_BTN2, p.channel[9].source);
    TEST_ASSERT_EQUAL_INT(RC_SOURCE_NONE, p.channel[10].source);
    TEST_ASSERT_EQUAL_INT(RC_SOURCE_NONE, p.channel[11].source);
}

static void test_apply_maps_sources(void)
{
    rc_mix_profile_t p;
    rc_mix_profile_default_aetr(&p);

    rc_raw_inputs_t raw;
    for (int i = 0; i < RC_RAW_INPUT_COUNT; ++i) {
        raw.value[i] = (int16_t)(i * 1000 - 2000);
    }

    rc_channels_t out;
    rc_mixing_apply(&p, &raw, &out);

    TEST_ASSERT_EQUAL_UINT16(rc_mixing_map_channel(&p.channel[0], raw.value[RC_RAW_RIGHT_X]), out.value[0]);
    TEST_ASSERT_EQUAL_UINT16(rc_mixing_map_channel(&p.channel[2], raw.value[RC_RAW_LEFT_Y]), out.value[2]);
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, out.value[10]);
    TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, out.value[11]);
}

static void test_apply_null_inputs(void)
{
    rc_mix_profile_t p;
    rc_mix_profile_default_aetr(&p);
    rc_channels_t out;
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        out.value[i] = 999;
    }

    rc_mixing_apply(NULL, NULL, &out);
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, out.value[i]);
    }

    rc_mixing_apply(&p, NULL, &out);
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        TEST_ASSERT_EQUAL_UINT16(RC_CHANNEL_NEUTRAL, out.value[i]);
    }
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_defaults_identity);
    RUN_TEST(test_none_and_null_neutral);
    RUN_TEST(test_reverse);
    RUN_TEST(test_dual_rate_zero_centers);
    RUN_TEST(test_dual_rate_half);
    RUN_TEST(test_endpoint_zero_centers);
    RUN_TEST(test_endpoint_asymmetric);
    RUN_TEST(test_deadzone);
    RUN_TEST(test_expo_softens_center);
    RUN_TEST(test_subtrim_offsets);
    RUN_TEST(test_monotonic);
    RUN_TEST(test_default_aetr_sources);
    RUN_TEST(test_apply_maps_sources);
    RUN_TEST(test_apply_null_inputs);
    return UNITY_END();
}
