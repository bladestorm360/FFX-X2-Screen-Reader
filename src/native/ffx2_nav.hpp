#pragma once
#if FFX2_SUPPORT
namespace ffx {
bool installFfx2Navigation();
// Published during bootstrap after the full hook group attaches.
inline bool ffx2NavigationReady=false;
void pumpFfx2Navigation();
}
#endif
