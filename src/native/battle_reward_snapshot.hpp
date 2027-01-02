#pragma once
#include "ffx2_menu_snapshot.hpp"
#include "status_review.hpp"
#include <array>

namespace ffx {
struct BattleRewardRow {
    std::array<uint8_t,96> name{};
    unsigned size=0,id=0,count=0;
};
struct BattleRewardSnapshot {
    BattleStatusTicket ticket{};
    unsigned episode=0;
    bool automatic=false;
    unsigned exp=0,gil=0,gridCount=0,dressCount=0,gridId=0,dressId=0,gridBytes=0,dressBytes=0;
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    decltype(BattleRewardRow::name) gridName{},dressName{};
    std::array<BattleRewardRow,9> ap{};
    std::array<BattleRewardRow,24> items{};
};
namespace ffx2battle {
void prepareRewards(const speechq::Header&,const std::wstring&);
}
}
