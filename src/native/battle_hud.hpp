#pragma once
namespace ffx {
void installBattleHud();
void resetBattleHud();
bool visibleOverdrive(unsigned id,unsigned& percent);
bool visibleBattleVitalPair(unsigned actor,bool mp,int current,int maximum);
}
