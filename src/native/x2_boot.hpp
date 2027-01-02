#pragma once
#if FFX2_SUPPORT
namespace ffx {
void startFfx2(bool& initializedHooks);
// ffx2_menu_reader.cpp: hooks the top-level menu update and the HD Remaster
// home menu, and speaks the focused item. False if no hook was installed.
bool installFfx2TopMenu();
bool ffx2SystemMenuOpen(); // Native owner. The Escape overlay is shown.
// ffx2_title_reader.cpp: reads the active title row.
bool installFfx2Title();
// ffx2_config_reader.cpp: reads the main-story Config rows and values.
bool installFfx2Config();
// ffx2_shop_reader.cpp: reads shop rows, quantities and limit messages.
bool installFfx2Shop();
// ffx2_items_reader.cpp: reads Items rows, counts and the shared command bar.
bool installFfx2Items();
// ffx2_abilities_reader.cpp: reads the Abilities menu learn and ability panes.
bool installFfx2Abilities();
// ffx2_grid_reader.cpp: reads the Garment Grids and Dresspheres menus.
bool installFfx2Grid();
// ffx2_party_reader.cpp: reads the character selector and Creature ability list.
bool installFfx2Party();
// ffx2_battle_hooks.cpp: guards the main-story battle reader as one group.
bool installFfx2Battle();
namespace ffx2battle {void observeBattleOutcome(unsigned epoch);}
// ffx2_dialogue_reader.cpp: reads field dialogue pages, choices and number entry.
bool installFfx2Dialogue();
void ffx2DialogueFrame(); // Native input owner, once per input update.
bool ffx2TitleAcceptsInput();
bool ffx2NativeMenuAcceptsInput();
bool ffx2ModMenuAvailable();
// F11 repeat: any interactive context once loading ends, including battle and
// field dialogue during a scripted hold. Narrower than F8's settings contexts.
bool ffx2RepeatAvailable();
}
#endif
