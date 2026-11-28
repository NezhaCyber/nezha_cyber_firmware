#ifndef COLOR_STORAGE_H
#define COLOR_STORAGE_H

#include <globals.h>

#define UI_COLOR_DEFAULT_PRI DEFAULT_PRICOLOR
#define UI_COLOR_DEFAULT_SEC DEFAULT_SECCOLOR
#define UI_COLOR_DEFAULT_BG 0x0
#define UI_COLOR_WHITE_PRI 0xFFFF
#define UI_COLOR_WHITE_SEC 0xCE79
#define UI_COLOR_WHITE_BG 0x0
#define UI_COLOR_DARK_GRAY_PRI 0x8430
#define UI_COLOR_DARK_GRAY_SEC 0x4228
#define UI_COLOR_DARK_GRAY_BG 0x18A3
#define UI_COLOR_RED_PRI 0xF800
#define UI_COLOR_RED_SEC 0xC8E4
#define UI_COLOR_RED_BG 0x0
#define UI_COLOR_ORANGE_PRI 0xFC40
#define UI_COLOR_ORANGE_SEC 0xFE30
#define UI_COLOR_ORANGE_BG 0x0
#define UI_COLOR_YELLOW_PRI 0xFFE0
#define UI_COLOR_YELLOW_SEC 0xCE6A
#define UI_COLOR_YELLOW_BG 0x0
#define UI_COLOR_LIME_GREEN_PRI 0xBFE0
#define UI_COLOR_LIME_GREEN_SEC 0xF7F0
#define UI_COLOR_LIME_GREEN_BG 0x0
#define UI_COLOR_GREEN_PRI 0x07E0
#define UI_COLOR_GREEN_SEC 0x75E4
#define UI_COLOR_GREEN_BG 0x0
#define UI_COLOR_DARK_GREEN_PRI 0x0620
#define UI_COLOR_DARK_GREEN_SEC 0x2524
#define UI_COLOR_DARK_GREEN_BG 0x00E0
#define UI_COLOR_LIGHT_BLUE_PRI 0x96FE
#define UI_COLOR_LIGHT_BLUE_SEC 0xD79F
#define UI_COLOR_LIGHT_BLUE_BG 0x0
#define UI_COLOR_BLUE_PRI 0x001F
#define UI_COLOR_BLUE_SEC 0x0019
#define UI_COLOR_BLUE_BG 0x0
#define UI_COLOR_MIDNIGHT_BLUE_PRI 0x1917
#define UI_COLOR_MIDNIGHT_BLUE_SEC 0x52B4
#define UI_COLOR_MIDNIGHT_BLUE_BG 0x0007
#define UI_COLOR_PURPLE_PRI 0x7819
#define UI_COLOR_PURPLE_SEC 0x93B9
#define UI_COLOR_PURPLE_BG 0x0
#define UI_COLOR_MAGENTA_PRI 0xF81F
#define UI_COLOR_MAGENTA_SEC 0xE5FC
#define UI_COLOR_MAGENTA_BG 0x0
#define UI_COLOR_SHOCKING_PINK_PRI 0xEF7C
#define UI_COLOR_SHOCKING_PINK_SEC 0xFE39
#define UI_COLOR_SHOCKING_PINK_BG 0xE015

/*
 * Curated 24-palette Nezha theme collection.
 * Each entry defines the RGB565 primary/secondary/background triple consumed by
 * NEZHA_THEME_PACKS and the UI_COLORS picker.
 */
#define UI_COLOR_NEZHA_MOTONG_PRI 0xF945       // Nezha 1 signature crimson
#define UI_COLOR_NEZHA_MOTONG_SEC 0xFE60       // Wind-Fire radiant gold
#define UI_COLOR_NEZHA_MOTONG_BG 0x0800        // Volcanic obsidian

#define UI_COLOR_HUN_TIAN_LING_PRI 0xF8A6      // Silk vermilion ribbon
#define UI_COLOR_HUN_TIAN_LING_SEC 0xFC68      // Flame coral edge
#define UI_COLOR_HUN_TIAN_LING_BG 0x1001       // Deep crimson lacquer

#define UI_COLOR_WIND_FIRE_WHEELS_PRI 0xFBA0   // Blazing solar orange-gold
#define UI_COLOR_WIND_FIRE_WHEELS_SEC 0xFEE4   // Molten amber flare
#define UI_COLOR_WIND_FIRE_WHEELS_BG 0x1040    // Scorched charcoal

#define UI_COLOR_QIANKUN_RING_PRI 0xFEA2       // Imperial sacred gold
#define UI_COLOR_QIANKUN_RING_SEC 0xD504       // Burnished bronze
#define UI_COLOR_QIANKUN_RING_BG 0x0841        // Iron obsidian

#define UI_COLOR_FIRE_SPEAR_PRI 0xF883         // Scarlet spearhead
#define UI_COLOR_FIRE_SPEAR_SEC 0xFDAA         // White-hot ember
#define UI_COLOR_FIRE_SPEAR_BG 0x0842          // Forged gunmetal

#define UI_COLOR_LOTUS_REBIRTH_PRI 0xFA31      // Seven-color lotus rose
#define UI_COLOR_LOTUS_REBIRTH_SEC 0xFEEA      // Sacred lotus gold
#define UI_COLOR_LOTUS_REBIRTH_BG 0x1003       // Twilight plum

#define UI_COLOR_DEMON_ORB_SEAL_PRI 0xD11F     // Unleashed Demon Orb violet
#define UI_COLOR_DEMON_ORB_SEAL_SEC 0xF94A     // Crimson curse flame
#define UI_COLOR_DEMON_ORB_SEAL_BG 0x0802      // Abyssal night

#define UI_COLOR_SPIRIT_PEARL_AOBING_PRI 0x3E9F // Ao Bing ice-dragon cyan
#define UI_COLOR_SPIRIT_PEARL_AOBING_SEC 0xA73F // Frost silver-blue
#define UI_COLOR_SPIRIT_PEARL_AOBING_BG 0x00A4  // East-Sea deep abyss

