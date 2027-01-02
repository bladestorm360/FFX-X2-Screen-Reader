#pragma once
#if FFX2_SUPPORT
#include "ffx2_optional.hpp"
#include <algorithm>

namespace ffx::activity {
inline bool urgent(unsigned seconds,bool fraction,unsigned previous,bool hadFraction) {
    if(!seconds && !fraction) return previous || hadFraction;
    for(unsigned mark:{600u,540u,480u,420u,360u,300u,240u,180u,120u,60u,30u,10u,5u})
        if(previous>mark && seconds<=mark) return true;
    return false;
}
inline float urgency(unsigned seconds,bool fraction) {
    if(!seconds) return fraction?0.f:330.f;
    return seconds<=5?1100.f:seconds<=10?880.f:seconds<=30?660.f:0.f;
}
inline bool different(const Focus& a,const Focus& b) {
    return a.kind!=b.kind || a.number!=b.number || a.trait!=b.trait ||
        a.amount!=b.amount || a.stock!=b.stock || a.price!=b.price;
}
inline bool wager(Mode m) {return m==Mode::Bet || m==Mode::Win || m==Mode::Double || m==Mode::Stake || m==Mode::Slots;}
inline bool changed(const Frame& s,const Frame& old,bool opening) {
    // A spin opens with every row moving. Stopped reels left from the last
    // spin stay silent until the next spin.
    if(opening && s.mode==Mode::Slots && old.mode==Mode::Reels) return s.value[5] && !old.value[2];
    if(opening) return s.mode==Mode::Reels?!s.value[0] && !s.value[1] && !s.value[2]:!wager(s.mode);
    if(urgent(s.seconds,s.fraction,old.seconds,old.fraction) || s.seconds>old.seconds) return true;
    if(s.mode==Mode::Slots)
        return s.value[0]!=old.value[0] || s.value[1]!=old.value[1] || s.value[2]!=old.value[2];
    if(s.mode==Mode::Gauntlet)
        return s.value[0]!=old.value[0] || s.value[2]!=old.value[2] ||
            (s.value[1]!=old.value[1] && (s.value[1]<=2 || s.value[1]>old.value[1]));
    return s.value!=old.value || different(s.coin,old.coin);
}

// Below this point only the preparation worker uses the owned numbers.
inline std::wstring remaining(unsigned seconds,bool fraction) {
    if(!seconds) return fraction?L"Less than a second remaining.":L"Time's up.";
    const auto minutes=seconds/60;
    seconds%=60;
    std::wstring text;
    if(minutes) text=std::to_wstring(minutes)+(minutes==1?L" minute ":L" minutes ");
    if(seconds) text+=std::to_wstring(seconds)+(seconds==1?L" second ":L" seconds ");
    return text+L"remaining.";
}
inline std::wstring focus(const Focus& c,bool requested) {
    using std::to_wstring;
    if(c.kind==Focus::Empty) return L"No coin.";
    std::wstring text=(c.kind==Focus::Entry?L"Entry ":L"Border ")+to_wstring(c.number)+L".";
    switch(c.trait) {
    case Trait::Quota:text+=L" Quota times "+to_wstring(c.amount)+L".";break;
    case Trait::Gil:text+=L" Double gil.";break;
    case Trait::Haul:text+=L" Double coin haul.";break;
    case Trait::Item:text+=L" Item.";break;
    case Trait::Coin:text+=L" Coin.";break;
    case Trait::RareItem:text+=L" Rare item.";break;
    case Trait::RareCoin:text+=L" Rare coin.";break;
    case Trait::CountEcho:text+=L" Coin count echo.";break;
    case Trait::MultEcho:text+=L" Multiplier echo.";break;
    case Trait::GainGil:case Trait::LoseGil:
        text+=(c.trait==Trait::GainGil?L" Plus ":L" Minus ")+to_wstring(c.amount)+L" gil.";break;
    case Trait::GainCoin:case Trait::LoseCoin:
        text+=(c.trait==Trait::GainCoin?L" Plus ":L" Minus ")+to_wstring(c.amount)+L" coins.";break;
    default:break;
    }
    if(requested && c.kind==Focus::Entry)
        text+=L" Stock "+to_wstring(c.stock)+L". Value "+to_wstring(c.price)+L" gil.";
    return text;
}
inline std::wstring sphere(const Frame& s,const Frame& old,bool requested,float& tone) {
    using std::to_wstring;
    const auto& v=s.value;
    const bool turn=old.mode!=Mode::Board || v[3]!=old.value[3] || v[0]!=old.value[0];
    std::wstring echoes;
    if(v[7]) echoes+=L" Coin count "+to_wstring(v[7]-1)+L" times "+to_wstring(v[8]-1)+L".";
    if(v[9]) echoes+=L" Multiplier "+to_wstring(v[9]-1)+L" times "+to_wstring(v[10]-1)+L".";
    if(turn || requested) {
        if(!tone) tone=1100;
        return L"Core "+to_wstring(v[0])+L". "+focus(s.coin,requested)+L" Sum "+to_wstring(v[1])+
            L". Next "+to_wstring(v[2])+L", "+to_wstring(v[2]+v[0])+L", "+to_wstring(v[2]+2*v[0])+
            L". Turn "+to_wstring(v[3])+L" of "+to_wstring(v[4])+L". Quota "+to_wstring(v[5])+
            L" of "+to_wstring(v[6])+L"."+echoes+L" "+remaining(s.seconds,s.fraction);
    }
    std::wstring text;
    if(v[1]!=old.value[1] || v[2]!=old.value[2]) {
        if(!tone) tone=880;
        text=L"Sum "+to_wstring(v[1])+L". Next "+to_wstring(v[2])+L".";
    }
    if(different(s.coin,old.coin)) {
        if(!text.empty()) text+=L" ";
        text+=focus(s.coin,false);
    }
    if(v[5]!=old.value[5] || v[6]!=old.value[6]) {
        if(!text.empty()) text+=L" ";
        text+=L"Quota "+to_wstring(v[5])+L" of "+to_wstring(v[6])+L".";
    }
    if(!echoes.empty() && !std::equal(v.begin()+7,v.end(),old.value.begin()+7))
        text+=text.empty()?echoes.substr(1):echoes;
    if(urgent(s.seconds,s.fraction,old.seconds,old.fraction) || s.seconds>old.seconds)
        text+=(text.empty()?L"":L" ")+remaining(s.seconds,s.fraction);
    return text;
}
inline std::wstring course(const Frame& s,const Frame& old,bool full,bool timed,float& tone) {
    using std::to_wstring;
    const auto& v=s.value;
    std::wstring text;
    const auto append=[&](const std::wstring& line) {if(!text.empty()) text+=L" ";text+=line;};
    if(full || timed) append(L"Gauntlet. "+remaining(s.seconds,s.fraction));
    if(full || v[0]!=old.value[0]) {
        append(L"HP "+to_wstring(v[0])+L".");
        if(!full && v[0]<old.value[0]) tone=330;
    }
    if(full || (v[1]!=old.value[1] && (v[1]<=2 || v[1]>old.value[1]))) {
        append(L"Ammo "+to_wstring(v[1])+L".");
        if(!tone && v[1]<=2) tone=v[1]?660.f:330.f;
    }
    if(full || v[2]!=old.value[2]) {
        append(L"Score "+to_wstring(v[2])+L".");
        if(!full && !tone) tone=v[2]>old.value[2]?1100.f:330.f;
    }
    return text;
}
// Sky Slots fiends by reel model 4124-4130 (battle/kernel/monster.bin 28-34).
inline std::wstring reels(const Frame& s,const Frame& old,bool full) {
    static constexpr const wchar_t* fiends[]={L"Divebeak",L"Peregrine",L"Aquila",L"Death Dauber",
        L"Assassin Bee",L"Aculeate",L"Vespa"};
    static constexpr const wchar_t* rows[]={L"Top",L"Middle",L"Bottom"};
    const auto& v=s.value;
    if(!v[0] && !v[1] && !v[2]) return L"Reels spinning.";
    std::wstring text;
    for(unsigned r=0;r<3;++r) {
        if(!full && (!v[r] || v[r]==old.value[r])) continue;
        if(!text.empty()) text+=L' ';
        text+=std::wstring(rows[r])+L", "+(v[r]?fiends[v[r]-4124]:L"moving")+L".";
    }
    if(v[0] && v[0]==v[1] && v[1]==v[2]) text+=L" All three match.";
    return text;
}
inline std::wstring describe(const Frame& s,const Frame& old,bool requested,float& tone) {
    using std::to_wstring;
    const bool fresh=s.mode!=old.mode,full=requested || fresh;
    const bool timed=urgent(s.seconds,s.fraction,old.seconds,old.fraction) || s.seconds>old.seconds;
    if((timed || fresh) && (s.seconds || s.fraction || timed)) tone=urgency(s.seconds,s.fraction);
    const auto& v=s.value;
    const auto num=[&](unsigned i){return to_wstring(v[i]);};
    switch(s.mode) {
    case Mode::Dig:return L"Digging. "+remaining(s.seconds,s.fraction);
    case Mode::Sand:return L"Passage of Sand. "+remaining(s.seconds,s.fraction);
    case Mode::Chase:return L"Chocobo chase. "+remaining(s.seconds,s.fraction);
    case Mode::Rescue:return L"Mi'ihen. "+remaining(s.seconds,s.fraction);
    case Mode::Run:return L"Reptile Run. Time left "+to_wstring(s.seconds)+L".";
    case Mode::Gauntlet:return course(s,old,full,timed,tone);
    case Mode::Board:return sphere(s,old,requested,tone);
    case Mode::Coin:
        if(!fresh && v[3]!=old.value[3]) tone=v[3]<old.value[3]?1100.f:660.f;
        return (full || v[0]!=old.value[0] || v[1]!=old.value[1] || v[2]!=old.value[2]?
            L"Coin "+num(0)+L". Stock "+num(1)+L". Value "+num(2)+L" gil. ":L"")+L"Choose "+num(3)+L".";
    case Mode::Machina:
        if(!fresh) tone=v[0]>old.value[0]?1100.f:660.f;
        return L"Machina. Gullwings "+num(0)+L". Al Bhed "+num(1)+L".";
    case Mode::Tower:
        if(!full && v[0]==old.value[0]) {
            tone=v[2]>old.value[2]?330.f:1100.f;
            return {};
        }
        return L"Tower "+num(0)+L". Hits "+num(1)+L". Misses "+num(2)+L".";
    case Mode::Tickets:
        if(!fresh && v[0]==old.value[0]+1) tone=v[1]>old.value[1]?1100.f:330.f;
        return L"Pitched "+num(0)+L" of 10. Sold "+num(1)+L". Profit "+num(2)+L" gil.";
    case Mode::Balloons:case Mode::Ranch:case Mode::Real:
        if(!fresh && v[0]<old.value[0]) tone=v[0]?1100.f:1320.f;
        return (s.mode==Mode::Balloons?L"Balloons left. ":s.mode==Mode::Real?L"Real fiends left. ":L"Fiends left. ")+num(0)+L".";
    case Mode::Cactuar:
        if(!fresh) tone=v[0]<old.value[0]?1100.f:v[1]<old.value[1]?330.f:0.f;
        if(!full) return L"HP "+num(0)+L". Ammo "+num(1)+L".";
        return L"Cactuar HP "+num(0)+L". Ammo "+num(1)+L". Score "+num(2)+L". Chain "+num(3)+L".";
    default:break;
    }
    if(wager(s.mode)) {
        tone=880;
        if(s.mode==Mode::Bet) return L"Bet "+num(0)+L". Credits left "+num(1)+L".";
        if(s.mode==Mode::Slots && fresh && !requested && old.mode==Mode::Reels) {
            Frame spin;spin.mode=Mode::Reels;
            for(unsigned r=0;r<3;++r) spin.value[r]=v[3+r];
            return reels(spin,old,false);
        }
        if(s.mode==Mode::Slots) return L"Tickets "+num(0)+L". Cost "+num(1)+L". Credits left "+num(2)+L".";
        const auto prefix=s.mode==Mode::Win?L"Entrant "+num(4)+L". ":s.mode==Mode::Double?
            L"Entrants "+num(4)+L" and "+num(5)+L". ":L"Credits "+num(4)+L". ";
        return prefix+L"Tickets "+num(0)+L" of "+num(2)+L". Cost "+num(3)+L" credits.";
    }
    if(s.mode==Mode::Gull) {
        if(!fresh) tone=v[4]>old.value[4]?330.f:1100.f;
        return L"Gull Force. Stage "+num(0)+L", "+num(1)+L". Hits "+num(3)+L" of "+num(2)+L". Misses "+num(4)+L".";
    }
    if(s.mode==Mode::Tally) {tone=880;return L"Time tally "+num(0)+L".";}
    if(s.mode==Mode::Reels) return reels(s,old,full);
    if(s.mode==Mode::Monkey) {
        if(!fresh) tone=v[1]>old.value[1]?1100.f:v[1]<old.value[1]?660.f:880.f;
        return L"Weight "+num(1)+L" of "+num(0)+L". Chests "+num(2)+L". Rikku "+num(5)+L". Paine "+
            num(6)+L". Payout "+num(3)+(v[4]<10?L".0":L".")+num(4)+L".";
    }
    return {};
}
}
#endif
