#include "rc_app/app.h"
#include "rc_infra/board_info_esp32c3.h"
#include "rc_service/service.h"

void app_main(void)
{
    rc_service_init(rc_board_info_esp32c3());
    rc_app_init();
}
