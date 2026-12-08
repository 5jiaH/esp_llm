#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rc_domain/channels.h"
#include "rc_domain/raw_inputs.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 通道源：-1 表示未连接（输出中位）；否则为 rc_raw_input_id_t 取值。 */
#define RC_SOURCE_NONE (-1)

/*
 * 单通道混控配置。所有数值为 Q15（[-32767,32767]）。
 * endpoint_low 取负半行程、endpoint_high 取正半行程；dual_rate 32767=100%。
 */
typedef struct {
    int8_t source;
    bool reverse;
    int16_t endpoint_low;
    int16_t endpoint_high;
    int16_t subtrim;
    int16_t dual_rate;
    int16_t expo;
    int16_t deadzone;
} rc_channel_mix_t;

typedef struct {
    rc_channel_mix_t channel[RC_CHANNEL_COUNT];
} rc_mix_profile_t;

/* 写入单通道默认值：source=NONE、全行程、100% D/R、无曲线/死区/微调。 */
void rc_channel_mix_init(rc_channel_mix_t *cfg);

/* 用默认 AETR 映射填充整个档案（美国手）。CH11/CH12 保持 NONE。 */
void rc_mix_profile_default_aetr(rc_mix_profile_t *profile);

/*
 * 单通道混控：把原始输入 raw（Q15）换算为 11 bit 通道值 0..2047。
 * 管线顺序：死区 -> 反向 -> EXP -> 行程(D/R) -> 端点 -> 中位微调 -> 归一化。
 * cfg 为 NULL 或 source==RC_SOURCE_NONE 时返回 RC_CHANNEL_NEUTRAL。
 */
uint16_t rc_mixing_map_channel(const rc_channel_mix_t *cfg, int16_t raw);

/* 对整个档案应用一组原始输入，写出 12 路逻辑通道（out 非空）。 */
void rc_mixing_apply(const rc_mix_profile_t *profile, const rc_raw_inputs_t *raw, rc_channels_t *out);

#ifdef __cplusplus
}
#endif
