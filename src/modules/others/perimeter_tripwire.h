#ifndef __PERIMETER_TRIPWIRE_H__
#define __PERIMETER_TRIPWIRE_H__

#include <cstdint>

enum class TripwireGuardSensor : uint8_t {
    CSI_MOTION = 0,
    WIFI_DEAUTH = 1,
    AUDIO_NOISE = 2,
};

void perimeter_tripwire_menu();
void perimeter_tripwire_receiver(uint8_t groupId = 1);
void perimeter_tripwire_guard(TripwireGuardSensor sensor, uint8_t groupId = 1);

#endif // __PERIMETER_TRIPWIRE_H__
