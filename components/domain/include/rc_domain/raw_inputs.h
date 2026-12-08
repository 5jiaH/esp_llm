#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Q15 归一化定点：[-32767, 32767] 表示 [-1.0, +1.0]，中位 0。 */
#define RC_Q15_MAX 32767
#define RC_Q15_MIN (-32767)
#define RC_Q15_NEUTRAL 0

/* 物理输入索引。输入层（ADC / 开关 / 按键等）按此索引填充 rc_raw_inputs_t。 */
typedef enum {
    RC_RAW_LEFT_X = 0,
    RC_RAW_LEFT_Y,
    RC_RAW_RIGHT_X,
    RC_RAW_RIGHT_Y,
    RC_RAW_SW1,
    RC_RAW_SW2,
    RC_RAW_KNOB1,
    RC_RAW_KNOB2,
    RC_RAW_BTN1,
    RC_RAW_BTN2,
    RC_RAW_INPUT_COUNT
} rc_raw_input_id_t;

typedef struct {
    int16_t value[RC_RAW_INPUT_COUNT];
} rc_raw_inputs_t;

#ifdef __cplusplus
}
#endif
