#include "Types.h"
#include "Config.h"

const char* const ACT_TITLE[ACT_COUNT] = {
    "Hoztea", "Berotzea", "Hezetzea", "Ureztatzea", "Argiztatzea"};

const char* const ACT_RUNNING[ACT_COUNT] = {
    "HOZTEN", "BEROTZEN", "HEZETZEN", "UREZTATZEN", "ARGIZTATZEN"};

// "\xF8" is the degree sign in the CP437 font of Adafruit GFX
const SettingMeta SETTING_META[S_COUNT] = {
    //  title                 unit        min   max   step  default
    {"Tenp. maximoa",      "\xF8" "C",   5,    45,    1,    28},
    {"Tenp. minimoa",      "\xF8" "C",   0,    40,    1,    18},
    {"Hezetasun min.",     "%",          10,   95,    1,    60},
    {"Argitasun min.",     "lx",         0,    2000,  10,   300},
    {"Ureztatze tartea",   "h",          0,    72,    1,    12},
    {"Ureztatze iraupena", "s",          5,    600,   5,    30},
    {"Debounce softw.",    "",           0,    1,     1,    Cfg::SOFTWARE_DEBOUNCE},
    {"Debounce denbora",   "ms",         1,    50,    1,    Cfg::DEBOUNCE_LOCKOUT_MS},
    {"Beti piztuta",       "",           0,    1,     1,    Cfg::SCREEN_AWAKE},
    {"Pantaila min.",      "min",        0,    59,    1,    Cfg::SCREEN_TIMEOUT_MIN},
    {"Pantaila seg.",      "s",          0,    55,    5,    Cfg::SCREEN_TIMEOUT_SEC},
    {"Pantaila modua",     "",           0,    1,     1,    Cfg::SCREEN_SAVER},
    {"Ordua",              "h",          0,    23,    1,    12},
    {"Minutuak",           "min",        0,    59,    1,    0},
};
