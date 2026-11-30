#ifndef SBP_BLE_MODULE_SERVICE_H
#define SBP_BLE_MODULE_SERVICE_H

#include <stddef.h>
#include <stdint.h>

void sbp_ble_module_start(void);
void sbp_ble_module_publish(const uint8_t *json, size_t length);

#endif
