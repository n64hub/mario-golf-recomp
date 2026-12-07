#ifndef __MG_H__
#define __MG_H__

#include <cstdint>
#include <string_view>

namespace mg {
    inline constexpr std::u8string_view program_id = u8"MarioGolfRecompiled";
    inline constexpr std::string_view program_name = "Mario Golf: Recompiled";

    // The game's code sections (register_overlays.cpp) and the patches over it (register_patches.cpp).
    void register_overlays();
    void register_patches();

    // The settings (config.cpp): RecompFrontend's tabs.
    void init_config();
    // Whether the General tab's Enhancements option is On (config.cpp).
    bool enhancements();
    // The Sound tab's Ambient Volume, 0-100 (config.cpp), which the courses' ambience is played at (sound.cpp).
    double ambient_volume();

    // Whether the Graphics tab's Bluer Skies option is On (config.cpp): the sky drawn deep blue down toward the
    // horizon, as by a renderer that blends its shade with perspective, where a console's is pale (backdrop.cpp).
    bool bluer_skies();

    // A vertex of the sky (Vtx_t: x, y, z, flag, s, t, red, green, blue, alpha), as backdrop.cpp and border.cpp read
    // and write it, 16 bytes at a KSEG0 address of the game's RAM (each 32-bit word in the host's order).
    struct SkyVertex {
        int32_t x, y, z, s, t, c[4];
        uint32_t flag;
    };
    inline SkyVertex read_sky_vertex(const uint8_t* rdram, uint32_t addr) {
        auto word = [&](uint32_t a) { return *reinterpret_cast<const uint32_t*>(rdram + (a & 0x7FFFFC)); };
        uint32_t a = word(addr), b = word(addr + 4), c = word(addr + 8), d = word(addr + 12);
        return { int16_t(a >> 16), int16_t(a), int16_t(b >> 16), int16_t(c >> 16), int16_t(c),
                 { int32_t(d >> 24), int32_t((d >> 16) & 0xFF), int32_t((d >> 8) & 0xFF), int32_t(d & 0xFF) },
                 b & 0xFFFF };
    }
    inline void write_sky_vertex(uint8_t* rdram, uint32_t addr, const SkyVertex& v) {
        auto word = [&](uint32_t a, uint32_t value) { *reinterpret_cast<uint32_t*>(rdram + (a & 0x7FFFFC)) = value; };
        word(addr, (uint32_t(uint16_t(v.x)) << 16) | uint16_t(v.y));
        word(addr + 4, (uint32_t(uint16_t(v.z)) << 16) | (v.flag & 0xFFFF));
        word(addr + 8, (uint32_t(uint16_t(v.s)) << 16) | uint16_t(v.t));
        word(addr + 12, (uint32_t(v.c[0]) << 24) | (uint32_t(v.c[1]) << 16) | (uint32_t(v.c[2]) << 8) | uint32_t(v.c[3]));
    }
    // The sky's ten vertices with its near edge moved past the screen's top where the course fills the picture (a hole
    // or the opening, with Aspect Ratio Expand), as border.cpp draws them; false, and v left as it is, elsewhere.
    bool reach_sky(uint8_t* rdram, SkyVertex* v);

    // The TLB's window (tlb.cpp): hands the runtime its osVirtualToPhysical and RSP-task callbacks, before the game runs.
    void init_tlb(uint8_t* rdram);
}

#endif
