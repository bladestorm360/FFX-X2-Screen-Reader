#pragma once
#if FFX2_SUPPORT
namespace ffx {
void startFfx2(bool& initializedHooks);
// ffx2_menu_reader.cpp: hooks the top-level menu update and the HD Remaster
// home menu, and speaks the focused item. False if no hook was installed.
bool installFfx2TopMenu();
// ffx2_title_reader.cpp: speaks New Game and Load Game on the title screen.
bool installFfx2Title();
}
#endif
