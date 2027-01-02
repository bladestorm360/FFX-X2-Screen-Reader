#pragma once
#if FFX2_SUPPORT
// Main-story PInput owner only. Never retain a window, worker or bank
// address in a speech packet. See Docs/ffx2-minigames.md.
#include "ffx2_story.hpp"
#include "profile.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace ffx::activity {
enum class Mode {None,Dig,Sand,Rescue,Chase,Machina,Gauntlet,Tower,Tickets,Balloons,
    Ranch,Real,Cactuar,Coin,Board,Bet,Win,Double,Stake,Monkey,Run,Tally,Gull,Slots,Reels};
enum class Trait {None,Quota,Gil,Haul,Item,Coin,RareItem,RareCoin,CountEcho,MultEcho,
    GainGil,LoseGil,GainCoin,LoseCoin};
struct Focus {
    enum Kind {None,Entry,Border,Empty} kind=None;
    unsigned number=0,amount=0,stock=0,price=0;
    Trait trait=Trait::None;
};
struct Frame {
    Mode mode=Mode::None;
    unsigned seconds=0;
    bool fraction=false;
    std::array<unsigned,11> value{};
    Focus coin{};
};
inline const story::Binding* binding(unsigned room) {
    static constexpr story::Binding rooms[]={
#include "ffx2_optional_rooms.inc"
    };
    for(const auto& row:rooms) if(room==row.room) return &row;
    return nullptr;
}
using PageAt=uintptr_t(*)(unsigned);
struct Page {
    uintptr_t address;
    bool pair(unsigned offset,unsigned marker) const {
        return address && address<=UINTPTR_MAX-256 && read<uint16_t>(address+offset)==marker;
    }
    bool token(unsigned offset,unsigned index) const {return pair(offset,0x3012+index*256);}
    bool end(unsigned length) const {
        return address && address<=UINTPTR_MAX-256 && !read<uint8_t>(address+length,1);
    }
    bool field() const {return pair(0,0x3009) && read<uint8_t>(address+2)==3;}
};
// Only the specific numeric setters for a matching US page qualify.
struct Values {
    uintptr_t base;
    explicit Values(unsigned slot):base(read<uintptr_t>((address(0)+ffx2Rva(Ffx2Only::ValueRecords))+slot*4)) {}
    unsigned number(unsigned index,unsigned type,bool initialChain=false) const {
        if(!base || base>UINTPTR_MAX-256 || index>=16) return ~0u;
        const auto p=base+16*index;
        unsigned value;
        if(read<uint8_t>(p+1)!=type || !copy(p+4,&value,sizeof value)) return ~0u;
        // The duel's initial CALL 009E publishes (chain - 1) before its first hit.
        return initialChain && value==~0u?0:value;
    }
};
inline bool clock(const Values& records,unsigned index,Frame& out) {
    const auto tenth=records.number(index,0x2b),second=records.number(index+1,0x2c);
    if(tenth>9 || second>60 || records.number(index+2,0x2c)!=0 || (second==60 && tenth)) return false;
    out.seconds=second;out.fraction=tenth!=0;
    return true;
}
inline bool digging(Page panel,Frame& out) {
    const unsigned p=panel.pair(0,0x0903) && panel.pair(2,0x0a30)?2:0;
    if((!p && !panel.pair(0,0x0a03)) || !panel.pair(2+p,0x6388) ||
       !panel.token(8+p,2) || !panel.token(11+p,1) || !panel.token(14+p,0) ||
       !panel.pair(16+p,0x410a) || !panel.end(18+p)) return false;
    out.mode=Mode::Dig;
    return clock(Values(2),0,out);
}
inline bool road(unsigned room,PageAt page,Frame& out) {
    const Page units{page(7)};
    if(room!=39 && room!=284 && units.field() && units.token(33,0) && units.token(65,1) && units.end(67)) {
        const Values records(7);
        out.mode=Mode::Machina;out.value={records.number(0,0x2c),records.number(1,0x2c)};
        return out.value[0]<=99 && out.value[1]<=99;
    }
    const bool sand=room==284,chase=room==41;
    const Page timer{page(sand || chase?3:5)};
    if(sand) {
        if(!timer.pair(0,0x0903) || !timer.pair(2,0x0a30) || !timer.pair(5,0xe212) ||
           !timer.pair(7,0x410a) || !timer.end(9)) return false;
    } else if(!timer.field() || !timer.pair(chase?33:19,chase?0xe112:0xe212) || !timer.end(chase?35:21)) return false;
    struct Clock {unsigned seconds,frames,mode;} now;
    if(!copy((address(0)+ffx2Rva(Ffx2Only::FieldSave))+0x12c,&now,sizeof now) || now.mode!=6 ||
       now.seconds>(sand?60u:chase?4u:150u) || now.frames>=90) return false;
    out.mode=sand?Mode::Sand:chase?Mode::Chase:Mode::Rescue;
    out.seconds=now.seconds;out.fraction=now.frames!=0;
    return true;
}
inline bool gauntlet(const story::Script& script,Frame& out) {
    struct Indices {unsigned time,hp,flags;};
    static constexpr Indices indices[]={{27,30,33},{3,6,8},{4,7,9},{3,6,8},{15,18,21},{7,10,12},{39,43,45},{6,8,11}};
    const auto row=indices[script.id.room==136?7:script.id.room-120];
    uint8_t flags;
    if(!script.progress(row.flags,0x192,2,0,flags) || (flags&0x18)!=0x10 ||
       !script.descriptor(row.time,0x50000180) || !script.descriptor(row.time+1,0x20000184) ||
       !script.descriptor(row.hp,0x3000018a) || !script.descriptor(row.hp+1,0x3000018c)) return false;
    const auto bank=read<uintptr_t>((address(0)+ffx2Rva(Ffx2Only::FieldController))+0x2c);
    if(!bank || bank>UINTPTR_MAX-0x194) return false;
    const auto ticks=read<unsigned>(bank+0x180,~0u);
    const unsigned score=read<uint16_t>(bank+0x184,0xffff),hp=read<uint16_t>(bank+0x18a,0xffff),
                   ammo=read<uint16_t>(bank+0x18c,0xffff);
    if(ticks>21600 || score>9999 || hp>9999 || ammo>9999) return false;
    out.mode=Mode::Gauntlet;out.seconds=ticks/30;out.fraction=ticks%30!=0;
    out.value={hp,ammo,score};
    return true;
}
inline bool tower(unsigned room,PageAt page,Frame& out,unsigned& slots) {
    for(unsigned id:{4u,7u}) {
        const Page panel{page(id)};
        if(!panel.field() || !panel.token(13,0) || !panel.token(24,1) || !panel.token(36,2) || !panel.end(38)) continue;
        const Values records(id);
        out.value={records.number(0,1),records.number(1,0x2f),records.number(2,0x2b)};
        const auto number=out.value[0];
        if(!number || number>10 || (number<=5)!=(room==96) || out.value[1]>99 || out.value[2]>9) return false;
        out.mode=Mode::Tower;slots=1u<<id;
        return true;
    }
    return false;
}
inline bool duel(unsigned room,PageAt page,Frame& out) {
    static constexpr unsigned lengths[]={21,21,20,21,27,20,18,25,21};
    const auto n=lengths[room-297];
    const Page legend{page(3)},hp{page(6)},score{page(7)};
    if(!legend.pair(23,0x350b) || !legend.pair(54,0x330b) || !legend.token(91,0) || !legend.end(95) ||
       !hp.pair(n-10,0x5f57) || !hp.token(n-4,0) || !hp.end(n) ||
       !score.field() || !score.token(14,0) || !score.token(30,1) || !score.end(34)) return false;
    const Values ammo(3),points(7);
    auto count=ammo.number(0,0x2b);
    if(count==~0u) count=ammo.number(0,0x2c);
    out.mode=Mode::Cactuar;
    out.value={Values(6).number(0,0x2b),count,points.number(0,0x2b),points.number(1,0x2b,true)};
    return out.value[0]<=999 && count<=999 && out.value[2]<=99999999 && out.value[3]<=9999;
}
inline bool coinList(PageAt page,Frame& out) {
    const Page prompt{page(0)},row{page(2)};
    if(!prompt.field() || !prompt.token(63,0) || !prompt.end(67) || !row.field() ||
       !row.token(42,2) || !row.token(48,0) || !row.token(54,1) || !row.end(56)) return false;
    const Values records(2);
    out.mode=Mode::Coin;
    out.value={records.number(2,0x2b),records.number(0,0x2c),records.number(1,0x2e),Values(0).number(0,0x2b)};
    return out.value[0]>=1 && out.value[0]<=9 && out.value[1]<=999 && out.value[2]<=99999 && out.value[3]<=4;
}
inline bool coinFocus(Page panel,Focus& coin) {
    if(!panel.field()) return false;
    if(panel.pair(6,0x7e5d) && panel.end(18)) {coin.kind=Focus::Empty;return true;}
    const Values records(5);
    coin.number=records.number(0,0x2b);
    if(!coin.number || coin.number>9) return false;
    if(panel.pair(6,0x7d54) && panel.token(23,0) && panel.token(33,1) && panel.token(47,2)) {
        coin.kind=Focus::Entry;
        coin.price=records.number(1,0x2b);coin.stock=records.number(2,0x2b);
        if(coin.price>99999 || coin.stock>999) return false;
        if(panel.pair(67,0x4747)) return panel.pair(77,0x410a) && panel.end(79);
        if(panel.pair(67,0x8460) && panel.end(78)) {
            const unsigned glyph=read<uint8_t>(panel.address+75);
            if(glyph!=0x30 && (glyph<0x32 || glyph>0x35)) return false;
            coin.trait=Trait::Quota;coin.amount=glyph-0x30;
        } else if(panel.pair(67,0x7856) && panel.end(76)) coin.trait=Trait::Gil;
        else if(panel.pair(67,0x7e52) && panel.end(82)) coin.trait=Trait::Haul;
        else if(panel.pair(67,0x4852) && panel.end(83)) coin.trait=Trait::CountEcho;
        else if(panel.pair(67,0x845c) && panel.end(79)) coin.trait=Trait::MultEcho;
        else if(panel.pair(67,0x8358) && panel.end(73)) coin.trait=Trait::Item;
        else if(panel.pair(67,0x7e52) && panel.end(73)) coin.trait=Trait::Coin;
        else if(panel.pair(67,0x7061) && panel.end(78)) {
            if(panel.pair(72,0x8358)) coin.trait=Trait::RareItem;
            else if(panel.pair(72,0x7e52)) coin.trait=Trait::RareCoin;
            else return false;
        } else return false;
        return true;
    }
    if(!panel.pair(6,0x7e51) || !panel.token(24,0)) return false;
    coin.kind=Focus::Border;
    if(panel.token(36,1)) {
        coin.amount=records.number(1,0x2b);
        const auto sign=read<uint8_t>(panel.address+35);
        if((sign!=0x45 && sign!=0x47) || coin.amount>99999) return false;
        if(panel.pair(39,0x7876) && panel.end(43)) coin.trait=sign==0x45?Trait::GainGil:Trait::LoseGil;
        else if(panel.pair(39,0x7e72) && panel.end(47)) coin.trait=sign==0x45?Trait::GainCoin:Trait::LoseCoin;
        else return false;
    } else if(panel.pair(35,0x4747) && panel.end(46)) coin.trait=Trait::None;
    else if(panel.pair(35,0x8358) && panel.end(40)) coin.trait=Trait::Item;
    else if(panel.pair(35,0x7e52) && panel.end(40)) coin.trait=Trait::Coin;
    else if(panel.pair(40,0x8358) && panel.end(45)) coin.trait=Trait::RareItem;
    else if(panel.pair(40,0x7e52) && panel.end(45)) coin.trait=Trait::RareCoin;
    else return false;
    return true;
}
inline bool board(const story::Script& script,PageAt page,Frame& out) {
    const Page hud{page(3)},help{page(0)};
    if(!hud.field() || !hud.token(9,0) || !hud.token(12,1) || !hud.token(23,13) || !hud.token(26,12) ||
       !hud.token(29,11) || !hud.token(41,2) || !hud.token(44,4) ||
       !help.field() || !help.token(5,0) || !help.token(16,1) || !help.token(23,2) ||
       !help.token(26,3) || !help.end(31)) return false;
    const Values status(3),sums(0);
    // Worker 20 writes record zero after opening the help window.
    // Accept its initial state only while the entry phase and ATEL sum agree.
    const auto entry=script.byte(224,6),sum=script.word(262,0x4c);
    const auto core=script.word(277,0x8c),next=sums.number(1,0x2b);
    if(entry>1 || (entry?sum!=0:(!sum || sum!=sums.number(0,0x2b))) ||
       !core || core>9 || sum>144 || !next || next>153 || next<sum || next-sum>core || next%core ||
       sums.number(2,0x2b)!=next+core || sums.number(3,0x2b)!=next+2*core ||
       !clock(status,11,out) || !coinFocus({page(5)},out.coin)) return false;
    const bool count=hud.token(62,5) && hud.token(68,6);
    const bool mult=count?(hud.token(86,7) && hud.token(92,8)):(hud.token(65,7) && hud.token(71,8));
    if(!hud.end(count && mult?96:count || mult?75:53)) return false;
    out.mode=Mode::Board;
    out.value={core,sum,next,status.number(0,0x2b),status.number(1,0x2b),status.number(2,0x2b),status.number(4,0x2b)};
    const auto& v=out.value;
    // Zero is a valid echo number. Reserve zero in the snapshot for an absent row.
    for(unsigned i=5;i<=8;++i) if(i<7?count:mult) {
        const auto n=status.number(i,0x2b);
        if(n>9999) return false;
        out.value[i+2]=n+1;
    }
    return v[3] && v[3]<=v[4] && v[4]<=99 && v[5]<=9999 && v[6] && v[6]<=9999;
}
inline bool wagers(Page panel,Frame& out) {
    if(!panel.field()) return false;
    const Values records(3);
    const bool win=panel.token(22,0) && panel.token(54,1) && panel.token(80,2) && panel.token(104,3) &&
        panel.token(121,4) && panel.end(167);
    const bool both=panel.token(26,0) && panel.token(31,1) && panel.token(63,2) && panel.token(89,3) &&
        panel.token(113,4) && panel.token(130,5) && panel.end(175);
    if(!win && !both && !(panel.token(32,0) && panel.token(58,1) && panel.token(82,2) &&
       panel.token(102,3) && panel.token(111,4) && panel.end(157))) return false;
    const unsigned first=win?1:both?2:0;
    out.mode=win?Mode::Win:both?Mode::Double:Mode::Stake;
    out.value={records.number(first,0x2b),records.number(first+1,1),records.number(first+2,1),
               records.number(both?5:4,0x2d),first?records.number(0,1):records.number(3,1),both?records.number(1,1):0};
    const auto& v=out.value;
    return v[0]<=v[2] && v[2]<=9999 && v[1]<=9999 && v[3]==v[0]*v[1] &&
           (first?v[4]>=1 && v[4]<=5:v[4]<=99999999) && (!both || (v[5]>=1 && v[5]<=5 && v[5]!=v[4]));
}
// Sky Slots reels are field actors: three rows of nine fiends (models
// 4124-4130) fly past a column cursor (model 20567). Rows stop top to bottom,
// and a stopped fiend has speed 0 at +0x154 (live 2026-12-26). value[0..2]
// holds the model in the cursor column per row, top first, or 0 while that
// row still moves.
inline bool reels(Frame& out) {
    const auto base=address(0);
    const auto actors=read<uintptr_t>(base+ffx2Rva(Ffx2Only::FieldActors));
    const auto count=read<unsigned>(base+ffx2Rva(Ffx2Only::FieldActorCount));
    if(!actors || !count || count>Ffx2ActorLimit) return false;
    struct Fiend {float x,y;unsigned model;bool moving;};
    std::array<Fiend,27> fiends;
    unsigned found=0;
    float column=NAN;
    for(unsigned i=0;i<count;++i) {
        const auto actor=actors+i*Ffx2ActorStride;
        const auto model=read<uint16_t>(actor);
        if(!read<uint8_t>(actor+2) || (model!=20567 && (model<4124 || model>4130))) continue;
        float pos[2],speed;
        if(!copy(actor+0xc,pos,sizeof pos) || !copy(actor+0x154,&speed,sizeof speed) ||
           !std::isfinite(pos[0]) || !std::isfinite(pos[1]) || !std::isfinite(speed)) return false;
        if(model==20567) column=pos[0];
        else if(found<fiends.size()) fiends[found++]={pos[0],pos[1],model,speed!=0};
        else return false;
    }
    if(found!=fiends.size() || !std::isfinite(column)) return false;
    struct Row {float y=NAN,gap=INFINITY;unsigned model=0,size=0;bool moving=false;};
    std::array<Row,3> rows{};
    for(unsigned i=0;i<found;++i) {
        const auto& f=fiends[i];
        unsigned r=0;
        while(r<rows.size() && rows[r].size && std::fabs(rows[r].y-f.y)>=1) ++r;
        if(r==rows.size()) return false;
        auto& row=rows[r];
        if(!row.size) row.y=f.y;
        ++row.size;row.moving|=f.moving;
        if(std::fabs(f.x-column)<row.gap) {row.gap=std::fabs(f.x-column);row.model=f.model;}
    }
    std::sort(rows.begin(),rows.end(),[](const Row& a,const Row& b){return a.y<b.y;});
    out.mode=Mode::Reels;
    for(unsigned r=0;r<rows.size();++r) {
        if(rows[r].size!=9) return false;
        out.value[r]=rows[r].moving?0:rows[r].model;
    }
    return true;
}
inline bool calm(PageAt page,Frame& out,unsigned& slots) {
    const Page status{page(4)},stage{page(3)},weight{page(1)},bet{page(2)},tally{page(5)};
    if(status.field() && status.token(19,0) && status.end(21)) {
        out.mode=Mode::Run;out.seconds=Values(4).number(0,0x2e);slots=1<<4;
        return out.seconds<=9999;
    }
    if(status.field() && status.token(9,0) && status.token(20,1) && status.end(22) &&
       stage.field() && stage.token(9,0) && stage.token(12,1) && stage.token(19,2) && stage.end(33)) {
        const Values level(3),score(4);
        out.mode=Mode::Gull;slots=(1<<3)|(1<<4);
        out.value={level.number(0,1),level.number(1,1),level.number(2,1),score.number(0,0x2c),score.number(1,0x2c)};
        for(auto n:out.value) if(n>999) return false;
        return true;
    }
    if(weight.field() && weight.token(23,0) && weight.token(43,1) && weight.token(61,2) &&
       weight.token(75,5) && weight.token(91,3) &&
       ((weight.token(95,4) && weight.token(109,6) && weight.end(111)) ||
        (weight.token(94,4) && weight.token(108,6) && weight.end(110)))) {
        const Values v(1);
        out.mode=Mode::Monkey;slots=1<<1;
        out.value={v.number(0,1),v.number(1,0x2d),v.number(2,0x2d),v.number(3,0x2d),
                   v.number(4,0x2b),v.number(5,1),v.number(6,1)};
        for(auto n:out.value) if(n>9999) return false;
        return out.value[0]>0 && out.value[4]<100;
    }
    if(tally.field() && tally.token(25,0) && tally.end(32)) {
        // Reptile Run shows the tally behind its wager panel.
        if(wagers(stage,out)) {slots=1<<5;return true;}
        out.mode=Mode::Tally;out.value[0]=Values(5).number(0,0x2e);slots=1<<5;
        return out.value[0]<=999999;
    }
    // Field speech retains the original wager instructions and bindings.
    if(bet.field() && bet.token(10,0) && bet.token(42,1) && bet.pair(159,0x350b) && bet.end(173)) {
        const Values credits(2);
        out.mode=Mode::Bet;out.value={credits.number(0,0x31),credits.number(1,0x31)};
        return out.value[0]<=1000 && out.value[1]<=99999999;
    }
    // Sky Slots ticket purchase (nagi0000 page 236): tickets, cost, credits left.
    if(bet.field() && bet.token(18,0) && bet.token(41,1) && bet.token(75,2) && bet.end(77)) {
        const Values tickets(2);
        Frame spin;
        // The panel returns in the frame the bottom row stops; keep that row.
        const bool stopped=reels(spin);
        out.mode=Mode::Slots;out.value={tickets.number(0,0x2d),tickets.number(1,0x2d),tickets.number(2,0x30),
            stopped?spin.value[0]:0,stopped?spin.value[1]:0,stopped?spin.value[2]:0};
        return out.value[0]<=99 && out.value[1]<=99999 && out.value[2]<=99999999;
    }
    return reels(out) || wagers(stage,out);
}
inline bool capture(const story::Script& script,PageAt page,Frame& out,unsigned& slots) {
    const unsigned room=script.id.room;
    if((room>=120 && room<=126) || room==136) return gauntlet(script,out);
    if(room>=233 && room<=240) {slots=1<<2;return digging({page(2)},out);}
    if(room>=297 && room<=305) {
        slots=(1<<6)|(1<<7); // Leave bound action names in the field legend.
        return duel(room,page,out);
    }
    switch(room) {
    case 37:case 38:case 39:case 41:case 284:
        if(!road(room,page,out)) return false;
        slots=1u<<(out.mode==Mode::Machina?7:out.mode==Mode::Rescue?5:3);
        return true;
    case 96:case 98:return tower(room,page,out,slots);
    case 100:return calm(page,out,slots);
    case 188:slots=1<<2;return coinList(page,out);
    case 189:slots=1|(1<<3)|(1<<5);return board(script,page,out);
    case 57:case 58:case 60:case 69: {
        const unsigned id=room==60?3:2;
        const Page panel{page(id)};
        if(!panel.field() || !panel.token(31,0) || !panel.token(40,1) || !panel.token(44,2) || !panel.end(46)) return false;
        const Values records(id);
        out.mode=Mode::Tickets;slots=1u<<id;
        out.value={records.number(0,0x2c),records.number(1,0x2c),records.number(2,0x2f)};
        return out.value[0]<=10 && out.value[1]<=out.value[0] && out.value[2]<=999999;
    }
    case 167:case 212: {
        const unsigned id=room==167?1:2;
        const Page panel{page(id)};
        const unsigned length=room==167?25:panel.token(21,0)?23:28;
        if(!panel.field() || !panel.token(length-2,0) || !panel.end(length)) return false;
        out.mode=room==167?Mode::Balloons:length==23?Mode::Ranch:Mode::Real;
        slots=1u<<id;out.value[0]=Values(id).number(0,room==167?0x2c:1);
        return out.value[0]<=(room==167?10u:5u);
    }
    default:return false;
    }
}
}
#endif