#define UI_COLOR_ICE_FIRE_CLASH_PRI 0xF946     // Demon Orb crimson
#define UI_COLOR_ICE_FIRE_CLASH_SEC 0x3EBF     // Spirit Pearl ice-cyan
#define UI_COLOR_ICE_FIRE_CLASH_BG 0x0823      // Midnight slate

#define UI_COLOR_DRAGON_PALACE_PRI 0x0718      // Deep dragon-palace teal
#define UI_COLOR_DRAGON_PALACE_SEC 0xF9E4      // Lava-chain ember
#define UI_COLOR_DRAGON_PALACE_BG 0x0063       // Ocean trench dark

#define UI_COLOR_CHENTANG_PASS_PRI 0xE1C6      // Cinnabar fortress wall
#define UI_COLOR_CHENTANG_PASS_SEC 0xE671      // Antique scroll gold
#define UI_COLOR_CHENTANG_PASS_BG 0x1082       // Ink-slate tile

#define UI_COLOR_TRIBULATION_PRI 0xDF5F        // Sky-splitting lightning
#define UI_COLOR_TRIBULATION_SEC 0x9B7F        // Thunder electric violet
#define UI_COLOR_TRIBULATION_BG 0x0825         // Stormcloud navy

#define UI_COLOR_SHANHE_SCROLL_PRI 0x26D2      // Song mineral malachite
#define UI_COLOR_SHANHE_SCROLL_SEC 0xE62C      // Scroll ochre gold
#define UI_COLOR_SHANHE_SCROLL_BG 0x08A2       // Ink-wash pine

#define UI_COLOR_TAIYI_IMMORTAL_PRI 0xEFFD     // Kunlun jade-white
#define UI_COLOR_TAIYI_IMMORTAL_SEC 0xFE30     // Celestial peach-gold
#define UI_COLOR_TAIYI_IMMORTAL_BG 0x10A4      // Misty mountain slate

#define UI_COLOR_SHEN_GONGBAO_PRI 0x2F54       // Shadow leopard toxic jade
#define UI_COLOR_SHEN_GONGBAO_SEC 0x919A       // Dark amethyst
#define UI_COLOR_SHEN_GONGBAO_BG 0x0842        // Shadow obsidian

#define UI_COLOR_SIX_ARM_AWAKENED_PRI 0xFA42   // Nezha 2 awakened inferno scarlet
#define UI_COLOR_SIX_ARM_AWAKENED_SEC 0xFF47   // Incandescent solar gold
#define UI_COLOR_SIX_ARM_AWAKENED_BG 0x1800    // Ember black

#define UI_COLOR_JADE_VOID_PALACE_PRI 0x7F3F   // Celestial cyan-white
#define UI_COLOR_JADE_VOID_PALACE_SEC 0xFEE6   // Immortal palace gold
#define UI_COLOR_JADE_VOID_PALACE_BG 0x0864    // Azure sky dark

#define UI_COLOR_DEMON_SEA_RAGE_PRI 0xFA24     // Nezha 2 blazing crimson
#define UI_COLOR_DEMON_SEA_RAGE_SEC 0x2E7E     // Raging ocean wave cyan
#define UI_COLOR_DEMON_SEA_RAGE_BG 0x0064      // Deep sea abyss

#define UI_COLOR_TIANYUAN_CAULDRON_PRI 0xFD62  // Nezha 2 Tianyuan Cauldron molten gold
#define UI_COLOR_TIANYUAN_CAULDRON_SEC 0xF8E3  // Furnace heart crimson
#define UI_COLOR_TIANYUAN_CAULDRON_BG 0x1040   // Forged bronze obsidian

#define UI_COLOR_EAST_SEA_AOGUANG_PRI 0x677F   // Nezha 2 East Sea Dragon King silver-cyan
#define UI_COLOR_EAST_SEA_AOGUANG_SEC 0xFEE8   // Imperial dragon-scale gold
#define UI_COLOR_EAST_SEA_AOGUANG_BG 0x0085    // Abyssal dragon trench

#define UI_COLOR_WEST_SEA_AORUN_PRI 0xC3BF     // Nezha 2 West Sea Ao Run rift violet
#define UI_COLOR_WEST_SEA_AORUN_SEC 0x3F7F     // Spatial tear ice-cyan
#define UI_COLOR_WEST_SEA_AORUN_BG 0x0824      // Midnight void sea

#define UI_COLOR_SHIJI_MAGMA_PRI 0xFB22        // Nezha 2 Shiji Niangniang lava orange
#define UI_COLOR_SHIJI_MAGMA_SEC 0xFDAA        // Glowing quartz ember
#define UI_COLOR_SHIJI_MAGMA_BG 0x1061         // Basalt mountain dark

#define UI_COLOR_WULIANG_IMMORTAL_PRI 0xE688   // Nezha 2 Wuliang gilded bronze-gold
#define UI_COLOR_WULIANG_IMMORTAL_SEC 0x4ED4   // Jade staff emerald
#define UI_COLOR_WULIANG_IMMORTAL_BG 0x08A2    // Ancient temple pine

#define UI_COLOR_NEZHA_CRIMSON_PRI 0xF945      // Pure OLED Nezha crimson
#define UI_COLOR_NEZHA_CRIMSON_SEC 0xFCA6      // Pure OLED coral accent
#define UI_COLOR_NEZHA_CRIMSON_BG 0x0000

#define UI_COLOR_NEZHA_LOTUS_PRI 0xF9EB        // Pure OLED lotus flame
#define UI_COLOR_NEZHA_LOTUS_SEC 0xFD68        // Pure OLED amber-gold
#define UI_COLOR_NEZHA_LOTUS_BG 0x0000

