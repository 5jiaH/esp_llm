#pragma once

#include "rc_domain/board_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 返回 ESP32-C3 的板级信息实现（单例，进程生命周期有效）。 */
const rc_board_info_t *rc_board_info_esp32c3(void);

#ifdef __cplusplus
}
#endif
