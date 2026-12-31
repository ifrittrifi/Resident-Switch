// Membaca config.ini di folder NRO; dibuat otomatis bila belum ada.
#include "config.h"
#include "host.h"
#include <algorithm>
#include <stdio.h>
#include <string.h>

static const char kRegen[] =
    "# 1 - 100: darah pulih sendiri sekian persen dari darah maksimum tiap detik (20 = pulih 20% per detik); false = mati\n"
    "regen_health = false\n";
static const char kRegenAshley[] =
    "# 1 - 100: sama, untuk Ashley yang sedang dikawal; false = mati\n"
    "regen_ashley_health = false\n";
static const char kCheat[] =
    "\n[cheat]\n"
    "# true / false. Buka semua: tingkat Professional, kostum, senjata bonus, Separate Ways, Assignment Ada, Mercenaries dan karakternya\n"
    "# Menjadi permanen bila data sistem disimpan\n"
    "unlock_everything = false\n"
    "# true / false. Reload selalu mengisi penuh, tanpa amunisi cadangan\n"
    "unlimited_ammo = false\n"
    "# true / false. Semua senjata dan perlengkapannya dijual pedagang sejak awal\n"
    "all_weapon_in_shop = false\n"
    "# 1 - 99999999: uang diisi ulang ke jumlah ini tiap masuk ruangan bila kurang; false = mati\n"
    "money = false\n"
    "# 1 - 100: darah pulih sendiri sekian persen dari darah maksimum tiap detik (20 = pulih 20% per detik); false = mati\n"
    "regen_health = false\n"
    "# 1 - 100: sama, untuk Ashley yang sedang dikawal; false = mati\n"
    "regen_ashley_health = false\n"
    "# true / false. Tombol QTE tertekan sendiri, baik tekan berulang (lari dari batu) maupun tekan sekali (menghindar)\n"
    "auto_qte = false\n"
    "# true / false. Puzzle menyelesaikan dirinya sendiri begitu dibuka\n"
    "auto_puzzle = false\n"
    "# true / false. Di inventaris, saat senjata atau barang sedang diangkat: ganti menjadi senjata. R3 = berikutnya, L3 = sebelumnya, B = batal\n"
    "weapon_swap = false\n"
    "# leon / leon2 / leon3 / ada / ada2 / ada3 / ada4 / ashley / ashley2 / ashley3 / luis / hunk / wesker / krauser / police / police2. Tubuhnya berganti juga di cutscene langsung; gerakan, suara, dan film tetap milik Leon. Mulai ulang game\n"
    "character = leon\n";

static bool ya(const char *v) { return !strcmp(v, "1") || !strcmp(v, "true"); }

static Config muat() {
    Config c;
    const std::string path = bas_path("config.ini");
    bool ada = false, ada_regen = false, ada_ashley = false;
    if (FILE *f = fopen(path.c_str(), "r")) {
        char b[256], k[64], v[64];
        while (fgets(b, sizeof b, f)) {
            if (char *p = strchr(b, '#')) *p = 0;
            if (sscanf(b, " %63[a-z_] = %63s", k, v) != 2) continue;
            if (!strcmp(k, "resolution")) c.resolusi = std::clamp(atoi(v), 0, 3);
            else if (!strcmp(k, "profil")) c.profil = ya(v);
            else if (!strcmp(k, "unlock_everything")) { c.unlock_everything = ya(v); ada = true; }
            else if (!strcmp(k, "unlimited_ammo")) c.unlimited_ammo = ya(v);
            else if (!strcmp(k, "all_weapon_in_shop")) c.all_weapon_in_shop = ya(v);
            else if (!strcmp(k, "money")) c.money = int(std::clamp(atof(v), 0.0, 99999999.0));   // "false" = 0
            else if (!strcmp(k, "regen_health")) { c.regen_health = float(std::clamp(atof(v), 0.0, 100.0)); ada_regen = true; }
            else if (!strcmp(k, "regen_ashley_health")) { c.regen_ashley_health = float(std::clamp(atof(v), 0.0, 100.0)); ada_ashley = true; }
            else if (!strcmp(k, "auto_qte")) c.auto_qte = ya(v);
            else if (!strcmp(k, "auto_puzzle")) c.auto_puzzle = ya(v);
            else if (!strcmp(k, "weapon_swap")) c.weapon_swap = ya(v);
            else if (!strcmp(k, "character")) snprintf(c.character, sizeof c.character, "%s", v);
        }
        fclose(f);
        // config.ini lama: tambahkan kunci yang belum ada, isi yang lain tidak disentuh
        if ((!ada || !ada_regen || !ada_ashley) && (f = fopen(path.c_str(), "a"))) {
            if (!ada) fputs(kCheat, f);
            else { fputs("\n", f); if (!ada_regen) fputs(kRegen, f); if (!ada_ashley) fputs(kRegenAshley, f); }
            fclose(f);
        }
    } else if ((f = fopen(path.c_str(), "w"))) {
        fprintf(f, "[video]\n# 1 = asli Wii (paling ringan), 2 = 2x (bawaan), 3 = 3x, 0 = ikut layar (2 handheld, 3 dock)\nresolution = %d\n", c.resolusi);
        fputs(kCheat, f);
        fclose(f);
    }
    host_log("[config] resolution=%d profil=%d", c.resolusi, c.profil);
    host_log("[config] unlock=%d ammo=%d senjata=%d uang=%d regen=%g ashley=%g qte=%d puzzle=%d tukar=%d karakter=%s", c.unlock_everything, c.unlimited_ammo, c.all_weapon_in_shop, c.money, c.regen_health, c.regen_ashley_health, c.auto_qte, c.auto_puzzle, c.weapon_swap, c.character);
    return c;
}
const Config &config() {
    static const Config c = muat();
    return c;
}