// Extra 哪吒 (Nezha) theme packs
#define UI_COLOR_MU_WANG_FLAME_PRI 0xE1C5      // Mu Wang heartfire crimson
#define UI_COLOR_MU_WANG_FLAME_SEC 0xFD88      // Blazing ember gold
#define UI_COLOR_MU_WANG_FLAME_BG 0x1841       // Volcanic charcoal
#define UI_COLOR_CINNABAR_ARMOR_PRI 0xD145     // Cinnabar armor vermilion
#define UI_COLOR_CINNABAR_ARMOR_SEC 0xFE8C     // Wind-fire gold trim
#define UI_COLOR_CINNABAR_ARMOR_BG 0x1041      // Obsidian lacquer
#define UI_COLOR_LOTUS_PEDESTAL_PRI 0xC169     // Lotus-pedestal rose-crimson
#define UI_COLOR_LOTUS_PEDESTAL_SEC 0xFF11     // Rebirth amber
#define UI_COLOR_LOTUS_PEDESTAL_BG 0x1042      // Ink-violet dusk
#define UI_COLOR_WIND_FIRE_SWORD_PRI 0xFB43    // Wind-fire sword orange
#define UI_COLOR_WIND_FIRE_SWORD_SEC 0xFF09    // Blazing spear gold
#define UI_COLOR_WIND_FIRE_SWORD_BG 0x1040     // Scorched umber
#define UI_COLOR_DEMON_SEA_PRI 0x269D          // Demon-sea rage cyan
#define UI_COLOR_DEMON_SEA_SEC 0xFA71          // Rift magenta
#define UI_COLOR_DEMON_SEA_BG 0x00A3           // Abyssal teal

// Modern Hacker / Cyberpunk Theme Presets
#define UI_COLOR_CYBER_CYAN_PRI 0x07FF
#define UI_COLOR_CYBER_CYAN_SEC 0x5EBD
#define UI_COLOR_CYBER_CYAN_BG 0x0000
#define UI_COLOR_MATRIX_GREEN_PRI 0x07E8
#define UI_COLOR_MATRIX_GREEN_SEC 0x2CE6
#define UI_COLOR_MATRIX_GREEN_BG 0x0000
#define UI_COLOR_HACKER_AMBER_PRI 0xFD20
#define UI_COLOR_HACKER_AMBER_SEC 0xC440
#define UI_COLOR_HACKER_AMBER_BG 0x0000
#define UI_COLOR_NEON_VIOLET_PRI 0xB81F
#define UI_COLOR_NEON_VIOLET_SEC 0x9B9F
#define UI_COLOR_NEON_VIOLET_BG 0x0802
#define UI_COLOR_CYBERPUNK_PRI 0xFFE3
#define UI_COLOR_CYBERPUNK_SEC 0x07DF
#define UI_COLOR_CYBERPUNK_BG 0x0822
#define UI_COLOR_KALI_DRAGON_PRI 0x2D7F
#define UI_COLOR_KALI_DRAGON_SEC 0x7E9F
#define UI_COLOR_KALI_DRAGON_BG 0x0004
#define UI_COLOR_SYNTHWAVE_PRI 0xF8B4
#define UI_COLOR_SYNTHWAVE_SEC 0x9B5F
#define UI_COLOR_SYNTHWAVE_BG 0x1004
#define UI_COLOR_DRACULA_PRI 0xBD3F
#define UI_COLOR_DRACULA_SEC 0x8F5E
#define UI_COLOR_DRACULA_BG 0x18C5
#define UI_COLOR_NORD_FROST_PRI 0x867D
#define UI_COLOR_NORD_FROST_SEC 0x5D7B
#define UI_COLOR_NORD_FROST_BG 0x10C5
#define UI_COLOR_TOKYO_NIGHT_PRI 0x7D7F
#define UI_COLOR_TOKYO_NIGHT_SEC 0xB4DF
#define UI_COLOR_TOKYO_NIGHT_BG 0x10A4
#define UI_COLOR_STEALTH_EMERALD_PRI 0x1E6B
#define UI_COLOR_STEALTH_EMERALD_SEC 0x3B89
#define UI_COLOR_STEALTH_EMERALD_BG 0x0041
#define UI_COLOR_BLOOD_MOON_PRI 0xE084
#define UI_COLOR_BLOOD_MOON_SEC 0xA9E6
#define UI_COLOR_BLOOD_MOON_BG 0x1000
#define UI_COLOR_SOLAR_FLARE_PRI 0xFE60
#define UI_COLOR_SOLAR_FLARE_SEC 0xFB44
#define UI_COLOR_SOLAR_FLARE_BG 0x0800

