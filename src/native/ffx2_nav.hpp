#pragma once
#if FFX2_SUPPORT
namespace ffx {
bool installFfx2Navigation();
// Published during bootstrap before hooks enable. A partial group stays inert.
inline bool ffx2NavigationReady=false;
void pumpFfx2Navigation();
}
#endif
