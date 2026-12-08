#include "rc_app/app.h"

#include "rc_service/service.h"

#include "esp_log.h"

static const char *TAG = "app";

void rc_app_init(void)
{
    ESP_LOGI(TAG, "RC controller boot");
    ESP_LOGI(TAG, "board=%s", rc_service_board_name());
    ESP_LOGI(TAG, "wiring: main -> app -> service -> domain | infra -> domain");
}