// Expanded Chinese / Developer / Tactical Curated Themes
#define UI_COLOR_PORCELAIN_BLUE_PRI 0x3C1F
#define UI_COLOR_PORCELAIN_BLUE_SEC 0xCE7F
#define UI_COLOR_PORCELAIN_BLUE_BG 0x0023
#define UI_COLOR_JADE_DYNASTY_PRI 0x0690
#define UI_COLOR_JADE_DYNASTY_SEC 0x9F35
#define UI_COLOR_JADE_DYNASTY_BG 0x0041
#define UI_COLOR_OBSIDIAN_GOLD_PRI 0xF62A
#define UI_COLOR_OBSIDIAN_GOLD_SEC 0xB466
#define UI_COLOR_OBSIDIAN_GOLD_BG 0x0000
#define UI_COLOR_VERMILION_FLAME_PRI 0xFA65
#define UI_COLOR_VERMILION_FLAME_SEC 0xFCC8
#define UI_COLOR_VERMILION_FLAME_BG 0x0800
#define UI_COLOR_GLACIER_SILVER_PRI 0xCEBC
#define UI_COLOR_GLACIER_SILVER_SEC 0x7C51
#define UI_COLOR_GLACIER_SILVER_BG 0x0842
#define UI_COLOR_INK_BAMBOO_PRI 0x2EB7
#define UI_COLOR_INK_BAMBOO_SEC 0x8E78
#define UI_COLOR_INK_BAMBOO_BG 0x0862
#define UI_COLOR_IMPERIAL_PLUM_PRI 0xE21F
#define UI_COLOR_IMPERIAL_PLUM_SEC 0xBCBC
#define UI_COLOR_IMPERIAL_PLUM_BG 0x0802
#define UI_COLOR_CATPPUCCIN_PRI 0xB5FF
#define UI_COLOR_CATPPUCCIN_SEC 0xCD3E
#define UI_COLOR_CATPPUCCIN_BG 0x18E5
#define UI_COLOR_GRUVBOX_PRI 0xFC03
#define UI_COLOR_GRUVBOX_SEC 0xE6D4
#define UI_COLOR_GRUVBOX_BG 0x18C3
#define UI_COLOR_MONOKAI_PRO_PRI 0xAECE
#define UI_COLOR_MONOKAI_PRO_SEC 0xFB4E
#define UI_COLOR_MONOKAI_PRO_BG 0x18E4
#define UI_COLOR_SOLARIZED_DARK_PRI 0x2D13
#define UI_COLOR_SOLARIZED_DARK_SEC 0x94B2
#define UI_COLOR_SOLARIZED_DARK_BG 0x0167
#define UI_COLOR_ONE_DARK_PRO_PRI 0x657D
#define UI_COLOR_ONE_DARK_PRO_SEC 0xC3DB
#define UI_COLOR_ONE_DARK_PRO_BG 0x18E5
#define UI_COLOR_EVERFOREST_PRI 0xA610
#define UI_COLOR_EVERFOREST_SEC 0x7CD0
#define UI_COLOR_EVERFOREST_BG 0x1944
#define UI_COLOR_ROSE_PINE_PRI 0xEDFA
#define UI_COLOR_ROSE_PINE_SEC 0xC53E
#define UI_COLOR_ROSE_PINE_BG 0x18A4
#define UI_COLOR_KANAGAWA_PRI 0xDD2C
#define UI_COLOR_KANAGAWA_SEC 0x7CF7
#define UI_COLOR_KANAGAWA_BG 0x10A4
#define UI_COLOR_CYBER_SAKURA_PRI 0xFB78
#define UI_COLOR_CYBER_SAKURA_SEC 0xFDFB
#define UI_COLOR_CYBER_SAKURA_BG 0x1003
#define UI_COLOR_VENOM_ACID_PRI 0xAFE5
#define UI_COLOR_VENOM_ACID_SEC 0x6F2A
#define UI_COLOR_VENOM_ACID_BG 0x0000
#define UI_COLOR_ELECTRIC_ORANGE_PRI 0xFB40
#define UI_COLOR_ELECTRIC_ORANGE_SEC 0xFD28
#define UI_COLOR_ELECTRIC_ORANGE_BG 0x0000
#define UI_COLOR_COBALT_PULSE_PRI 0x3DFF
#define UI_COLOR_COBALT_PULSE_SEC 0x86DF
#define UI_COLOR_COBALT_PULSE_BG 0x0044
#define UI_COLOR_TWILIGHT_IRIS_PRI 0x847F
#define UI_COLOR_TWILIGHT_IRIS_SEC 0xB59F
#define UI_COLOR_TWILIGHT_IRIS_BG 0x0823
#define UI_COLOR_AURORA_MINT_PRI 0x3693
#define UI_COLOR_AURORA_MINT_SEC 0x875B
#define UI_COLOR_AURORA_MINT_BG 0x0062
#define UI_COLOR_QUANTUM_CORAL_PRI 0xFB90
#define UI_COLOR_QUANTUM_CORAL_SEC 0xFD54
#define UI_COLOR_QUANTUM_CORAL_BG 0x1002
#define UI_COLOR_DESERT_TACTICAL_PRI 0xD50E
#define UI_COLOR_DESERT_TACTICAL_SEC 0xA4AC
#define UI_COLOR_DESERT_TACTICAL_BG 0x10A2

struct ColorEntry {
    const char *name;
    uint16_t priColor;
    uint16_t secColor;
    uint16_t bgColor;
};

struct NezhaThemePack {
    const char *name;
    const char *motto;
    uint16_t priColor;
    uint16_t secColor;
    uint16_t bgColor;
    uint8_t crestStyle; // 1=Nezha1 Flame, 2=Lotus Seal, 3=Ice-Fire Twin, 4=Nezha2 Sea Rage, 5=Nezha2 Dragon Seal
    uint8_t chapter;    // 1 = 哪吒1·魔童降世, 2 = 哪吒2·魔童闹海
    uint32_t ledRgb;
};

