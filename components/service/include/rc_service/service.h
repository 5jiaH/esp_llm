#pragma once

#include "rc_domain/board_info.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 注入板级信息实现并初始化服务层。board 可为 NULL（此时名称回退为 "unknown"）。 */
void rc_service_init(const rc_board_info_t *board);

/* 当前板级名称；未初始化或未提供实现时返回 "unknown"。 */
const char *rc_service_board_name(void);

#ifdef __cplusplus
}
#endif
