#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/*
 * 板级信息接口。
 *
 * 由 infra 层实现（例如 ESP32-C3 具体实现），service / app 只依赖此抽象。
 * domain 层不引用任何 ESP-IDF 或硬件头文件。
 */
typedef struct rc_board_info rc_board_info_t;

struct rc_board_info {
    const char *(*name)(const rc_board_info_t *self);
};

#ifdef __cplusplus
}
#endif
