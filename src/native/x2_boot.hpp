#pragma once
#if FFX2_SUPPORT
namespace ffx {
void startFfx2(bool& initializedHooks);
// ffx2_menu_reader.cpp: hooks the top-level menu update and the HD Remaster
// home menu, and speaks the focused item. False if no hook was installed.
bool installFfx2TopMenu();
// ffx2_title_reader.cpp: reads the active title row.
bool installFfx2Title();
// ffx2_save_reader.cpp: reads main-story Save/Load rows and popups.
bool installFfx2SaveReader();
bool ffx2TitleAcceptsInput();
bool ffx2NativeMenuAcceptsInput();
bool ffx2ModMenuAvailable();
}
#endif
