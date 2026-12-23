#ifndef __RF_FOXHUNT_H__
#define __RF_FOXHUNT_H__

#include <cstdint>

enum class FoxhuntBand : uint8_t {
    WIFI_TARGET = 0,
    BLE_TARGET = 1,
    SUBGHZ_CC1101 = 2,
    SUBGHZ_LORA = 3,
};

void rf_foxhunt_menu();
void rf_foxhunt_run(FoxhuntBand band);

#endif // __RF_FOXHUNT_H__
