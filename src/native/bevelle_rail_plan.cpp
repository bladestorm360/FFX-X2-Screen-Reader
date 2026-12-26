// Bevelle rail turn plan: which arrow phase each junction needs per guide
// objective, the per-frame Confirm decision, and the objective handoff from
// the guide thread to the game thread. No game access.
#include "bevelle_rail.hpp"
#include "nonblocking_snapshots.hpp"
#include <atomic>
namespace ffx {
namespace {
// Single writer (guide thread), single reader (game thread).
async::AtomicSnapshot<BevelleRailObjective> published;
bool lowerTarget(unsigned t) {return t==33 || t==34 || t==35 || t==36 || t==16 || t==37;}
// An unguarded junction takes the phase of its first held frame. Confirm is
// held only on the first observed frames of a wanted phase, which lasts 12
// script frames, so the cycler cannot flip under the held input.
constexpr unsigned EdgeFrames=4,PhaseFrames=12;
// The hub press must leave the whole hold inside the hub phase, and must not
// fall in the last frames of the lower junction's phase (fork flip guard 70 ms).
constexpr unsigned HubPressFrames=PhaseFrames-EdgeFrames-1,LowerFreshFrames=PhaseFrames-3;
void age(unsigned& frames) {if(frames<BevelleRailUnseen) ++frames;}
}
int bevelleRailWanted(unsigned worker,unsigned t) {
    const bool lower=lowerTarget(t),upper=t==30 || t==31,dead=t==32,ride=lower || upper || dead;
    switch(worker) {
    // W40 tests a pressed Confirm edge (1c743) to start the circuit.
    case 40: return ride || t==13?1:-1;
    // W41 northbound, guarded g0b==1: phase 1 climbs to the hub.
    case 41: return lower || dead?1:-1;
    // W42 southbound, no guard: g0b 1 climbs to the hub, 0 U-turns north.
    case 42: return lower || dead?1:upper?0:-1;
    // W43 phases are absolute: 1 west to W30, 2 east to W31.
    case 43: return t==30?1:t==31?2:-1;
    // The W44 U-turn is never needed; the circuit restarts at the rail end.
    case 44: return -1;
    // Hub g0e: 0 dead end, 2 lower rail, 3 upper rail.
    case 45: case 46: case 47: return dead?0:lower?2:upper?3:-1;
    case 48: return t==16 || t==37?1:-1;
    case 49: return t==33?1:-1;
    case 50: return t==34 || t==35 || t==36?1:-1;
    default: return -1;
    }
}
unsigned bevelleRailPhaseBinding(unsigned worker) {
    return worker==41 || worker==42?0x0c00000b:worker==43?0x0c00000c:worker==44?0x0c00000d:
        worker>=45 && worker<=47?0x0c00000e:worker==48?0x0c00000f:worker==49?0x0c000010:worker==50?0x0c000011:0;
}
bool bevelleRailGuarded(unsigned worker) {return worker==41 || worker==44 || (worker>=48 && worker<=50);}
bool bevelleRailPrompted(unsigned worker) {return worker==40 || (worker>=45 && worker<=47);}
BevelleRailInput bevelleRailDecide(BevelleRailVisit& v,const BevelleRailFrame& f) {
    if(v.worker!=f.worker || v.objective!=f.objective) {v={};v.worker=f.worker;v.objective=f.objective;v.inputRevision=f.inputRevision;}
    // Physical input during the visit is a manual choice: stop turning here.
    if(f.inputRevision!=v.inputRevision) v.cancelled=true;
    const int previous=v.lastPhase;v.lastPhase=f.phase;
    const int wanted=bevelleRailWanted(f.worker,f.objective);
    // A value already live at region entry has an unknown age.
    if(f.phase!=wanted) v.wantedAge=BevelleRailUnseen;
    else if(previous!=f.phase) v.wantedAge=previous==-1000?BevelleRailUnseen:0;
    else age(v.wantedAge);
    if(f.lowerPhase!=v.lowerLast) {v.lowerAge=v.lowerLast==-1000?BevelleRailUnseen:0;v.lowerLast=f.lowerPhase;}
    else age(v.lowerAge);
    if(v.cancelled || wanted<0 || (f.message && !f.promptOwned) || (bevelleRailPrompted(f.worker) && f.message!=f.promptOwned)) {v.edgeFrames=0;return BevelleRailInput::None;}
    if(f.worker==40) {
        // One pressed edge, then held until the native start flag accepts it.
        // The edge waits for the verified prompt (entry 6, 1c786): entry 5
        // tests the edge only from then on, and an earlier edge is lost
        // (live 2026-12-03 and 2026-12-04).
        if(f.accepted || !f.promptOwned) return BevelleRailInput::None;
        if(v.pressed) {
            if(v.edgeFrames>=EdgeFrames) return BevelleRailInput::None;
            ++v.edgeFrames;return BevelleRailInput::Hold;
        }
        v.edgeFrames=1;v.pressed=true;return BevelleRailInput::Press;
    }
    if(bevelleRailGuarded(f.worker)) {
        // The native guard rejects Confirm in the wrong phase every frame and
        // takes it once the wanted phase arrives, so hold for the whole region.
        // The lower rail accepts only early in the region; the hub press sets
        // the phase found there.
        if(v.pressed) return BevelleRailInput::Hold;
        v.pressed=true;return BevelleRailInput::Press;
    }
    if(f.accepted || f.phase!=wanted) {v.edgeFrames=0;return BevelleRailInput::None;}
    // Unguarded: act only on an observed edge into the wanted phase. A phase
    // already live at region entry may be about to flip; wait for the next one.
    if(!v.edgeFrames) {
        if(f.lowerPhase<0) {if(v.wantedAge) return BevelleRailInput::None;}
        // Hub with a lower-rail turn ahead. The arrow cyclers freeze at the hub
        // press and resume on a fixed ride, so the lower phase on arrival
        // follows its value at the press. The fork's live W48 to W50 ride
        // times (2026-11-18) all need value 1 at the press.
        else if(v.wantedAge>HubPressFrames || f.lowerPhase!=1 || v.lowerAge>LowerFreshFrames) return BevelleRailInput::None;
        v.edgeFrames=1;v.pressed=true;return BevelleRailInput::Press;
    }
    if(v.edgeFrames>=EdgeFrames) return BevelleRailInput::None;
    ++v.edgeFrames;return BevelleRailInput::Hold;
}
const wchar_t* bevelleRailCue(unsigned worker,unsigned objective,unsigned language) {
    const int wanted=bevelleRailWanted(worker,objective);
    if(wanted<0) return nullptr;
    enum Cue {Start,Hub,North,Source,Power,DeadEnd,Lower,Upper,Ascent,Glyph,LowerPower,Count};
    static constexpr const wchar_t* catalog[][Count]={
        {L"\u53f0\u5ea7\u3067\u30ec\u30fc\u30eb\u3092\u9032\u307f\u307e\u3059\u3002", L"\u5408\u6d41\u5730\u70b9\u3078\u66f2\u304c\u308a\u307e\u3059\u3002", L"\u4e0a\u5c64\u30ec\u30fc\u30eb\u3092\u5317\u3078\u5f15\u304d\u8fd4\u3057\u307e\u3059\u3002",
         L"\u30d9\u30d9\u30eb\u306e\u30b9\u30d5\u30a3\u30a2\u306e\u53f0\u3078\u66f2\u304c\u308a\u307e\u3059\u3002", L"\u52d5\u529b\u7528\u306e\u304f\u307c\u307f\u3078\u66f2\u304c\u308a\u307e\u3059\u3002", L"\u4e0b\u5c64\u306e\u884c\u304d\u6b62\u307e\u308a\u306e\u8db3\u5834\u3078\u9032\u307f\u307e\u3059\u3002",
         L"\u4e0b\u5c64\u30ec\u30fc\u30eb\u3078\u9032\u307f\u307e\u3059\u3002", L"\u4e0a\u5c64\u30ec\u30fc\u30eb\u3078\u9032\u307f\u307e\u3059\u3002", L"\u6700\u5f8c\u306e\u4e0a\u308a\u30ec\u30fc\u30eb\u3078\u66f2\u304c\u308a\u307e\u3059\u3002",
         L"\u5c01\u306e\u30b9\u30d5\u30a3\u30a2\u306e\u8db3\u5834\u3078\u66f2\u304c\u308a\u307e\u3059\u3002", L"\u4e0b\u5c64\u306e\u52d5\u529b\u7528\u306e\u304f\u307c\u307f\u304c\u3042\u308b\u8db3\u5834\u3078\u66f2\u304c\u308a\u307e\u3059\u3002"},
        {L"Starting the rail pedestal.", L"Turning toward the hub.", L"Turning back north on the upper rail.",
         L"Turning toward the Bevelle Sphere source.", L"Turning toward the power recess.", L"Choosing the lower dead-end platform.",
         L"Choosing the lower rail.", L"Choosing the upper rail.", L"Turning toward the final ascending rail.",
         L"Turning toward the Glyph Sphere platform.", L"Turning toward the lower rail power recess platform."},
        {L"Mise en route du pi\u00e9destal.", L"Virage vers le carrefour.", L"Demi-tour vers le nord sur le rail sup\u00e9rieur.",
         L"Virage vers le socle de la sph\u00e8re de Bevelle.", L"Virage vers le r\u00e9ceptacle d\u2019alimentation.", L"Direction la plateforme inf\u00e9rieure en impasse.",
         L"Direction le rail inf\u00e9rieur.", L"Direction le rail sup\u00e9rieur.", L"Virage vers la derni\u00e8re mont\u00e9e.",
         L"Virage vers la plateforme de la sph\u00e8re sceau.", L"Virage vers la plateforme du r\u00e9ceptacle inf\u00e9rieur."},
        {L"En marcha el pedestal del ra\u00edl.", L"Giro hacia el cruce central.", L"Vuelta al norte por el ra\u00edl superior.",
         L"Giro hacia el pedestal de la esfera de Bevelle.", L"Giro hacia el hueco de alimentaci\u00f3n.", L"Hacia la plataforma inferior sin salida.",
         L"Hacia el ra\u00edl inferior.", L"Hacia el ra\u00edl superior.", L"Giro hacia el \u00faltimo ra\u00edl ascendente.",
         L"Giro hacia la plataforma de la esfera glifo.", L"Giro hacia la plataforma del hueco de alimentaci\u00f3n inferior."},
        {L"Das Podest f\u00e4hrt los.", L"Abzweig zur zentralen Kreuzung.", L"Auf der oberen Schiene zur\u00fcck nach Norden.",
         L"Abzweig zur Sph\u00e4re von Bevelle.", L"Abzweig zur Energiefassung.", L"Zur unteren Sackgassenplattform.",
         L"Auf die untere Schiene.", L"Auf die obere Schiene.", L"Abzweig zur letzten Auffahrt.",
         L"Abzweig zur Plattform mit der Insignia-Sph\u00e4re.", L"Abzweig zur unteren Plattform mit der Energiefassung."},
        {L"Il piedistallo parte.", L"Svolta verso lo snodo.", L"Inversione verso nord sul binario superiore.",
         L"Svolta verso la sfera di Bevelle.", L"Svolta verso l\u2019incavo di alimentazione.", L"Verso la piattaforma inferiore senza uscita.",
         L"Sul binario inferiore.", L"Sul binario superiore.", L"Svolta verso l\u2019ultima salita.",
         L"Svolta verso la piattaforma della sfera del sigillo.", L"Svolta verso la piattaforma dell\u2019incavo inferiore."},
        {L"\u542f\u52a8\u8f68\u9053\u53f0\u5ea7\u3002", L"\u8f6c\u5411\u4e2d\u592e\u5c94\u8def\u3002", L"\u5728\u4e0a\u5c42\u8f68\u9053\u6389\u5934\u5411\u5317\u3002",
         L"\u8f6c\u5411\u8d1d\u8d1d\u5c14\u6676\u7403\u6240\u5728\u7684\u5e73\u53f0\u3002", L"\u8f6c\u5411\u4f9b\u80fd\u51f9\u69fd\u3002", L"\u524d\u5f80\u4e0b\u5c42\u5c3d\u5934\u7684\u5e73\u53f0\u3002",
         L"\u9a76\u5165\u4e0b\u5c42\u8f68\u9053\u3002", L"\u9a76\u5165\u4e0a\u5c42\u8f68\u9053\u3002", L"\u8f6c\u5411\u6700\u540e\u4e00\u6bb5\u4e0a\u5761\u8f68\u9053\u3002",
         L"\u8f6c\u5411\u5c01\u5370\u6676\u7403\u7684\u5e73\u53f0\u3002", L"\u8f6c\u5411\u4e0b\u5c42\u4f9b\u80fd\u51f9\u69fd\u7684\u5e73\u53f0\u3002"},
        {L"\ub808\uc77c \ubc1b\uce68\ub300\uac00 \ucd9c\ubc1c\ud569\ub2c8\ub2e4.", L"\uc911\uc559 \uad50\ucc28\uc810\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.", L"\uc704\ucabd \ub808\uc77c\uc5d0\uc11c \ubd81\ucabd\uc73c\ub85c \ub418\ub3cc\uc544\uac11\ub2c8\ub2e4.",
         L"\ubca0\ubca8 \uc2a4\ud53c\uc5b4\uac00 \uc788\ub294 \ubc1c\ud310\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.", L"\ub3d9\ub825 \ud648\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.", L"\uc544\ub798\ucabd \ub9c9\ub2e4\ub978 \ubc1c\ud310\uc73c\ub85c \uac11\ub2c8\ub2e4.",
         L"\uc544\ub798\ucabd \ub808\uc77c\uc744 \ud0d1\ub2c8\ub2e4.", L"\uc704\ucabd \ub808\uc77c\uc744 \ud0d1\ub2c8\ub2e4.", L"\ub9c8\uc9c0\ub9c9 \uc624\ub974\ub9c9 \ub808\uc77c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.",
         L"\ubd09\uc778\uc758 \uc2a4\ud53c\uc5b4 \ubc1c\ud310\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4.", L"\uc544\ub798\ucabd \ub3d9\ub825 \ud648 \ubc1c\ud310\uc73c\ub85c \ub3cc\uc544\uac11\ub2c8\ub2e4."},
    };
    const auto& words=catalog[language<8?language:1];
    switch(worker) {
    case 40: return words[Start];
    case 41: case 42: return words[wanted==1?Hub:North];
    case 43: return words[wanted==1?Source:Power];
    case 45: case 46: case 47: return words[wanted==0?DeadEnd:wanted==2?Lower:Upper];
    case 48: return words[Ascent];
    case 49: return words[Glyph];
    case 50: return words[LowerPower];
    default: return nullptr;
    }
}
void publishBevelleRailObjective(const BevelleRailObjective& objective) {published.publish(objective);}
bool readBevelleRailObjective(BevelleRailObjective& out) {return published.tryRead(out);}
bool BevelleRailReceipt::claim(const BevelleRailObjective& latest,unsigned currentEpoch,unsigned input) {
    if(!latest.intent || latest.epoch!=currentEpoch || (latest.epoch==epoch && latest.intent==intent)) return false;
    epoch=latest.epoch;intent=latest.intent;
    // Consume an outdated request even after the player releases the key.
    return latest.objective && latest.input==input;
}
bool bevelleRailDestination(unsigned objective,int node,int pedestal) {
    switch(objective) {
    case 30: return node==17 && pedestal==1;
    case 31: return node==22 && pedestal==3;
    case 32: return node==35 && pedestal==4;
    case 33: return node==53 && pedestal==10;
    case 34: case 35: case 36: return node==58 && pedestal==12;
    case 13: return node==65 || pedestal==16;
    case 16: case 37:
        return (node==64 && (pedestal==14 || pedestal==15)) ||
            (pedestal==16 && node>=64 && node<=69) || (pedestal==17 && node==69);
    default: return false;
    }
}
}
