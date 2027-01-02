#pragma once
#include "runtime.hpp"
#include <stdexcept>
#include <map>

namespace ffx {
#ifndef FFX2_SUPPORT
#define FFX2_SUPPORT 0
#endif
enum class NativeProfile { Reference, Installed, MovieCaptions
#if FFX2_SUPPORT
    , Ffx2
#endif
};
#if FFX2_SUPPORT
inline bool ffx2Executable(const wchar_t* path) {
    const auto leaf=wcsrchr(path,L'\\');
    return _wcsicmp(leaf?leaf+1:path,L"FFX-2.exe")==0;
}
bool matchesFfx2Profile(const wchar_t* path,const std::string& digest);
enum class Ffx2Mode { Unknown, Story, LastMission };
Ffx2Mode ffx2Mode();
// FFX-2-only addresses for the title and menu readers, found by call-graph and
// data-flow reading of the verified FFX-2.exe.
enum class Ffx2Only : unsigned {
    MagicDispatch, // native magic overlay dispatch; title update is table slot +0x10
    MagicDispatchTable,
    MagicDispatchPhase,
    TopMenuUpdate, // top-level menu module update (module VA 0xd62e20, slot 0)
    EscHelp, EscVisibility, EscMovie, EscHome, EscAlternateHome,
    TopMenuCursor, // dword cursor index into the item array
    TopMenuItems,  // 12 entries of 8 bytes: dword menu id, word available, word needs member
    TopMenuCount,  // dword number of items in the array
    HelpText,      // pointer to the help line the menu shows (setter 0x365a50)
    Charset,       // pointer to the loaded ffx2sjistbl_us.bin (loader 0x111120)
    StoryMode,     // dword read by 0x392ee0; zero in the main story
    LastMissionFlag, // byte set once at startup: 1 for Last Mission, else 0
    FieldController, ControlledActor, BattlePhase,
    ConfigInput,     // Config input phase, installed at [obj+0xc] by 0x388a30
    ConfigCursor,    // dword Config row cursor 0..8 (stores 0x388d40, 0x388d97)
    ConfigTable,     // pointer to the active record pointer table (set at 0x3889fd)
    ConfigCount,     // byte row count, nine in the main story (0x388a07)
    ConfigMainTable, // main-story table of nine setting record pointers
    MenuTextSpaces,  // 12-byte text spaces: byte busy +0, table +8 (0x21d7c0)
    // Shop module, slot 9 (dispatcher 0x365280, flag 0x20000).
    ShopBuyInput, ShopSellInput, // list wrappers; first mov loads the parent bar
    ShopBuyAmountInput, ShopSellAmountInput, // quantity owners: phase 3, word +0x4c, price +0x64
    MessageWindow,   // shared message constructor; arg 0 is the encoded text
    ShopLimitReturn, // its one shop caller: capacity and insufficient-gil text 0x10dc/0x10dd
    ShopBuyList, ShopSellList, ShopBuyAmount, ShopSellAmount, // active window pointers
    ShopStockTable,  // pointer to the ranged stock table; ids at record +2 (0x383cc0)
    ShopStockKey,    // dword stock record id for this shop
    CommandBar,      // primary command bar window (Buy/Sell/Done), published by 0x38a6a0
    SubBar,          // Sell items/accessories sub-bar window, published by 0x38b390
    KernelItemText, KernelAccessoryText, // pointers to the loaded item and accessory tables
    ItemRows, AccessoryRows,     // 256 four-byte rows: word id, byte stock shown, byte drawn
    ItemCounts, AccessoryCounts, // two bytes per low-byte id: owned, equipped (accessories)
    GilMultiplier,   // dword buy price percent (0x383be0)
    // Items menu.
    ItemsInput,      // Items window input phase, installed at [win+0xc] by 0x37de37
    BarInput,        // shared command bar input (Items Use/Sort/Key Items, shop bars), ctor 0x38b430
    ItemsWindow, KeyItemWindow, // pointers to the active Items and Key Items windows
    AccessoryCount,  // dword populated accessory rows (0x37d5aa)
    FieldAbilityRows, KeyItemRows, // 256 four-byte rows: word id, byte unused, byte MP cost or owned flag
    KernelAbilityText, KernelKeyItemText, // pointers to the loaded ability (0x21dfc0) and key item tables
    // Item target window (creator 0x37fea0): input, window pointer, slot count
    // (0x362d30), all-targets byte, usable-character mask, L/R all toggle.
    ItemTargetInput, ItemTargetWindow, ItemTargetCount, ItemTargetAll, ItemTargetMask, ItemTargetAllToggle,
    // Abilities menu.
    DressphereListInput,  // learn pane input phase (0x378d17)
    DressphereListWindow, // pointer to the learn pane window (stored 0x376a07)
    DressphereRows,       // 16-byte rows in 17-row character blocks, first row of block 0
    AbilityCharacter,     // signed byte character index for the learn pane
    CharacterBlocks,      // byte block number per character, stride 2
    AbilityListInput,     // ability pane input phase (0x378c84)
    AbilityListWindow,    // pointer to the ability pane window (stored 0x376b34)
    AbilityRows,          // 16-byte rows: byte shown +0, dword id +4
    KernelDressphereText, KernelAutoAbilityText, // pointers to the loaded dressphere (0x21de90) and auto-ability tables
    // Garment Grids and Dresspheres menus: panels built by 0x1e5470.
    GridListSelect,   // Garment Grids dressphere list selection callback (panel +0x3c, 0x1f2e6e)
    GridListPanel,    // that list's panel: signed cursor +8, kind +0xe, count +0x1e
    GarmentGridChooserPanel, GarmentGridChooserCallback, GarmentGridChooserIds, // grid chooser (0x1f2b50), byte ids (0x1eb2d0)
    AbilityDressphereChooserCallback, // Abilities dressphere chooser on GridListPanel (0x75a8a0)
    DressphereMenuSelect, // Dresspheres menu selection callback (panel +0x3c, 0x75e5c6)
    DressphereMenuPanel,  // that menu's parent panel
    PanelIds,         // sorted byte dressphere ids both panels index (getter 0x1ea7a0)
    PanelIdCount,     // dword number of ids in that list
    DressphereTextRemap, // words per dressphere id and character class (0x21de90)
    MenuCharacter,    // dword character the menu shows (default of 0x1e5920)
    PanelUpdate,      // per-panel update (0x1f0d06): activation call to +0x3c, then input 0x1ee590
    GridNodePanel,    // Garment Grids node panel: node cursor +8, grid +0xe, type 2, 32 nodes
    GridNodes,        // pointer to node bytes, 32 per grid (getter 0x1eb9e0)
    GridResources, KernelGridText, // layout resources (0x1ecc70) and grid text (0x21df60)
    // Equip (module 7, 0x37625e): four panels named by panel + selection callback.
    EquipPanel, EquipSelect,          // slots: 7 rows, headings 0/2/4 (0x75b87c, 0x75b92a)
    EquipGridPanel, EquipGridSelect,  // grid picker, ids as the Garment Grid chooser (0x75af05)
    EquipDressPanel, EquipDressSelect,// dressphere picker over the current grid's nodes (0x75c4bf)
    EquipAccessoryPanel, EquipAccessorySelect, // accessory picker, Remove last (0x1e52ed)
    EquipGrid, EquipDress, EquipAccessories, // equipped grid, dressphere and two accessories (0x75b92a)
    EquipAccessoryIds, CurrentGrid,   // sorted accessory byte ids (0x75c5b7) and current grid (0x75c4bf)
    // Garment Grid questions: Yes/No panels with draw callback +0x30 and
    // confirmation callback +0x34 (0x1f2f63); signed cursor +8, 0 Yes, 1 No.
    GridQuestionPanel, GridQuestionDraw, GridQuestionConfirm,       // rearrange question (0x1f348e)
    GridLayoutQuestionPanel, GridLayoutQuestionDraw, GridLayoutQuestionConfirm, // layout warning, text 0x108e
    GridEditMode, GridNodeEditConfirm, // editor mode and node panel confirm callback
    GridUserFlags,    // dword per party slot using the selected grid (0x1f3420)
    // Notices with an OK confirmation, same callback layout: grid modified
    // (0x1f2f90; text 0x108e plus the number of flagged slots) and the
    // dressphere and Garment Grid choice titles (0x75bd24; text 0x106e, 0x106f).
    GridModifiedPanel, GridModifiedDraw, GridModifiedConfirm,
    GridModifiedFlags, // dword per party slot whose grid was modified (0x1f2490)
    ChooseDressPanel, ChooseDressDraw, ChooseDressConfirm,
    ChooseGridPanel, ChooseGridDraw, ChooseGridConfirm,
    PartySlotCount, PartySlots, // party getter 0x362ca0: count, record pointers (character byte +0)
    NameTableIndex,   // dword selecting the character name table (0x20c470)
    NameTables,       // name table pointers indexed by (NameTableIndex - 1) / 2
    CharacterNames,   // default character name records, 40 bytes each
    // Character selector (ctor 0x388190): mode +0x84 0 Party Members,
    // 1 Equip, 2 Abilities, 3 Creature; roster rows at +0x60, party at +0x64.
    CharacterSelectInput, CharacterSelectWindow, CharacterRosterCount, CharacterRoster,
    PartyCursorCount, // party-side movement range (0x362d10)
    PlayerStatus,     // 23 player records of 0x80 bytes (0x20cc10)
    PlayerGrowth,     // level growth table (0x21df80)
    // Creature menu: selection, status panel with draw 0x36e260,
    // input 0x36ce10, learned slots (0xe38-byte records, 0x36f860) and lists.
    CreatureSelection, CreatureStatusWindow, CreatureStatusDraw, CreatureStatusInput, CreatureLearned,
    CreatureCommands, CreatureCommandCount, CreatureAutoAbilities, CreatureAutoCount,
    // Equip status panel draw callbacks and its command/auto-ability lists.
    StatusDraw, StatusCommandDraw, StatusAutoDraw, StatusAbilityLists,
    // Main-story battle owners and their copied text, HUD and results data.
    ValueRecords, IconDevice, BindingLayout,
    InputConfig, KeyNames, PadNames,
    BattleGridTitle, BattleGridTick, BattleGridActive,
    BattleGridPhase, BattleGridCharacter, BattleGridDress,
    BattleGridPanel, BattleGridSpecial, BattleGridOverride,
    BattleCommandCheck, BattleFreeCost, BattleCommandOpen,
    BattleCommandHelp, BattleTargetInit, BattleTargetInput,
    BattleActor, BattleTargetMask, BattleCharacters,
    BattleHudFrame, BattleHudRow, BattleHudGauge,
    BattleHudRows, BattleMessageTick, ScanPanel,
    ScanVisible, BattleLabels, BattleLabelsBusy,
    ScanClasses, BattleMessageQueue, BattlePopup,
    BattleDeath, BattleStart, BattleOutcome,
    BattleResultsOpen, BattleResultsUpdate, BattleResultsState,
    ResultMemberCount, ResultLevelMarkers, ResultPromptVisible,
    ResultPrompt, BattleRewards, BattleItemIds,
    BattleItemCounts, BattleReservedItem, BattleEnqueue,
    BattleReadyQueue, BattleApplyResult, BattleRefreshStatus,
    BattleCommitDress, BattleGrantAp,
    KernelMonsterCommandText, // creature commands 4xxx
    // Field dialogue windows. See ffx2_dialogue_reader.cpp.
    FieldTextWindows, // eight window pointers; cursor state is inside each window
    FieldTextSet,     // sets +0xf0/+0xf4, unlike FFX's +0x90/+0x94
    FieldTextOpen,    // begins a new active window lifetime
    FieldTextPage,    // selected page preparation callback (+0x128)
    FieldTextChoice,  // ordinary choice callback (+0x130); numeric input is separate
    FieldNumberInput, // numeric entry callback (+0x130 when +0x147 is 2, set at 0x39bc63)
    TextBanks,        // pointer to language 0 text bank pointers (getter 0x399fd0)
    FieldSave,        // field save block: room word at +0, play time at +0x12c/+0x130
    ButtonText,       // pointer to token 12 button text offsets (set at 0x3951ac)
    FieldTimeMode,    // signed mode byte for global field time (0xd9f315)
    FieldTimeSpeedFlag, // speed override enabled byte (0x9eaf7d)
    FieldTimeSpeedIndex, // selected speed index (0x9eaf74)
    FieldTimeSpeeds,  // three speed multipliers (0x942280)
    // Main-story field capture, ChMap geometry, native pad and Celsius sprite.
    FieldShowSprite, FieldGil, FieldCamera,
    FieldGraphics, FieldApplySprite, FieldSetMessage, MissionTravelReturn, MissionBridgeReturn,
    FieldEffect, FieldEffectFlags,
    LmTables, LmDungeon, LmFloorWrite, LmArgument, LmNodeHead, LmBattle, LmLevel, LmHpWrite, LmExp, LmTerrainCheck, LmPadHeld,
    LmObjectText, LmLookup, LmMessage, LmPopup, LmPopupShown, LmResult,
    FieldPadSample, DisableFieldControl, FieldAxes, FieldButtons, FieldAngleOverride, FieldAngleOffset,
    FieldLanguageFlags, FieldMovement, FieldActors, FieldActorCount,
    FloorRoot, FloorTriangles, FloorCount, FloorVertices, FloorScale, CollisionGroups,
};
struct Ffx2OnlyRva { Ffx2Only name; unsigned rva; };
inline constexpr Ffx2OnlyRva ffx2OnlyAddresses[] = {
    {Ffx2Only::MagicDispatch, 0x2214e0},
    {Ffx2Only::MagicDispatchTable, 0xa11f58},
    {Ffx2Only::MagicDispatchPhase, 0xa11f5c},
    {Ffx2Only::TopMenuUpdate, 0x373170},
    {Ffx2Only::EscHelp, 0x0a5270},
    {Ffx2Only::EscVisibility, 0x52aa00},
    {Ffx2Only::EscMovie, 0x9d10d0},
    {Ffx2Only::EscHome, 0x92a408},
    {Ffx2Only::EscAlternateHome, 0x92a520},
    {Ffx2Only::TopMenuCursor, 0x12bef0c},
    {Ffx2Only::TopMenuItems, 0x12befe0},
    {Ffx2Only::TopMenuCount, 0x12bf040},
    {Ffx2Only::HelpText, 0x12bd97c},
    {Ffx2Only::Charset, 0x9eade0},
    {Ffx2Only::StoryMode, 0x12ef654},
    {Ffx2Only::LastMissionFlag, 0x9c5570},
    {Ffx2Only::FieldController, 0xd924d8},
    {Ffx2Only::ControlledActor, 0xd6e260},
    {Ffx2Only::BattlePhase, 0x9f68a0},
    {Ffx2Only::ConfigInput, 0x388c40},
    {Ffx2Only::ConfigCursor, 0x12d5f38},
    {Ffx2Only::ConfigTable, 0x12d5f40},
    {Ffx2Only::ConfigCount, 0x12d5f48},
    {Ffx2Only::ConfigMainTable, 0x9638b4},
    {Ffx2Only::MenuTextSpaces, 0xa103a8},
    {Ffx2Only::ShopBuyInput, 0x383070},
    {Ffx2Only::ShopSellInput, 0x384270},
    {Ffx2Only::ShopBuyAmountInput, 0x383fd0},
    {Ffx2Only::ShopSellAmountInput, 0x3842e0},
    {Ffx2Only::MessageWindow, 0x38a6f0},
    {Ffx2Only::ShopLimitReturn, 0x382eb3},
    {Ffx2Only::ShopBuyList, 0x12d5e20},
    {Ffx2Only::ShopSellList, 0x12d5e24},
    {Ffx2Only::ShopBuyAmount, 0x12d5e28},
    {Ffx2Only::ShopSellAmount, 0x12d5e2c},
    {Ffx2Only::ShopStockTable, 0x12d5e18},
    {Ffx2Only::ShopStockKey, 0x12d5e0c},
    {Ffx2Only::CommandBar, 0x18ce804},
    {Ffx2Only::SubBar, 0x18ce800},
    {Ffx2Only::KernelItemText, 0x9f8170},
    {Ffx2Only::KernelAccessoryText, 0x9f8190},
    {Ffx2Only::ItemRows, 0xdb8e00},
    {Ffx2Only::AccessoryRows, 0xdb9400},
    {Ffx2Only::ItemCounts, 0xdb9200},
    {Ffx2Only::AccessoryCounts, 0xdb9800},
    {Ffx2Only::GilMultiplier, 0xd934a0},
    {Ffx2Only::ItemsInput, 0x37e100},
    {Ffx2Only::BarInput, 0x38ab20},
    {Ffx2Only::ItemsWindow, 0x12bf514},
    {Ffx2Only::KeyItemWindow, 0x12bf518},
    {Ffx2Only::AccessoryCount, 0x12bf504},
    {Ffx2Only::FieldAbilityRows, 0xdb9a00},
    {Ffx2Only::KeyItemRows, 0xdb9e00},
    {Ffx2Only::KernelAbilityText, 0x9f8164},
    {Ffx2Only::KernelKeyItemText, 0xa12044},
    {Ffx2Only::ItemTargetInput, 0x37e870},
    {Ffx2Only::ItemTargetWindow, 0x12bf51c},
    {Ffx2Only::ItemTargetCount, 0x12bdb0c},
    {Ffx2Only::ItemTargetAll, 0x12bf522},
    {Ffx2Only::ItemTargetMask, 0x12bf524},
    {Ffx2Only::ItemTargetAllToggle, 0x12bf528},
    {Ffx2Only::DressphereListInput, 0x377190},
    {Ffx2Only::DressphereListWindow, 0x12bf268},
    {Ffx2Only::DressphereRows, 0xdba210},
    {Ffx2Only::AbilityCharacter, 0x12bf266},
    {Ffx2Only::CharacterBlocks, 0x962e78},
    {Ffx2Only::AbilityListInput, 0x376ea0},
    {Ffx2Only::AbilityListWindow, 0x12bf26c},
    {Ffx2Only::AbilityRows, 0xdbc400},
    {Ffx2Only::KernelDressphereText, 0x9f8188},
    {Ffx2Only::KernelAutoAbilityText, 0x9f8174},
    {Ffx2Only::GridListSelect, 0x1f30d0},
    {Ffx2Only::GridListPanel, 0x16c9b80},
    {Ffx2Only::GarmentGridChooserPanel, 0x16c9ac0},
    {Ffx2Only::GarmentGridChooserCallback, 0x1f1c10},
    {Ffx2Only::GarmentGridChooserIds, 0x9f4fd8},
    {Ffx2Only::AbilityDressphereChooserCallback, 0x75c630},
    {Ffx2Only::DressphereMenuSelect, 0x75e6b0},
    {Ffx2Only::DressphereMenuPanel, 0x16c9a00},
    {Ffx2Only::PanelIds, 0x9f4fc4},
    {Ffx2Only::PanelIdCount, 0x9f502c},
    {Ffx2Only::DressphereTextRemap, 0x948288},
    {Ffx2Only::MenuCharacter, 0x9f5d80},
    {Ffx2Only::PanelUpdate, 0x1f0870},
    {Ffx2Only::GridNodePanel, 0x16c9a60},
    {Ffx2Only::GridNodes, 0x9f4fc0},
    {Ffx2Only::GridResources, 0x9f5c3c},
    {Ffx2Only::KernelGridText, 0x9f818c},
    {Ffx2Only::EquipPanel, 0x16c9b20},
    {Ffx2Only::EquipSelect, 0x75c420},
    {Ffx2Only::EquipGridPanel, 0x16c9be0},
    {Ffx2Only::EquipGridSelect, 0x75aef0},
    {Ffx2Only::EquipDressPanel, 0x16c9c40},
    {Ffx2Only::EquipDressSelect, 0x75c490},
    {Ffx2Only::EquipAccessoryPanel, 0x16c9ca0},
    {Ffx2Only::EquipAccessorySelect, 0x75c520},
    {Ffx2Only::EquipGrid, 0x1665b18},
    {Ffx2Only::EquipDress, 0x9f5d84},
    {Ffx2Only::EquipAccessories, 0x9f5eac},
    {Ffx2Only::EquipAccessoryIds, 0x9f5030},
    {Ffx2Only::CurrentGrid, 0x9f5d78},
    {Ffx2Only::GridQuestionPanel, 0x16c9c40},
    {Ffx2Only::GridQuestionDraw, 0x1f1eb0},
    {Ffx2Only::GridQuestionConfirm, 0x1f3800},
    {Ffx2Only::GridLayoutQuestionPanel, 0x16c9ca0},
    {Ffx2Only::GridLayoutQuestionDraw, 0x1f2150},
    {Ffx2Only::GridLayoutQuestionConfirm, 0x1f3830},
    {Ffx2Only::GridEditMode, 0x9f5fb0},
    {Ffx2Only::GridNodeEditConfirm, 0x1f34f0},
    {Ffx2Only::GridUserFlags, 0x9f5fb4},
    {Ffx2Only::GridModifiedPanel, 0x16c9d00},
    {Ffx2Only::GridModifiedDraw, 0x1f23a0},
    {Ffx2Only::GridModifiedConfirm, 0x1f3880},
    {Ffx2Only::GridModifiedFlags, 0x9f5fe4},
    {Ffx2Only::ChooseDressPanel, 0x16c9dc0},
    {Ffx2Only::ChooseDressDraw, 0x75b000},
    {Ffx2Only::ChooseDressConfirm, 0x75e2c0},
    {Ffx2Only::ChooseGridPanel, 0x16c9e20},
    {Ffx2Only::ChooseGridDraw, 0x75b200},
    {Ffx2Only::ChooseGridConfirm, 0x75e2f0},
    {Ffx2Only::PartySlotCount, 0x12bdb48},
    {Ffx2Only::PartySlots, 0x12bdb10},
    {Ffx2Only::NameTableIndex, 0x12bf6d4},
    {Ffx2Only::NameTables, 0xa0eb74},
    {Ffx2Only::CharacterNames, 0xa04ffc},
    {Ffx2Only::CharacterSelectInput, 0x385f50},
    {Ffx2Only::CharacterSelectWindow, 0x12d5e48},
    {Ffx2Only::CharacterRosterCount, 0x12bdaf8},
    {Ffx2Only::CharacterRoster, 0x12bdac0},
    {Ffx2Only::PartyCursorCount, 0x12bdb64},
    {Ffx2Only::PlayerStatus, 0xa006c0},
    {Ffx2Only::PlayerGrowth, 0x9f816c},
    {Ffx2Only::CreatureSelection, 0x962cf4},
    {Ffx2Only::CreatureStatusWindow, 0x12bed04},
    {Ffx2Only::CreatureStatusDraw, 0x36e260},
    {Ffx2Only::CreatureStatusInput, 0x36ce10},
    {Ffx2Only::CreatureLearned, 0x9f8538},
    {Ffx2Only::CreatureCommands, 0x12bece0},
    {Ffx2Only::CreatureCommandCount, 0x12bde24},
    {Ffx2Only::CreatureAutoAbilities, 0x12becf0},
    {Ffx2Only::CreatureAutoCount, 0x12bed00},
    {Ffx2Only::StatusDraw, 0x75d200},
    {Ffx2Only::StatusCommandDraw, 0x75c6a0},
    {Ffx2Only::StatusAutoDraw, 0x75c9c0},
    {Ffx2Only::StatusAbilityLists, 0x1665b34},
    {Ffx2Only::KernelMonsterCommandText, 0x9f8168},
    {Ffx2Only::FieldTextWindows, 0x18ceb20},
    {Ffx2Only::FieldTextSet, 0x396fc0},
    {Ffx2Only::FieldTextOpen, 0x396280},
    {Ffx2Only::FieldTextPage, 0x39b9f0},
    {Ffx2Only::FieldTextChoice, 0x3926e0},
    {Ffx2Only::FieldNumberInput, 0x392490},
    {Ffx2Only::TextBanks, 0x12d6200},
    {Ffx2Only::FieldSave, 0x9f8510},
    {Ffx2Only::ButtonText, 0x12d6298},
    {Ffx2Only::FieldTimeMode, 0xd9f315},
    {Ffx2Only::FieldTimeSpeedFlag, 0x9eaf7d},
    {Ffx2Only::FieldTimeSpeedIndex, 0x9eaf74},
    {Ffx2Only::FieldTimeSpeeds, 0x942280},
    {Ffx2Only::FieldShowSprite, 0x3350a0},
    {Ffx2Only::FieldGraphics, 0x135427c},
    {Ffx2Only::FieldApplySprite, 0x335340},
    {Ffx2Only::FieldSetMessage, 0x313a30},
    {Ffx2Only::MissionTravelReturn, 0x3143d1},
    {Ffx2Only::MissionBridgeReturn, 0x314075},
    {Ffx2Only::FieldEffect, 0x96e400},
    {Ffx2Only::FieldEffectFlags, 0xd934a4},
    {Ffx2Only::LmTables, 0x9f6388}, {Ffx2Only::LmDungeon, 0x9f2638},
    {Ffx2Only::LmFloorWrite, 0x1b85f0}, {Ffx2Only::LmArgument, 0xa49740},
    {Ffx2Only::LmNodeHead, 0x16caa48}, {Ffx2Only::LmBattle, 0x1fb010}, {Ffx2Only::LmLevel, 0x1feac0}, {Ffx2Only::LmHpWrite, 0x2018b0}, {Ffx2Only::LmExp, 0x1fe050}, {Ffx2Only::LmTerrainCheck, 0x1a0af0}, {Ffx2Only::LmPadHeld, 0xd93a90},
    {Ffx2Only::LmObjectText, 0x162cf0}, {Ffx2Only::LmLookup, 0x203960},
    {Ffx2Only::LmMessage, 0x163bb0}, {Ffx2Only::LmPopup, 0x1de7b0},
    {Ffx2Only::LmPopupShown, 0x16c9ce8},
    {Ffx2Only::LmResult, 0x16cc838},
    {Ffx2Only::FieldGil, 0x9ffce8},
    {Ffx2Only::FieldCamera, 0x16ccd78},
    {Ffx2Only::FieldPadSample, 0x2df5f0},
    {Ffx2Only::DisableFieldControl, 0x32c890},
    {Ffx2Only::FieldAxes, 0x18c6644},
    {Ffx2Only::FieldButtons, 0x18c664c},
    {Ffx2Only::FieldAngleOverride, 0xd6e29c},
    {Ffx2Only::FieldAngleOffset, 0xd6e25c},
    {Ffx2Only::FieldLanguageFlags, 0x9ffce0},
    {Ffx2Only::FieldMovement, 0x2df700},
    {Ffx2Only::FieldActors, 0x18c9604},
    {Ffx2Only::FieldActorCount, 0x18c9600},
    {Ffx2Only::FloorRoot, 0xd6e5c4},
    {Ffx2Only::FloorTriangles, 0xd6e5b4},
    {Ffx2Only::FloorCount, 0xd6e5b8},
    {Ffx2Only::FloorVertices, 0xd6e5bc},
    {Ffx2Only::FloorScale, 0xd6e5c0},
    {Ffx2Only::CollisionGroups, 0xd6e508},
    {Ffx2Only::ValueRecords, 0x12ef5b0},
    {Ffx2Only::IconDevice, 0x9c59ec},
    {Ffx2Only::BindingLayout, 0x9c5570},
    {Ffx2Only::InputConfig, 0x16bbec0},
    {Ffx2Only::KeyNames, 0x9c0600},
    {Ffx2Only::PadNames, 0x9c00a0},
    {Ffx2Only::BattleGridTitle, 0x1e4ca0},
    {Ffx2Only::BattleGridTick, 0x1f4460},
    {Ffx2Only::BattleGridActive, 0x9f6000},
    {Ffx2Only::BattleGridPhase, 0x9f6008},
    {Ffx2Only::BattleGridCharacter, 0x9f5d80},
    {Ffx2Only::BattleGridDress, 0x9f5d84},
    {Ffx2Only::BattleGridPanel, 0x16c9ac0},
    {Ffx2Only::BattleGridSpecial, 0x9f5ea9},
    {Ffx2Only::BattleGridOverride, 0x9f5eab},
    {Ffx2Only::BattleCommandCheck, 0x359b90},
    {Ffx2Only::BattleFreeCost, 0x9f68c5},
    {Ffx2Only::BattleCommandOpen, 0x350fe0},
    {Ffx2Only::BattleCommandHelp, 0x35d100},
    {Ffx2Only::BattleTargetInit, 0x35cc10},
    {Ffx2Only::BattleTargetInput, 0x3604c0},
    {Ffx2Only::BattleActor, 0x18ce28c},
    {Ffx2Only::BattleTargetMask, 0xdb64b8},
    {Ffx2Only::BattleCharacters, 0xa0ebac},
    {Ffx2Only::BattleHudFrame, 0x35e990},
    {Ffx2Only::BattleHudRow, 0x3564c0},
    {Ffx2Only::BattleHudGauge, 0x3ae110},
    {Ffx2Only::BattleHudRows, 0xdb7860},
    {Ffx2Only::BattleMessageTick, 0x354da0},
    {Ffx2Only::ScanPanel, 0xdb8200},
    {Ffx2Only::ScanVisible, 0xdb7ce4},
    {Ffx2Only::BattleLabels, 0xa103b0},
    {Ffx2Only::BattleLabelsBusy, 0xa103a8},
    {Ffx2Only::ScanClasses, 0x9f8194},
    {Ffx2Only::BattleMessageQueue, 0xdb7be0},
    {Ffx2Only::BattlePopup, 0x35d3c0},
    {Ffx2Only::BattleDeath, 0x2424b0},
    {Ffx2Only::BattleStart, 0x2076c0},
    {Ffx2Only::BattleOutcome, 0x9f84b5},
    {Ffx2Only::BattleResultsOpen, 0x3712c0},
    {Ffx2Only::BattleResultsUpdate, 0x370390},
    {Ffx2Only::BattleResultsState, 0x12bed90},
    {Ffx2Only::ResultMemberCount, 0x12bdb0c},
    {Ffx2Only::ResultLevelMarkers, 0x12beec8},
    {Ffx2Only::ResultPromptVisible, 0x12bee04},
    {Ffx2Only::ResultPrompt, 0x18ce9b0},
    {Ffx2Only::BattleRewards, 0x16cca20},
    {Ffx2Only::BattleItemIds, 0x9ffe50},
    {Ffx2Only::BattleItemCounts, 0xa00050},
    {Ffx2Only::BattleReservedItem, 0x9f847c},
    {Ffx2Only::BattleEnqueue, 0x35d000},
    {Ffx2Only::BattleReadyQueue, 0xdb63c0},
    {Ffx2Only::BattleApplyResult, 0x2428e0},
    {Ffx2Only::BattleRefreshStatus, 0x236c70},
    {Ffx2Only::BattleCommitDress, 0x221ed0},
    {Ffx2Only::BattleGrantAp, 0x235590},
};
#endif
// Only the hashed Installed image has evidence for this optional group.
namespace slide_rva {
inline constexpr unsigned Enter=0x43e180,VertexPointers=0xf01aec,CollisionMode=0x1fc44b4;
}
bool validateNativeDependencies();
bool nativeFileDigest(const wchar_t* path,std::string& result);
inline NativeProfile nativeProfile = NativeProfile::Reference;
#if FFX2_SUPPORT
inline unsigned ffx2Rva(Ffx2Only name) {
    if(nativeProfile!=NativeProfile::Ffx2) throw std::out_of_range("FFX-2-only address outside the FFX-2 profile");
    for(const auto& entry:ffx2OnlyAddresses) if(entry.name==name) return entry.rva;
    throw std::out_of_range("Unknown FFX-2-only address");
}
// Last Mission runs the same FFX-2.exe and can also have StoryMode 0.
inline bool ffx2LastMission() {
    return read<uint8_t>(address(0)+ffx2Rva(Ffx2Only::LastMissionFlag),0)==1;
}
inline bool ffx2MainStory() {
    const auto base=address(0);
    return read<uint8_t>(base+ffx2Rva(Ffx2Only::LastMissionFlag),0xff)==0 &&
        read<unsigned>(base+ffx2Rva(Ffx2Only::StoryMode),~0u)==0;
}
// Field actor records are 0x910 bytes; the game bounds them only by the
// count at FieldActorCount. Live Calm Lands 100 held 150 actors, and field
// scripts declare up to 325 workers.
inline constexpr unsigned Ffx2ActorStride=0x910,Ffx2ActorLimit=512;
// Hook ids for FFX-2-only functions, outside the FFX RVA space that handlers
// and resource scopes compare against.
inline constexpr unsigned ffx2HookId(unsigned rva) { return 0xfe000000u | rva; }
#endif
inline std::map<unsigned,unsigned> extendedAddresses;
struct RvaPair { unsigned reference, installed; };
// Generated from individually matched bodies and instruction references.
// Evidence: reader_audit_20261004_122556.json; no blanket code/data delta.
inline constexpr RvaPair nativeAddresses[] = {
    {0x2a00, 0x2a00},
    {0x241480, 0x2412d0},
    {0x2414a0, 0x2412f0},
    {0x2460e0, 0x245f30},
    {0x28e6e0, 0x28e560},
    {0x2efd90, 0x2efc50},
    {0x2f00e0, 0x2effa0},
    {0x2f06f0, 0x2f05b0},
    {0x302db0, 0x302cd0},
    {0x302e00, 0x302d20},
    {0x302e70, 0x302d90},
    {0x302f70, 0x302e90},
    {0x302fe0, 0x302ef0},
    {0x375df0, 0x375ce0},
    {0x375ef0, 0x375de0},
    {0x376220, 0x376110},
    {0x376a50, 0x376940},
    {0x382730, 0x382670},
    {0x385070, 0x384fb0},
    {0x3852b0, 0x3851f0},
    {0x3853f0, 0x385330},
    {0x38f0b0, 0x38f060},
    {0x38fd40, 0x38fcf0},
    {0x390500, 0x3904b0},
    {0x3908f0, 0x3908a0},
    {0x390a40, 0x3909f0},
    {0x394030, 0x394020},
    {0x39a1a0, 0x39a190},
    {0x39a4c0, 0x39a4b0},
    {0x39cff0, 0x39cfd0},
    {0x39fa20, 0x39fa00},
    {0x3a0c70, 0x3a0c50},
    {0x3ab890, 0x3ab870},
    {0x3abbf0, 0x3abbd0},
    {0x3abe10, 0x3abdf0},
    {0x425010, 0x424f90},
    {0x426770, 0x4266f0},
    {0x42b500, 0x42b480},
    {0x469040, 0x4690a0},
    {0x469170, 0x4691d0},
    {0x46a7c0, 0x46a830},
    {0x46c3c0, 0x46c430},
    {0x46c500, 0x46c570},
    {0x46c840, 0x46c8b0},
    {0x46e920, 0x46e990},
    {0x46fed0, 0x46ff40},
    {0x4713a0, 0x471400},
    {0x471d10, 0x471d70},
    {0x473af0, 0x473b50},
    {0x490ee0, 0x490f70},
    {0x491af0, 0x491b80},
    {0x492290, 0x492320},
    {0x498bd0, 0x498c60},
    {0x49a5a0, 0x49a630},
    {0x49c870, 0x49c900},
    {0x49cd50, 0x49cde0},
    {0x49d300, 0x49d390},
    {0x49d580, 0x49d610},
    {0x49db10, 0x49dba0},
    {0x4a0d70, 0x4a0de0},
    {0x4a2100, 0x4a2160},
    {0x4a2290, 0x4a22f0},
    {0x4a2630, 0x4a2690},
    {0x4a9810, 0x4a9860},
    {0x4a9830, 0x4a9880},
    {0x4a9ab0, 0x4a9b00},
    {0x4aa0b0, 0x4aa100},
    {0x4b4460, 0x4b44b0},
    {0x4b5f60, 0x4b5fb0},
    {0x4b6260, 0x4b62b0},
    {0x4b6490, 0x4b64e0},
    {0x4b7f10, 0x4b7f60},
    {0x4b8980, 0x4b89d0},
    {0x4c1ad0, 0x4c1af0},
    {0x4c1b50, 0x4c1b70},
    {0x4c1c00, 0x4c1c20},
    {0x4c6da0, 0x4c6dd0},
    {0x4cb0b0, 0x4cb0e0},
    {0x4ccb30, 0x4ccb60},
    {0x4ccea0, 0x4cced0},
    {0x4cd2f0, 0x4cd320},
    {0x4cd6a0, 0x4cd6d0},
    {0x4cdb70, 0x4cdba0},
    {0x4cec70, 0x4ceca0},
    {0x4cf9c0, 0x4cf9f0},
    {0x4d0e80, 0x4d0eb0},
    {0x4d16c0, 0x4d16f0},
    {0x4d1dd0, 0x4d1e00},
    {0x4d5f30, 0x4d5f60},
    {0x4d6830, 0x4d6860},
    {0x4d77c0, 0x4d77f0},
    {0x4d7990, 0x4d79c0},
    {0x4d9140, 0x4d9170},
    {0x4d9340, 0x4d9370},
    {0x4d93e0, 0x4d9410},
    {0x4d9ba0, 0x4d9bd0},
    {0x4d9d70, 0x4d9da0},
    {0x4d9df0, 0x4d9e20},
    {0x4da440, 0x4da470},
    {0x4db390, 0x4db3b0},
    {0x4db3e0, 0x4db400},
    {0x4ddfa0, 0x4ddfc0},
    {0x4e0340, 0x4e0350},
    {0x4e2e20, 0x4e2e20},
    {0x4e3880, 0x4e3880},
    // Mode-1 number draw callees in the qualified Arena renderer on both builds.
    {0x4f3280, 0x4f3280},
    {0x4f3300, 0x4f3300},
    {0x5093b0, 0x5093b0},
    {0x648d70, 0x648d70},
    {0x648e40, 0x648e40},
    {0x649310, 0x649310},
    {0x653570, 0x653570},
    {0x653de0, 0x653de0},
    {0x654b40, 0x654b40},
    {0x656060, 0x656060},
    {0x6560d0, 0x6560d0},
    {0x656330, 0x656330},
    {0x6583e0, 0x6583e0},
    {0x6598a0, 0x6598a0},
    {0x659950, 0x659950},
    {0x65b980, 0x65b980},
    {0x839620, 0x839628},
    {0x8416b0, 0x8416c0},
    {0x85a608, 0x85a608},
    {0x85a60c, 0x85a60c},
    {0x8e72f0, 0x8e7300},
    {0x8eb250, 0x8eb260},
    {0x8eb690, 0x8eb6a0},
    {0x8eb890, 0x8eb8a0},
    {0x8eba90, 0x8ebaa0},
    {0x8ebcc8, 0x8ebcd8},
    {0x8ebec8, 0x8ebed8},
    {0xd2a01c, 0xd2a01c},
    {0xd2a024, 0xd2a024},
    {0xd2a03c, 0xd2a03c},
    {0xd2a040, 0xd2a040},
    {0xd2a080, 0xd2a080},
    {0xd2a084, 0xd2a084},
    {0xd2a088, 0xd2a088},
    {0xd2a0a4, 0xd2a0a4},
    {0xd2a8e0, 0xd2a8e0},
    {0xd2ca90, 0xd2ca90},
    {0xd334cc, 0xd334d4},
    {0xd34460, 0xd34468},
    {0xefbbf8, 0xefbc40},
    {0xf01a44, 0xf01a84},
    {0xf01a48, 0xf01a88},
    {0xf01a4c, 0xf01a8c},
    {0xf01a50, 0xf01a90},
    {0xf26ae8, 0xf26b28},
    {0xf3c910, 0xf3c950},
    {0xf3d6b2, 0xf3d6f2},
    {0xf3d6b3, 0xf3d6f3},
    {0xf3d6b4, 0xf3d6f4},
    {0xf3d6c8, 0xf3d708},
    {0xf3d6df, 0xf3d71f},
    {0xf3d6f4, 0xf3d734},
    {0xf3f4f8, 0xf3f538},
    {0x1196f30, 0x1196f70},
    {0x1197730, 0x1197770},
    {0x14676b0, 0x14676f0},
    {0x1468a50, 0x1468a90},
    {0x146a3f8, 0x146a438},
    {0x146a404, 0x146a444},
    {0x146a408, 0x146a448},
    {0x146a40c, 0x146a44c},
    {0x146a9c4, 0x146aa04},
    {0x146a9e4, 0x146aa24},
    {0x146a9f8, 0x146aa38},
    {0x146aadc, 0x146ab1c},
    {0x146ab68, 0x146aba8},
    {0x146abe0, 0x146ac20},
    {0x146abec, 0x146ac2c},
    {0x1471508, 0x1471548},
    {0x147150c, 0x147154c},
    {0x147151c, 0x147155c},
    {0x1471520, 0x1471560},
    {0x1471528, 0x1471568},
    {0x1685f70, 0x1685f70},
    {0x1686108, 0x1686108},
    {0x1efb504, 0x1efb504},
    {0x1f05834, 0x1f05834},
    {0x1f10ea0, 0x1f10ea0},
    {0x1f11430, 0x1f11430},
    {0x1fc44e0, 0x1fc44e0},
    {0x1fc44e4, 0x1fc44e4},
    {0x1fcc092, 0x1fcc092},
};
inline unsigned profileRva(unsigned rva) {
#if FFX2_SUPPORT
    // Logical IDs keep the shared hook owner's input and load boundaries.
    // Never fall through to the FFX extension table for this executable.
    if(nativeProfile==NativeProfile::Ffx2) {
        switch(rva) {
        case 0: return 0;
        case 0x225930: return 0x6b50a0; // PInput::Update
        case 0x22d770: return 0x6bcea0; // DirectInput keyboard
        case 0x46fed0: return 0x32a970; // map request
        case 0x5093b0: return 0x3ba3b0; // map load
        default: throw std::out_of_range("Unverified FFX-2 RVA");
        }
    }
#endif
    if (!rva || nativeProfile == NativeProfile::Reference) return rva;
    const auto extension=extendedAddresses.find(rva);
    if(extension!=extendedAddresses.end()) return extension->second;
    if(nativeProfile==NativeProfile::MovieCaptions)
        throw std::out_of_range("Unverified movie-caption RVA " + std::to_string(rva));
    size_t low = 0, high = sizeof(nativeAddresses) / sizeof(nativeAddresses[0]);
    while (low < high) {
        const auto middle = low + (high - low) / 2;
        if (nativeAddresses[middle].reference < rva) low = middle + 1;
        else high = middle;
    }
    if (low < sizeof(nativeAddresses) / sizeof(nativeAddresses[0]) &&
        nativeAddresses[low].reference == rva) return nativeAddresses[low].installed;
    throw std::out_of_range("Unverified native RVA " + std::to_string(rva));
}
inline unsigned logicalRva(uintptr_t pointer) {
    const auto rva = static_cast<unsigned>(pointer - address(0));
    if (nativeProfile == NativeProfile::Installed)
        for (const auto& pair : nativeAddresses) if (pair.installed == rva) return pair.reference;
    return rva;
}
bool configureNativeProfile();
bool configureNativeProfileForPath(const wchar_t* path);
bool resolveNativeExtensions();
bool resolveNativeExtensionsAt(uintptr_t base,unsigned imageSize);
}
