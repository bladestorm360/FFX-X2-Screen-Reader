#pragma once
#include "resource_reset.hpp"

namespace ffx {
inline unsigned nativeMenuLanguage() {
    if(!nativeGameThread() || nativeResourceLoading()) return 1;
    using Getter=unsigned(__cdecl*)();
    const auto get=reinterpret_cast<Getter>(address(0x241290));
    return get?get():1;
}

inline unsigned menuLanguageIndex(unsigned locale) {
    // FFX UI language IDs: Japanese through Italian (0–5), Chinese (9), Korean (10).
    return locale<=5?locale:locale==9?6u:locale==10?7u:1u;
}

struct CameraCutText {const wchar_t *option,*description,*cue;};
inline const CameraCutText& cameraCutText(unsigned index) {
    static constexpr CameraCutText lines[]={
        {L"\u30ab\u30e1\u30e9\u5207\u308a\u66ff\u3048\u901a\u77e5", L"\u7d4c\u8def\u6848\u5185\u4e2d\u4ee5\u5916\u306b\u30ab\u30e1\u30e9\u304c\u6025\u306b\u5207\u308a\u66ff\u308f\u3063\u305f\u3053\u3068\u3092\u8aad\u307f\u4e0a\u3052\u307e\u3059\u3002", L"\u30ab\u30e1\u30e9\u304c\u5207\u308a\u66ff\u308f\u308a\u307e\u3057\u305f\u3002"},
        {L"Camera change cue", L"Announce sudden camera changes outside an active route.", L"Camera changed."},
        {L"Annonce de changement de cam\u00e9ra", L"Annonce un changement brusque de cam\u00e9ra en dehors d\u2019un itin\u00e9raire actif.", L"Cam\u00e9ra chang\u00e9e."},
        {L"Aviso de cambio de c\u00e1mara", L"Anuncia los cambios bruscos de c\u00e1mara fuera de una ruta activa.", L"Cambi\u00f3 la c\u00e1mara."},
        {L"Hinweis bei Kamerawechsel", L"Meldet pl\u00f6tzliche Kamerawechsel au\u00dferhalb einer aktiven Route.", L"Kamera gewechselt."},
        {L"Avviso cambio telecamera", L"Annuncia i cambi improvvisi della telecamera fuori da un percorso attivo.", L"Telecamera cambiata."},
        {L"\u955c\u5934\u5207\u6362\u63d0\u793a", L"\u5728\u6ca1\u6709\u6d3b\u52a8\u8def\u7ebf\u65f6\u64ad\u62a5\u7a81\u7136\u7684\u955c\u5934\u5207\u6362\u3002", L"\u955c\u5934\u5df2\u5207\u6362\u3002"},
        {L"\uce74\uba54\ub77c \uc804\ud658 \uc54c\ub9bc", L"\uc548\ub0b4 \uc911\uc778 \uacbd\ub85c\uac00 \uc5c6\uc744 \ub54c \uce74\uba54\ub77c\uac00 \uac11\uc790\uae30 \uc804\ud658\ub418\uba74 \uc54c\ub9bd\ub2c8\ub2e4.", L"\uce74\uba54\ub77c\uac00 \uc804\ud658\ub418\uc5c8\uc2b5\ub2c8\ub2e4."},
    };
    return lines[index<8?index:1];
}

inline const wchar_t* escapeMenuClosedText(unsigned locale) {
    static constexpr const wchar_t* text[]={
        L"Esc\u30e1\u30cb\u30e5\u30fc\u3092\u9589\u3058\u307e\u3057\u305f\u3002", L"Escape menu closed", L"Menu \u00c9chap ferm\u00e9", L"Men\u00fa de Escape cerrado",
        L"Esc-Men\u00fc geschlossen", L"Menu Esc chiuso", L"\u5df2\u5173\u95ed\u9000\u51fa\u83dc\u5355\u3002", L"Esc \uba54\ub274\ub97c \ub2eb\uc558\uc2b5\ub2c8\ub2e4."
    };
    return text[menuLanguageIndex(locale)];
}

struct MenuListText {
    const wchar_t* empty;
    const wchar_t* positionPrefix;
    const wchar_t* positionSeparator;
    const wchar_t* positionSuffix;
};

inline const MenuListText& menuListText(unsigned locale) {
    static constexpr MenuListText labels[] = {
        {L"\u7a7a\u304d", L"", L"\u756a\u76ee\uff08\u5168", L"\u4ef6\uff09"},
        {L"Empty", L"", L" of ", L""},
        {L"Vide", L"", L" sur ", L""},
        {L"Vac\u00edo", L"", L" de ", L""},
        {L"Leer", L"", L" von ", L""},
        {L"Vuoto", L"", L" di ", L""},
        {L"\u7a7a", L"\u7b2c", L"\u9879\uff0c\u5171", L"\u9879"},
        {L"\ube44\uc5b4 \uc788\uc74c", L"", L"\ubc88\uc9f8 (\uc804\uccb4 ", L"\uac1c)"},
    };
    return labels[menuLanguageIndex(locale)];
}

struct MenuAvailabilityText {
    const wchar_t* unavailable;
    const wchar_t* option;
    const wchar_t* description;
    const wchar_t* on;
    const wchar_t* off;
};

inline constexpr wchar_t unavailableCueHelp[]=L"Say Unavailable when the game rejects an action in Items, Abilities or battle, or Backspace on an empty airship password.";
inline const MenuAvailabilityText& menuAvailabilityText(unsigned locale) {
    static constexpr MenuAvailabilityText labels[] = {
        {L"\u4f7f\u7528\u3067\u304d\u307e\u305b\u3093", L"\u4f7f\u7528\u4e0d\u53ef\u306e\u8aad\u307f\u4e0a\u3052", L"\u30a2\u30a4\u30c6\u30e0\u3084\u30a2\u30d3\u30ea\u30c6\u30a3\u3001\u30d0\u30c8\u30eb\u306e\u30e1\u30cb\u30e5\u30fc\u3067\u64cd\u4f5c\u304c\u62d2\u5426\u3055\u308c\u305f\u3068\u304d\u306b\u3001\u4f7f\u7528\u3067\u304d\u306a\u3044\u3053\u3068\u3092\u8aad\u307f\u4e0a\u3052\u307e\u3059\u3002 \u98db\u7a7a\u8247\u306e\u30d1\u30b9\u30ef\u30fc\u30c9\u304c\u7a7a\u306e\u3068\u304d\u306bBackspace\u3092\u62bc\u3057\u305f\u5834\u5408\u3082\u8aad\u307f\u4e0a\u3052\u307e\u3059\u3002", L"\u30aa\u30f3", L"\u30aa\u30d5"},
        {L"Unavailable", L"Unavailable cue", unavailableCueHelp, L"On", L"Off"},
        {L"Indisponible", L"Annonce d\u2019indisponibilit\u00e9", L"Annonce une action indisponible lorsque le jeu la refuse dans les menus Objets, Comp\u00e9tences ou combat, ou si vous appuyez sur Retour arri\u00e8re quand le mot de passe du vaisseau est vide.", L"Activ\u00e9e", L"D\u00e9sactiv\u00e9e"},
        {L"No disponible", L"Aviso de acci\u00f3n no disponible", L"Anuncia que una acci\u00f3n no est\u00e1 disponible cuando el juego la rechaza en los men\u00fas de objetos, habilidades o combate, o si pulsas Retroceso cuando la contrase\u00f1a del barco volador est\u00e1 vac\u00eda.", L"Activado", L"Desactivado"},
        {L"Nicht verf\u00fcgbar", L"Hinweis auf nicht verf\u00fcgbare Aktionen", L"Meldet, wenn das Spiel eine Aktion im Gegenstands-, F\u00e4higkeiten- oder Kampfmen\u00fc ablehnt oder wenn du bei leerem Luftschiffpasswort die R\u00fccktaste dr\u00fcckst.", L"An", L"Aus"},
        {L"Non disponibile", L"Avviso di azione non disponibile", L"Segnala quando il gioco rifiuta un\u2019azione nei menu di oggetti, abilit\u00e0 o battaglia. Avvisa anche se si preme Backspace con la password dell\u2019aeronave vuota.", L"Attivo", L"Disattivato"},
        {L"\u65e0\u6cd5\u4f7f\u7528", L"\u65e0\u6cd5\u4f7f\u7528\u63d0\u793a", L"\u6e38\u620f\u62d2\u7edd\u9053\u5177\u3001\u80fd\u529b\u6216\u6218\u6597\u83dc\u5355\u4e2d\u7684\u64cd\u4f5c\u65f6\uff0c\u8bfb\u51fa\u65e0\u6cd5\u4f7f\u7528\u3002 \u5728\u98de\u7a7a\u8247\u5bc6\u7801\u4e3a\u7a7a\u65f6\u6309\u9000\u683c\u952e\u4e5f\u4f1a\u64ad\u62a5\u3002", L"\u5f00\u542f", L"\u5173\u95ed"},
        {L"\uc0ac\uc6a9\ud560 \uc218 \uc5c6\uc74c", L"\uc0ac\uc6a9 \ubd88\uac00 \uc54c\ub9bc", L"\uc544\uc774\ud15c, \uc5b4\ube4c\ub9ac\ud2f0 \ub610\ub294 \uc804\ud22c \uba54\ub274\uc5d0\uc11c \uac8c\uc784\uc774 \ub3d9\uc791\uc744 \uac70\ubd80\ud558\uba74 \uc0ac\uc6a9\ud560 \uc218 \uc5c6\ub2e4\uace0 \uc77d\uc2b5\ub2c8\ub2e4. \ube44\uacf5\uc815 \uc554\ud638\uac00 \ube44\uc5b4 \uc788\uc744 \ub54c Backspace\ub97c \ub20c\ub7ec\ub3c4 \uc54c\ub9bd\ub2c8\ub2e4.", L"\ucf1c\uc9d0", L"\uaebc\uc9d0"},
    };
    return labels[menuLanguageIndex(locale)];
}
}
