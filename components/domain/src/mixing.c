#include "rc_domain/mixing.h"

#include <stddef.h>

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

/* Q15 乘法：(a*b)/32768，四舍五入，结果饱和到 [-32767,32767]。 */
static int16_t q15_mul(int16_t a, int16_t b)
{
    int32_t p = (int32_t)a * (int32_t)b;
    p += 16384;
    p >>= 15;
    return (int16_t)clamp_i32(p, RC_Q15_MIN, RC_Q15_MAX);
}

static int16_t add_sat(int16_t a, int16_t b)
{
    return (int16_t)clamp_i32((int32_t)a + (int32_t)b, RC_Q15_MIN, RC_Q15_MAX);
}

static int16_t apply_deadzone(int16_t x, int16_t dz)
{
    if (dz <= 0) {
        return x;
    }
    int32_t mag = x < 0 ? -(int32_t)x : (int32_t)x;
    if (mag <= dz) {
        return 0;
    }
    const int32_t span = (int32_t)RC_Q15_MAX - dz;
    mag = (mag - dz) * RC_Q15_MAX / span;
    if (mag > RC_Q15_MAX) {
        mag = RC_Q15_MAX;
    }
    return (int16_t)(x < 0 ? -mag : mag);
}

/* (1-e)*x + e*x^3；e 为 Q15 曲线强度，e=0 纯线性，e=32767 纯三次。 */
static int16_t apply_expo(int16_t x, int16_t expo)
{
    if (expo <= 0) {
        return x;
    }
    const int32_t e = clamp_i32(expo, 0, RC_Q15_MAX);
    const int16_t x2 = q15_mul(x, x);
    const int16_t x3 = q15_mul(x2, x);
    const int32_t lin = q15_mul(x, (int16_t)(RC_Q15_MAX - e));
    const int32_t cub = q15_mul(x3, (int16_t)e);
    return (int16_t)clamp_i32(lin + cub, RC_Q15_MIN, RC_Q15_MAX);
}

static int16_t apply_dual_rate(int16_t x, int16_t dr)
{
    const int32_t d = clamp_i32(dr, 0, RC_Q15_MAX);
    if (d >= RC_Q15_MAX) {
        return x;
    }
    return q15_mul(x, (int16_t)d);
}

static int16_t apply_endpoint(int16_t x, int16_t lo, int16_t hi)
{
    const int32_t l = clamp_i32(lo, RC_Q15_MIN, 0);
    const int32_t h = clamp_i32(hi, 0, RC_Q15_MAX);
    if (x >= 0) {
        return h >= RC_Q15_MAX ? x : q15_mul(x, (int16_t)h);
    }
    return l <= RC_Q15_MIN ? x : q15_mul(x, (int16_t)(-l));
}

/* [-32767,32767] -> [0,2047]，四舍五入；Q15 的 0 恰映射到 1024。 */
static uint16_t q15_to_channel(int16_t x)
{
    const int32_t num = ((int32_t)x + RC_Q15_MAX) * RC_CHANNEL_VALUE_MAX + RC_Q15_MAX;
    const int32_t den = 2 * RC_Q15_MAX;
    return (uint16_t)clamp_i32(num / den, RC_CHANNEL_VALUE_MIN, RC_CHANNEL_VALUE_MAX);
}

void rc_channel_mix_init(rc_channel_mix_t *cfg)
{
    if (cfg == NULL) {
        return;
    }
    cfg->source = RC_SOURCE_NONE;
    cfg->reverse = false;
    cfg->endpoint_low = RC_Q15_MIN;
    cfg->endpoint_high = RC_Q15_MAX;
    cfg->subtrim = 0;
    cfg->dual_rate = RC_Q15_MAX;
    cfg->expo = 0;
    cfg->deadzone = 0;
}

void rc_mix_profile_default_aetr(rc_mix_profile_t *profile)
{
    if (profile == NULL) {
        return;
    }
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        rc_channel_mix_init(&profile->channel[i]);
    }
    profile->channel[0].source = RC_RAW_RIGHT_X; /* CH1 副翼 */
    profile->channel[1].source = RC_RAW_RIGHT_Y; /* CH2 升降 */
    profile->channel[2].source = RC_RAW_LEFT_Y;  /* CH3 油门 */
    profile->channel[3].source = RC_RAW_LEFT_X;  /* CH4 方向 */
    profile->channel[4].source = RC_RAW_SW1;     /* CH5 三位开关 1 */
    profile->channel[5].source = RC_RAW_SW2;     /* CH6 三位开关 2 */
    profile->channel[6].source = RC_RAW_KNOB1;   /* CH7 旋钮 1 */
    profile->channel[7].source = RC_RAW_KNOB2;   /* CH8 旋钮 2 */
    profile->channel[8].source = RC_RAW_BTN1;    /* CH9 按键 1 */
    profile->channel[9].source = RC_RAW_BTN2;    /* CH10 按键 2 */
    /* CH11、CH12 保持 RC_SOURCE_NONE */
}

uint16_t rc_mixing_map_channel(const rc_channel_mix_t *cfg, int16_t raw)
{
    if (cfg == NULL || cfg->source < 0) {
        return RC_CHANNEL_NEUTRAL;
    }

    int16_t x = (int16_t)clamp_i32(raw, RC_Q15_MIN, RC_Q15_MAX);
    x = apply_deadzone(x, cfg->deadzone);
    if (cfg->reverse) {
        x = (int16_t)(-x);
    }
    x = apply_expo(x, cfg->expo);
    x = apply_dual_rate(x, cfg->dual_rate);
    x = apply_endpoint(x, cfg->endpoint_low, cfg->endpoint_high);
    x = add_sat(x, cfg->subtrim);
    return q15_to_channel(x);
}

void rc_mixing_apply(const rc_mix_profile_t *profile, const rc_raw_inputs_t *raw, rc_channels_t *out)
{
    if (out == NULL) {
        return;
    }
    for (int i = 0; i < RC_CHANNEL_COUNT; ++i) {
        if (profile == NULL) {
            out->value[i] = RC_CHANNEL_NEUTRAL;
            continue;
        }
        const rc_channel_mix_t *cfg = &profile->channel[i];
        int16_t rv = RC_Q15_NEUTRAL;
        if (raw != NULL && cfg->source >= 0 && cfg->source < RC_RAW_INPUT_COUNT) {
            rv = raw->value[cfg->source];
        }
        out->value[i] = rc_mixing_map_channel(cfg, rv);
    }
}
