#include "unity.h"

#include "rc_domain/channels.h"

#include <string.h>

void setUp(void)
{
}

void tearDown(void)
{
}

static void set_values(rc_channels_t *c, const uint16_t *vals)
{
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        c->value[i] = vals[i];
    }
}

static void test_wire_size_matches_bits(void)
{
    TEST_ASSERT_EQUAL_INT(12, RC_CHANNEL_COUNT);
    TEST_ASSERT_EQUAL_INT(2047, RC_CHANNEL_VALUE_MAX);
    /* 12 * 11 = 132 bit -> 17 字节 */
    TEST_ASSERT_EQUAL_INT(17, RC_CHANNELS_WIRE_BYTES);
    TEST_ASSERT_EQUAL_INT((12 * 11 + 7) / 8, RC_CHANNELS_WIRE_BYTES);
}

static void test_value_valid_boundaries(void)
{
    TEST_ASSERT_TRUE(rc_channels_value_valid(0));
    TEST_ASSERT_TRUE(rc_channels_value_valid(2047));
    TEST_ASSERT_FALSE(rc_channels_value_valid(2048));
    TEST_ASSERT_FALSE(rc_channels_value_valid(65535));
}

static void test_all_min_packs_to_zero(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    rc_channels_init(&c, RC_CHANNEL_VALUE_MIN);
    memset(buf, 0xAA, sizeof(buf)); /* 确保 pack 自行清位，不依赖初�?*/

    TEST_ASSERT_EQUAL_INT(RC_CHANNELS_WIRE_BYTES, rc_channels_pack(&c, buf, sizeof(buf)));
    for (size_t i = 0; i < sizeof(buf); ++i) {
        TEST_ASSERT_EQUAL_HEX8(0x00, buf[i]);
    }
}

static void test_all_max_packs_expected(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    rc_channels_init(&c, RC_CHANNEL_VALUE_MAX);

    TEST_ASSERT_EQUAL_INT(RC_CHANNELS_WIRE_BYTES, rc_channels_pack(&c, buf, sizeof(buf)));
    for (int i = 0; i < 16; ++i) {
        TEST_ASSERT_EQUAL_HEX8(0xFF, buf[i]);
    }
    /* 132 bit �?1：前 128 bit �?0xFF×16，剩�?4 bit = 0x0F，高 4 bit 填充�?0 */
    TEST_ASSERT_EQUAL_HEX8(0x0F, buf[16]);
}

static void test_channel0_cross_byte(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES] = {0};
    uint16_t vals[RC_CHANNEL_COUNT] = {0};
    vals[0] = 2047;
    set_values(&c, vals);

    TEST_ASSERT_EQUAL_INT(RC_CHANNELS_WIRE_BYTES, rc_channels_pack(&c, buf, sizeof(buf)));
    /* 通道 0 �?bit0..10 -> byte0=0xFF, byte1 �?3 �?0x07 */
    TEST_ASSERT_EQUAL_HEX8(0xFF, buf[0]);
    TEST_ASSERT_EQUAL_HEX8(0x07, buf[1]);
    for (int i = 2; i < RC_CHANNELS_WIRE_BYTES; ++i) {
        TEST_ASSERT_EQUAL_HEX8(0x00, buf[i]);
    }
}

static void test_channel1_cross_byte(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES] = {0};
    uint16_t vals[RC_CHANNEL_COUNT] = {0};
    vals[1] = 2047;
    set_values(&c, vals);

    TEST_ASSERT_EQUAL_INT(RC_CHANNELS_WIRE_BYTES, rc_channels_pack(&c, buf, sizeof(buf)));
    /* 通道 1 �?bit11..21 -> byte1 bit3..7=0xF8, byte2 bit0..5=0x3F */
    TEST_ASSERT_EQUAL_HEX8(0x00, buf[0]);
    TEST_ASSERT_EQUAL_HEX8(0xF8, buf[1]);
    TEST_ASSERT_EQUAL_HEX8(0x3F, buf[2]);
    for (int i = 3; i < RC_CHANNELS_WIRE_BYTES; ++i) {
        TEST_ASSERT_EQUAL_HEX8(0x00, buf[i]);
    }
}

static void test_roundtrip_distinct_values(void)
{
    rc_channels_t src;
    rc_channels_t dst;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    uint16_t vals[RC_CHANNEL_COUNT];
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        vals[i] = (uint16_t)((i * 2047) / (RC_CHANNEL_COUNT - 1)); /* 跨满量程取点 */
    }
    set_values(&src, vals);

    TEST_ASSERT_EQUAL_INT(RC_CHANNELS_WIRE_BYTES, rc_channels_pack(&src, buf, sizeof(buf)));
    TEST_ASSERT_TRUE(rc_channels_unpack(buf, sizeof(buf), &dst));
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        TEST_ASSERT_EQUAL_HEX16(vals[i], dst.value[i]);
    }
}

static void test_pack_rejects_invalid_value(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    rc_channels_init(&c, 0);
    c.value[5] = 2048;

    TEST_ASSERT_EQUAL_INT(0, rc_channels_pack(&c, buf, sizeof(buf)));
}

static void test_pack_rejects_small_buffer(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    rc_channels_init(&c, 100);

    TEST_ASSERT_EQUAL_INT(0, rc_channels_pack(&c, buf, RC_CHANNELS_WIRE_BYTES - 1));
}

static void test_pack_rejects_null(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES];
    rc_channels_init(&c, 0);
    TEST_ASSERT_EQUAL_INT(0, rc_channels_pack(NULL, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_INT(0, rc_channels_pack(&c, NULL, sizeof(buf)));
}

static void test_unpack_rejects_small_input_and_keeps_target(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES] = {0};
    rc_channels_init(&c, 123);

    TEST_ASSERT_FALSE(rc_channels_unpack(buf, RC_CHANNELS_WIRE_BYTES - 1, &c));
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        TEST_ASSERT_EQUAL_HEX16(123, c.value[i]);
    }
}

static void test_unpack_rejects_null(void)
{
    rc_channels_t c;
    uint8_t buf[RC_CHANNELS_WIRE_BYTES] = {0};
    TEST_ASSERT_FALSE(rc_channels_unpack(NULL, sizeof(buf), &c));
    TEST_ASSERT_FALSE(rc_channels_unpack(buf, sizeof(buf), NULL));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_wire_size_matches_bits);
    RUN_TEST(test_value_valid_boundaries);
    RUN_TEST(test_all_min_packs_to_zero);
    RUN_TEST(test_all_max_packs_expected);
    RUN_TEST(test_channel0_cross_byte);
    RUN_TEST(test_channel1_cross_byte);
    RUN_TEST(test_roundtrip_distinct_values);
    RUN_TEST(test_pack_rejects_invalid_value);
    RUN_TEST(test_pack_rejects_small_buffer);
    RUN_TEST(test_pack_rejects_null);
    RUN_TEST(test_unpack_rejects_small_input_and_keeps_target);
    RUN_TEST(test_unpack_rejects_null);
    return UNITY_END();
}