// 24 Built-in 哪吒魔童 Theme Packs (12 哪吒1·魔童降世 + 12 哪吒2·魔童闹海)
static constexpr NezhaThemePack NEZHA_THEME_PACKS[] = {
    /*
     * First chapter of the curated theme-pack table.
     * The following 12 entries belong to 哪吒1·魔童降世 (chapter = 1).
     */
    {"Nezha 1: Birth",       "My fate is mine!",         UI_COLOR_NEZHA_MOTONG_PRI,         UI_COLOR_NEZHA_MOTONG_SEC,         UI_COLOR_NEZHA_MOTONG_BG,         1, 1, 0xFF2820},
    {"Hun Tian Ling",        "Crimson silk unbound",     UI_COLOR_HUN_TIAN_LING_PRI,        UI_COLOR_HUN_TIAN_LING_SEC,        UI_COLOR_HUN_TIAN_LING_BG,        1, 1, 0xFF1430},
    {"Wind-Fire Wheels",     "Blazing twin wheels",      UI_COLOR_WIND_FIRE_WHEELS_PRI,     UI_COLOR_WIND_FIRE_WHEELS_SEC,     UI_COLOR_WIND_FIRE_WHEELS_BG,     1, 1, 0xFF7400},
    {"Qiankun Ring",         "Sacred gold restraint",    UI_COLOR_QIANKUN_RING_PRI,         UI_COLOR_QIANKUN_RING_SEC,         UI_COLOR_QIANKUN_RING_BG,         2, 1, 0xFFD410},
    {"Fire-Tipped Spear",    "Piercing ember strike",    UI_COLOR_FIRE_SPEAR_PRI,           UI_COLOR_FIRE_SPEAR_SEC,           UI_COLOR_FIRE_SPEAR_BG,           1, 1, 0xFF1018},
    {"Demon Orb Seal",       "Chaos orb unchained",      UI_COLOR_DEMON_ORB_SEAL_PRI,       UI_COLOR_DEMON_ORB_SEAL_SEC,       UI_COLOR_DEMON_ORB_SEAL_BG,       1, 1, 0xD020FF},
    {"Spirit Pearl AoBing",  "East-Sea ice dragon",      UI_COLOR_SPIRIT_PEARL_AOBING_PRI,  UI_COLOR_SPIRIT_PEARL_AOBING_SEC,  UI_COLOR_SPIRIT_PEARL_AOBING_BG,  3, 1, 0x38D2FF},
    {"Ice & Fire Clash",     "Twin orbs united",         UI_COLOR_ICE_FIRE_CLASH_PRI,       UI_COLOR_ICE_FIRE_CLASH_SEC,       UI_COLOR_ICE_FIRE_CLASH_BG,       3, 1, 0xFF2830},
    {"Chentang Pass",        "Fortress of cinnabar",     UI_COLOR_CHENTANG_PASS_PRI,        UI_COLOR_CHENTANG_PASS_SEC,        UI_COLOR_CHENTANG_PASS_BG,        2, 1, 0xE03830},
    {"Heavenly Tribulation", "Defying sky lightning",    UI_COLOR_TRIBULATION_PRI,          UI_COLOR_TRIBULATION_SEC,          UI_COLOR_TRIBULATION_BG,          3, 1, 0xD8EAFF},
    {"Shanhe Scroll",        "Living painted mountains", UI_COLOR_SHANHE_SCROLL_PRI,        UI_COLOR_SHANHE_SCROLL_SEC,        UI_COLOR_SHANHE_SCROLL_BG,        2, 1, 0x20D890},
    {"Taiyi Immortal",       "Kunlun jade & wine",       UI_COLOR_TAIYI_IMMORTAL_PRI,       UI_COLOR_TAIYI_IMMORTAL_SEC,       UI_COLOR_TAIYI_IMMORTAL_BG,       2, 1, 0xEEFCE8},
    /*
     * Second chapter of the curated theme-pack table.
     * The following 12 entries belong to 哪吒2·魔童闹海 (chapter = 2).
     */
    {"Nezha 2: Sea Rage",    "Shatter heaven and sea!",  UI_COLOR_DEMON_SEA_RAGE_PRI,       UI_COLOR_DEMON_SEA_RAGE_SEC,       UI_COLOR_DEMON_SEA_RAGE_BG,       4, 2, 0xFF4420},
    {"Six-Arm Awakened",     "Inferno demon form",       UI_COLOR_SIX_ARM_AWAKENED_PRI,     UI_COLOR_SIX_ARM_AWAKENED_SEC,     UI_COLOR_SIX_ARM_AWAKENED_BG,     4, 2, 0xFF4810},
    {"Lotus Rebirth",        "Reborn in seven-lotus",    UI_COLOR_LOTUS_REBIRTH_PRI,        UI_COLOR_LOTUS_REBIRTH_SEC,        UI_COLOR_LOTUS_REBIRTH_BG,        2, 2, 0xFF4688},
    {"Tianyuan Cauldron",    "Forge through the flame",  UI_COLOR_TIANYUAN_CAULDRON_PRI,    UI_COLOR_TIANYUAN_CAULDRON_SEC,    UI_COLOR_TIANYUAN_CAULDRON_BG,    4, 2, 0xFFA810},
    {"East Sea Ao Guang",    "Dragon king of East Sea",  UI_COLOR_EAST_SEA_AOGUANG_PRI,     UI_COLOR_EAST_SEA_AOGUANG_SEC,     UI_COLOR_EAST_SEA_AOGUANG_BG,     5, 2, 0x60ECFF},
    {"West Sea Ao Run",      "Rift-blade abyss dragon",  UI_COLOR_WEST_SEA_AORUN_PRI,       UI_COLOR_WEST_SEA_AORUN_SEC,       UI_COLOR_WEST_SEA_AORUN_BG,       5, 2, 0xC070FF},
    {"Jade Void Palace",     "Celestial immortal hall",  UI_COLOR_JADE_VOID_PALACE_PRI,     UI_COLOR_JADE_VOID_PALACE_SEC,     UI_COLOR_JADE_VOID_PALACE_BG,     2, 2, 0x78E6FF},
    {"Dragon Palace Sea",    "Abyssal dragon realm",     UI_COLOR_DRAGON_PALACE_PRI,        UI_COLOR_DRAGON_PALACE_SEC,        UI_COLOR_DRAGON_PALACE_BG,        5, 2, 0x00E0C4},
    {"Shiji Niangniang",     "Volcanic mountain queen",  UI_COLOR_SHIJI_MAGMA_PRI,          UI_COLOR_SHIJI_MAGMA_SEC,          UI_COLOR_SHIJI_MAGMA_BG,          1, 2, 0xFF6418},
    {"Shen Gongbao",         "Shadow leopard scheme",    UI_COLOR_SHEN_GONGBAO_PRI,         UI_COLOR_SHEN_GONGBAO_SEC,         UI_COLOR_SHEN_GONGBAO_BG,         5, 2, 0x28E8A0},
    {"Wuliang Immortal",     "Gilded celestial elder",   UI_COLOR_WULIANG_IMMORTAL_PRI,     UI_COLOR_WULIANG_IMMORTAL_SEC,     UI_COLOR_WULIANG_IMMORTAL_BG,     2, 2, 0xE8D040},
    {"Nezha Crimson",        "Pure OLED demon crimson",  UI_COLOR_NEZHA_CRIMSON_PRI,        UI_COLOR_NEZHA_CRIMSON_SEC,        UI_COLOR_NEZHA_CRIMSON_BG,        4, 2, 0xFF2820},
    /*
     * Five extra 哪吒 (Nezha) theme packs.
     */
    {"Mu Wang Flame",        "Red-boy heartfire",        UI_COLOR_MU_WANG_FLAME_PRI,        UI_COLOR_MU_WANG_FLAME_SEC,        UI_COLOR_MU_WANG_FLAME_BG,       1, 1, 0xFF3020},
    {"Cinnabar Armor",       "Cinnabar-scaled defense",  UI_COLOR_CINNABAR_ARMOR_PRI,       UI_COLOR_CINNABAR_ARMOR_SEC,       UI_COLOR_CINNABAR_ARMOR_BG,      2, 1, 0xD02020},
    {"Lotus Pedestal",       "Rise from the lotus",      UI_COLOR_LOTUS_PEDESTAL_PRI,       UI_COLOR_LOTUS_PEDESTAL_SEC,       UI_COLOR_LOTUS_PEDESTAL_BG,      2, 1, 0xFF4688},
    {"Wind-Fire Sword",      "Piercing wind-fire edge",  UI_COLOR_WIND_FIRE_SWORD_PRI,      UI_COLOR_WIND_FIRE_SWORD_SEC,      UI_COLOR_WIND_FIRE_SWORD_BG,     1, 1, 0xFF7000},
    {"Demon Sea",            "Rage of the demon sea",    UI_COLOR_DEMON_SEA_PRI,            UI_COLOR_DEMON_SEA_SEC,            UI_COLOR_DEMON_SEA_BG,           5, 2, 0x20E0FF},
};

