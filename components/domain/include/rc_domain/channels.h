#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define RC_CHANNEL_COUNT 12
#define RC_CHANNEL_VALUE_MIN 0
#define RC_CHANNEL_VALUE_MAX 2047
#define RC_CHANNEL_BITS 11

/* 中位通道值：将 Q15 的 0 映射到 11 bit 后恰好为 1024。 */
#define RC_CHANNEL_NEUTRAL 1024

/* 12 路逻辑通道，每路取值 0..2047（11 bit）。 */
typedef struct {
    uint16_t value[RC_CHANNEL_COUNT];
} rc_channels_t;

/* 12 × 11 bit = 132 bit，向上取整为 17 字节（末位补 0）。 */
#define RC_CHANNELS_WIRE_BYTES 17

/* 将全部通道置为同一值（不做范围校验，调用方应保证 0..2047）。 */
void rc_channels_init(rc_channels_t *channels, uint16_t value);

/* 单路取值是否落在 11 bit 合法区间 0..2047。 */
bool rc_channels_value_valid(uint16_t value);

/*
 * 按位低位优先（little-endian bit order，通道 0 占 bit0..10）连续打包为
 * RC_CHANNELS_WIRE_BYTES 字节。
 * 返回：成功时写入字节数（= RC_CHANNELS_WIRE_BYTES）；
 *       参数非法、任一通道越界或 out_len 不足时返回 0。
 */
size_t rc_channels_pack(const rc_channels_t *channels, uint8_t *out, size_t out_len);

/*
 * 从字节流解包为 12 路通道。
 * 返回：入参非空且 in_len 足够时返回 true；否则返回 false 且不修改 channels。
 */
bool rc_channels_unpack(const uint8_t *in, size_t in_len, rc_channels_t *channels);

#ifdef __cplusplus
}
#endif
