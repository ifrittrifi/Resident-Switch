// Setelan pemain: config.ini di folder NRO, dibuat otomatis bila belum ada.
#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <string>

#ifdef __SWITCH__
#define BAS_DIR "sdmc:/switch/Resident-Switch"
#else
#define BAS_DIR (getenv("SIM_DIR") ? getenv("SIM_DIR") : ".")
#endif
inline std::string bas_path(const char *nama) { return std::string(BAS_DIR) + "/" + nama; }

struct Config {
    int resolusi = 2;               // 0 = ikut layar, 1 = 640x528, 2 = 2x, 3 = 3x
    bool profil = false;
};
const Config &config();             // dibaca sekali