static constexpr int NEZHA_THEME_COUNT = sizeof(NEZHA_THEME_PACKS) / sizeof(NEZHA_THEME_PACKS[0]);
static constexpr int NEZHA_CHAPTER2_START = 12;

static constexpr ColorEntry UI_COLORS[] = {
    {"Default",              UI_COLOR_DEFAULT_PRI,              UI_COLOR_DEFAULT_SEC,              UI_COLOR_DEFAULT_BG             },
    // 24 Curated 哪吒1 & 哪吒2 Themes
    {"Nezha 1: Birth",       UI_COLOR_NEZHA_MOTONG_PRI,         UI_COLOR_NEZHA_MOTONG_SEC,         UI_COLOR_NEZHA_MOTONG_BG        },
    {"Nezha 2: Sea Rage",    UI_COLOR_DEMON_SEA_RAGE_PRI,       UI_COLOR_DEMON_SEA_RAGE_SEC,       UI_COLOR_DEMON_SEA_RAGE_BG      },
    {"Hun Tian Ling",        UI_COLOR_HUN_TIAN_LING_PRI,        UI_COLOR_HUN_TIAN_LING_SEC,        UI_COLOR_HUN_TIAN_LING_BG       },
    {"Wind-Fire Wheels",     UI_COLOR_WIND_FIRE_WHEELS_PRI,     UI_COLOR_WIND_FIRE_WHEELS_SEC,     UI_COLOR_WIND_FIRE_WHEELS_BG    },
    {"Qiankun Ring",         UI_COLOR_QIANKUN_RING_PRI,         UI_COLOR_QIANKUN_RING_SEC,         UI_COLOR_QIANKUN_RING_BG        },
    {"Fire-Tipped Spear",    UI_COLOR_FIRE_SPEAR_PRI,           UI_COLOR_FIRE_SPEAR_SEC,           UI_COLOR_FIRE_SPEAR_BG          },
    {"Lotus Rebirth",        UI_COLOR_LOTUS_REBIRTH_PRI,        UI_COLOR_LOTUS_REBIRTH_SEC,        UI_COLOR_LOTUS_REBIRTH_BG       },
    {"Demon Orb Seal",       UI_COLOR_DEMON_ORB_SEAL_PRI,       UI_COLOR_DEMON_ORB_SEAL_SEC,       UI_COLOR_DEMON_ORB_SEAL_BG      },
    {"Spirit Pearl AoBing",  UI_COLOR_SPIRIT_PEARL_AOBING_PRI,  UI_COLOR_SPIRIT_PEARL_AOBING_SEC,  UI_COLOR_SPIRIT_PEARL_AOBING_BG },
    {"Ice & Fire Clash",     UI_COLOR_ICE_FIRE_CLASH_PRI,       UI_COLOR_ICE_FIRE_CLASH_SEC,       UI_COLOR_ICE_FIRE_CLASH_BG      },
    {"Tianyuan Cauldron",    UI_COLOR_TIANYUAN_CAULDRON_PRI,    UI_COLOR_TIANYUAN_CAULDRON_SEC,    UI_COLOR_TIANYUAN_CAULDRON_BG   },
    {"East Sea Ao Guang",    UI_COLOR_EAST_SEA_AOGUANG_PRI,     UI_COLOR_EAST_SEA_AOGUANG_SEC,     UI_COLOR_EAST_SEA_AOGUANG_BG    },
    {"West Sea Ao Run",      UI_COLOR_WEST_SEA_AORUN_PRI,       UI_COLOR_WEST_SEA_AORUN_SEC,       UI_COLOR_WEST_SEA_AORUN_BG      },
    {"Dragon Palace Sea",    UI_COLOR_DRAGON_PALACE_PRI,        UI_COLOR_DRAGON_PALACE_SEC,        UI_COLOR_DRAGON_PALACE_BG       },
    {"Chentang Pass",        UI_COLOR_CHENTANG_PASS_PRI,        UI_COLOR_CHENTANG_PASS_SEC,        UI_COLOR_CHENTANG_PASS_BG       },
    {"Heavenly Tribulation", UI_COLOR_TRIBULATION_PRI,          UI_COLOR_TRIBULATION_SEC,          UI_COLOR_TRIBULATION_BG         },
    {"Shanhe Scroll",        UI_COLOR_SHANHE_SCROLL_PRI,        UI_COLOR_SHANHE_SCROLL_SEC,        UI_COLOR_SHANHE_SCROLL_BG       },
    {"Taiyi Immortal",       UI_COLOR_TAIYI_IMMORTAL_PRI,       UI_COLOR_TAIYI_IMMORTAL_SEC,       UI_COLOR_TAIYI_IMMORTAL_BG      },
    {"Shiji Niangniang",     UI_COLOR_SHIJI_MAGMA_PRI,          UI_COLOR_SHIJI_MAGMA_SEC,          UI_COLOR_SHIJI_MAGMA_BG         },
    {"Shen Gongbao",         UI_COLOR_SHEN_GONGBAO_PRI,         UI_COLOR_SHEN_GONGBAO_SEC,         UI_COLOR_SHEN_GONGBAO_BG        },
    {"Wuliang Immortal",     UI_COLOR_WULIANG_IMMORTAL_PRI,     UI_COLOR_WULIANG_IMMORTAL_SEC,     UI_COLOR_WULIANG_IMMORTAL_BG    },
    {"Six-Arm Awakened",     UI_COLOR_SIX_ARM_AWAKENED_PRI,     UI_COLOR_SIX_ARM_AWAKENED_SEC,     UI_COLOR_SIX_ARM_AWAKENED_BG    },
    {"Jade Void Palace",     UI_COLOR_JADE_VOID_PALACE_PRI,     UI_COLOR_JADE_VOID_PALACE_SEC,     UI_COLOR_JADE_VOID_PALACE_BG    },
    {"Nezha Crimson",        UI_COLOR_NEZHA_CRIMSON_PRI,        UI_COLOR_NEZHA_CRIMSON_SEC,        UI_COLOR_NEZHA_CRIMSON_BG       },
    {"Nezha Lotus",          UI_COLOR_NEZHA_LOTUS_PRI,          UI_COLOR_NEZHA_LOTUS_SEC,          UI_COLOR_NEZHA_LOTUS_BG         },
    // Traditional Chinese / Tactical / Developer Palettes
    {"Obsidian Gold",        UI_COLOR_OBSIDIAN_GOLD_PRI,        UI_COLOR_OBSIDIAN_GOLD_SEC,        UI_COLOR_OBSIDIAN_GOLD_BG       },
    {"Vermilion Flame",      UI_COLOR_VERMILION_FLAME_PRI,      UI_COLOR_VERMILION_FLAME_SEC,      UI_COLOR_VERMILION_FLAME_BG     },
    {"Porcelain Blue",       UI_COLOR_PORCELAIN_BLUE_PRI,       UI_COLOR_PORCELAIN_BLUE_SEC,       UI_COLOR_PORCELAIN_BLUE_BG      },
    {"Jade Dynasty",         UI_COLOR_JADE_DYNASTY_PRI,         UI_COLOR_JADE_DYNASTY_SEC,         UI_COLOR_JADE_DYNASTY_BG        },
    {"Ink Bamboo",           UI_COLOR_INK_BAMBOO_PRI,           UI_COLOR_INK_BAMBOO_SEC,           UI_COLOR_INK_BAMBOO_BG          },
    {"Imperial Plum",        UI_COLOR_IMPERIAL_PLUM_PRI,        UI_COLOR_IMPERIAL_PLUM_SEC,        UI_COLOR_IMPERIAL_PLUM_BG       },
    {"Glacier Silver",       UI_COLOR_GLACIER_SILVER_PRI,       UI_COLOR_GLACIER_SILVER_SEC,       UI_COLOR_GLACIER_SILVER_BG      },
    {"Cyber Cyan",           UI_COLOR_CYBER_CYAN_PRI,           UI_COLOR_CYBER_CYAN_SEC,           UI_COLOR_CYBER_CYAN_BG          },
    {"Matrix Green",         UI_COLOR_MATRIX_GREEN_PRI,         UI_COLOR_MATRIX_GREEN_SEC,         UI_COLOR_MATRIX_GREEN_BG        },
    {"Hacker Amber",         UI_COLOR_HACKER_AMBER_PRI,         UI_COLOR_HACKER_AMBER_SEC,         UI_COLOR_HACKER_AMBER_BG        },
    {"Neon Violet",          UI_COLOR_NEON_VIOLET_PRI,          UI_COLOR_NEON_VIOLET_SEC,          UI_COLOR_NEON_VIOLET_BG         },
    {"Cyberpunk 2077",       UI_COLOR_CYBERPUNK_PRI,            UI_COLOR_CYBERPUNK_SEC,            UI_COLOR_CYBERPUNK_BG           },
    {"Kali Dragon",          UI_COLOR_KALI_DRAGON_PRI,          UI_COLOR_KALI_DRAGON_SEC,          UI_COLOR_KALI_DRAGON_BG         },
    {"Electric Orange",      UI_COLOR_ELECTRIC_ORANGE_PRI,      UI_COLOR_ELECTRIC_ORANGE_SEC,      UI_COLOR_ELECTRIC_ORANGE_BG     },
    {"Venom Acid",           UI_COLOR_VENOM_ACID_PRI,           UI_COLOR_VENOM_ACID_SEC,           UI_COLOR_VENOM_ACID_BG          },
    {"Cobalt Pulse",         UI_COLOR_COBALT_PULSE_PRI,         UI_COLOR_COBALT_PULSE_SEC,         UI_COLOR_COBALT_PULSE_BG        },
    {"Aurora Mint",          UI_COLOR_AURORA_MINT_PRI,          UI_COLOR_AURORA_MINT_SEC,          UI_COLOR_AURORA_MINT_BG         },
    {"Cyber Sakura",         UI_COLOR_CYBER_SAKURA_PRI,         UI_COLOR_CYBER_SAKURA_SEC,         UI_COLOR_CYBER_SAKURA_BG        },
    {"Twilight Iris",        UI_COLOR_TWILIGHT_IRIS_PRI,        UI_COLOR_TWILIGHT_IRIS_SEC,        UI_COLOR_TWILIGHT_IRIS_BG       },
    {"Quantum Coral",        UI_COLOR_QUANTUM_CORAL_PRI,        UI_COLOR_QUANTUM_CORAL_SEC,        UI_COLOR_QUANTUM_CORAL_BG       },
    {"Desert Tactical",      UI_COLOR_DESERT_TACTICAL_PRI,      UI_COLOR_DESERT_TACTICAL_SEC,      UI_COLOR_DESERT_TACTICAL_BG     },
    {"Synthwave",            UI_COLOR_SYNTHWAVE_PRI,            UI_COLOR_SYNTHWAVE_SEC,            UI_COLOR_SYNTHWAVE_BG           },
    {"Dracula",              UI_COLOR_DRACULA_PRI,              UI_COLOR_DRACULA_SEC,              UI_COLOR_DRACULA_BG             },
    {"Nord Frost",           UI_COLOR_NORD_FROST_PRI,           UI_COLOR_NORD_FROST_SEC,           UI_COLOR_NORD_FROST_BG          },
    {"Tokyo Night",          UI_COLOR_TOKYO_NIGHT_PRI,          UI_COLOR_TOKYO_NIGHT_SEC,          UI_COLOR_TOKYO_NIGHT_BG         },
    {"Catppuccin Mocha",     UI_COLOR_CATPPUCCIN_PRI,           UI_COLOR_CATPPUCCIN_SEC,           UI_COLOR_CATPPUCCIN_BG          },
    {"Gruvbox Warm",         UI_COLOR_GRUVBOX_PRI,              UI_COLOR_GRUVBOX_SEC,              UI_COLOR_GRUVBOX_BG             },
    {"Monokai Pro",          UI_COLOR_MONOKAI_PRO_PRI,          UI_COLOR_MONOKAI_PRO_SEC,          UI_COLOR_MONOKAI_PRO_BG         },
    {"Solarized Dark",       UI_COLOR_SOLARIZED_DARK_PRI,       UI_COLOR_SOLARIZED_DARK_SEC,       UI_COLOR_SOLARIZED_DARK_BG      },
    {"One Dark Pro",         UI_COLOR_ONE_DARK_PRO_PRI,         UI_COLOR_ONE_DARK_PRO_SEC,         UI_COLOR_ONE_DARK_PRO_BG        },
    {"Everforest",           UI_COLOR_EVERFOREST_PRI,           UI_COLOR_EVERFOREST_SEC,           UI_COLOR_EVERFOREST_BG          },
    {"Rose Pine",            UI_COLOR_ROSE_PINE_PRI,            UI_COLOR_ROSE_PINE_SEC,            UI_COLOR_ROSE_PINE_BG           },
    {"Kanagawa Wave",        UI_COLOR_KANAGAWA_PRI,             UI_COLOR_KANAGAWA_SEC,             UI_COLOR_KANAGAWA_BG            },
    {"Stealth Emerald",      UI_COLOR_STEALTH_EMERALD_PRI,      UI_COLOR_STEALTH_EMERALD_SEC,      UI_COLOR_STEALTH_EMERALD_BG     },
    {"Blood Moon",           UI_COLOR_BLOOD_MOON_PRI,           UI_COLOR_BLOOD_MOON_SEC,           UI_COLOR_BLOOD_MOON_BG          },
    {"Solar Flare",          UI_COLOR_SOLAR_FLARE_PRI,          UI_COLOR_SOLAR_FLARE_SEC,          UI_COLOR_SOLAR_FLARE_BG         },
    {"White",                UI_COLOR_WHITE_PRI,                UI_COLOR_WHITE_SEC,                UI_COLOR_WHITE_BG               },
    {"Dark Gray",            UI_COLOR_DARK_GRAY_PRI,            UI_COLOR_DARK_GRAY_SEC,            UI_COLOR_DARK_GRAY_BG           },
    {"Red",                  UI_COLOR_RED_PRI,                  UI_COLOR_RED_SEC,                  UI_COLOR_RED_BG                 },
    {"Orange",               UI_COLOR_ORANGE_PRI,               UI_COLOR_ORANGE_SEC,               UI_COLOR_ORANGE_BG              },
    {"Yellow",               UI_COLOR_YELLOW_PRI,               UI_COLOR_YELLOW_SEC,               UI_COLOR_YELLOW_BG              },
    {"Lime Green",           UI_COLOR_LIME_GREEN_PRI,           UI_COLOR_LIME_GREEN_SEC,           UI_COLOR_LIME_GREEN_BG          },
    {"Green",                UI_COLOR_GREEN_PRI,                UI_COLOR_GREEN_SEC,                UI_COLOR_GREEN_BG               },
    {"Dark Green",           UI_COLOR_DARK_GREEN_PRI,           UI_COLOR_DARK_GREEN_SEC,           UI_COLOR_DARK_GREEN_BG          },
    {"Light Blue",           UI_COLOR_LIGHT_BLUE_PRI,           UI_COLOR_LIGHT_BLUE_SEC,           UI_COLOR_LIGHT_BLUE_BG          },
    {"Blue",                 UI_COLOR_BLUE_PRI,                 UI_COLOR_BLUE_SEC,                 UI_COLOR_BLUE_BG                },
    {"Midnight Blue",        UI_COLOR_MIDNIGHT_BLUE_PRI,        UI_COLOR_MIDNIGHT_BLUE_SEC,        UI_COLOR_MIDNIGHT_BLUE_BG       },
    {"Purple",               UI_COLOR_PURPLE_PRI,               UI_COLOR_PURPLE_SEC,               UI_COLOR_PURPLE_BG              },
    {"Magenta",              UI_COLOR_MAGENTA_PRI,              UI_COLOR_MAGENTA_SEC,              UI_COLOR_MAGENTA_BG             },
    {"Shocking Pink",        UI_COLOR_SHOCKING_PINK_PRI,        UI_COLOR_SHOCKING_PINK_SEC,        UI_COLOR_SHOCKING_PINK_BG       },
};

static constexpr int UI_COLOR_COUNT = sizeof(UI_COLORS) / sizeof(UI_COLORS[0]);

#endif // COLOR_STORAGE_H
