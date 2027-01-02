#pragma once
#include "ffx2_battle_events.hpp"

namespace ffx::ffx2battle {
struct ScanLabel {
    std::array<uint8_t,64> bytes{};
    unsigned length=0;
};
struct ScanIcon {
    ScanLabel name;
    unsigned magnitude=0;
};
using ScanStrip=std::array<ScanIcon,24>;
struct ScanSnapshot {
    unsigned version=0,episode=0,hp=0,maxHp=0,mp=0,maxMp=0;
    ScanLabel name,classification;
    std::array<ScanLabel,6> elements,effects;
    ScanStrip status,immune;
    std::array<uint8_t,512> description{};
    unsigned length=0;
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
};
inline std::atomic<unsigned> scanVersion{1};
void observeScan(unsigned epoch,bool running);
void closeScan();
}
