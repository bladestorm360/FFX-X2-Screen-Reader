#pragma once
#include "menu_list_text.hpp"

namespace ffx {
struct InputHelpText {
    const wchar_t *backslash, *rightTrigger, *leftTrigger, *viewThen, *keyboard, *noGuide, *minus;
    const wchar_t* buttons[12];
    const wchar_t *gridTriggers, *gridKeyboard;
};

inline const InputHelpText& inputHelpText(unsigned locale) {
    static constexpr InputHelpText rows[] = {
        {L"\u30d0\u30c3\u30af\u30b9\u30e9\u30c3\u30b7\u30e5", L"\u53f3\u30c8\u30ea\u30ac\u30fc", L"\u5de6\u30c8\u30ea\u30ac\u30fc", L"\u30d3\u30e5\u30fc\u3092\u62bc\u3057\u3066\u304b\u3089", L"\uff08\u30ad\u30fc\u30dc\u30fc\u30c9\uff09", L"\u3053\u306e\u30a8\u30ea\u30a2\u306b\u306f\u30d1\u30ba\u30eb\u30ac\u30a4\u30c9\u304c\u3042\u308a\u307e\u305b\u3093\u3002", L"\u30de\u30a4\u30ca\u30b9 ",
            {L"\u5357\u306e\u30dc\u30bf\u30f3", L"\u6771\u306e\u30dc\u30bf\u30f3", L"\u897f\u306e\u30dc\u30bf\u30f3", L"\u5317\u306e\u30dc\u30bf\u30f3", L"\u5de6\u30b9\u30c6\u30a3\u30c3\u30af", L"\u53f3\u30b9\u30c6\u30a3\u30c3\u30af", L"\u5de6\u4e0a\u90e8\u30dc\u30bf\u30f3", L"\u53f3\u4e0a\u90e8\u30dc\u30bf\u30f3", L"\u65b9\u5411\u30d1\u30c3\u30c9\u4e0a", L"\u65b9\u5411\u30d1\u30c3\u30c9\u4e0b", L"\u65b9\u5411\u30d1\u30c3\u30c9\u5de6", L"\u65b9\u5411\u30d1\u30c3\u30c9\u53f3"}, L"\u53f3\u30c8\u30ea\u30ac\u30fc\u3068\u5de6\u30c8\u30ea\u30ac\u30fc", L"\u30d0\u30c3\u30af\u30b9\u30e9\u30c3\u30b7\u30e5\u3068Shift+\u30d0\u30c3\u30af\u30b9\u30e9\u30c3\u30b7\u30e5"},
        {L"Backslash", L"Right trigger", L"Left trigger", L"View, then ", L" on the keyboard", L"No puzzle guide for this area.", L"minus ",
            {L"South face", L"East face", L"West face", L"North face", L"Left stick click", L"Right stick click", L"Left shoulder", L"Right shoulder", L"D-pad up", L"D-pad down", L"D-pad left", L"D-pad right"}, L"Right trigger and Left trigger", L"Backslash and Shift+Backslash"},
        {L"La barre oblique inverse", L"G\u00e2chette droite", L"G\u00e2chette gauche", L"Vue, puis ", L" au clavier", L"Aucun guide d\u2019\u00e9nigme pour cette zone.", L"moins ",
            {L"Bouton du bas", L"Bouton de droite", L"Bouton de gauche", L"Bouton du haut", L"Clic du stick gauche", L"Clic du stick droit", L"Bouton sup\u00e9rieur gauche", L"Bouton sup\u00e9rieur droit", L"Croix directionnelle haut", L"Croix directionnelle bas", L"Croix directionnelle gauche", L"Croix directionnelle droite"}, L"Les g\u00e2chettes droite et gauche", L"La barre oblique inverse, avec ou sans Maj"},
        {L"La barra inversa", L"Gatillo derecho", L"Gatillo izquierdo", L"Vista y luego ", L" en el teclado", L"No hay gu\u00eda del puzle para esta zona.", L"menos ",
            {L"Bot\u00f3n inferior", L"Bot\u00f3n derecho", L"Bot\u00f3n izquierdo", L"Bot\u00f3n superior", L"Pulsar la palanca izquierda", L"Pulsar la palanca derecha", L"Bot\u00f3n lateral izquierdo", L"Bot\u00f3n lateral derecho", L"Cruceta arriba", L"Cruceta abajo", L"Cruceta izquierda", L"Cruceta derecha"}, L"Los gatillos derecho e izquierdo", L"La barra inversa, con o sin May\u00fas"},
        {L"Der R\u00fcckstrich", L"Rechter Trigger", L"Linker Trigger", L"Ansicht, dann ", L" auf der Tastatur", L"F\u00fcr dieses Gebiet gibt es keine R\u00e4tselhilfe.", L"minus ",
            {L"Untere Aktionstaste", L"Rechte Aktionstaste", L"Linke Aktionstaste", L"Obere Aktionstaste", L"Linken Stick dr\u00fccken", L"Rechten Stick dr\u00fccken", L"Linke Schultertaste", L"Rechte Schultertaste", L"Steuerkreuz oben", L"Steuerkreuz unten", L"Steuerkreuz links", L"Steuerkreuz rechts"}, L"Rechter und linker Trigger", L"Der R\u00fcckstrich mit oder ohne Umschalt"},
        {L"La barra inversa", L"Grilletto destro", L"Grilletto sinistro", L"Visualizza, poi ", L" sulla tastiera", L"Nessuna guida all\u2019enigma per quest\u2019area.", L"meno ",
            {L"Pulsante in basso", L"Pulsante a destra", L"Pulsante a sinistra", L"Pulsante in alto", L"Premi la levetta sinistra", L"Premi la levetta destra", L"Pulsante dorsale sinistro", L"Pulsante dorsale destro", L"Croce direzionale su", L"Croce direzionale gi\u00f9", L"Croce direzionale a sinistra", L"Croce direzionale a destra"}, L"I grilletti destro e sinistro", L"La barra inversa, con o senza Maiusc"},
        {L"\u53cd\u659c\u6760", L"\u53f3\u6273\u673a", L"\u5de6\u6273\u673a", L"\u6309\u89c6\u56fe\u952e\uff0c\u518d\u6309", L"\uff08\u952e\u76d8\uff09", L"\u6b64\u533a\u57df\u6ca1\u6709\u8c1c\u9898\u6307\u5357\u3002", L"\u8d1f ",
            {L"\u4e0b\u65b9\u6309\u952e", L"\u53f3\u4fa7\u6309\u952e", L"\u5de6\u4fa7\u6309\u952e", L"\u4e0a\u65b9\u6309\u952e", L"\u6309\u4e0b\u5de6\u6447\u6746", L"\u6309\u4e0b\u53f3\u6447\u6746", L"\u5de6\u80a9\u952e", L"\u53f3\u80a9\u952e", L"\u65b9\u5411\u952e\u4e0a", L"\u65b9\u5411\u952e\u4e0b", L"\u65b9\u5411\u952e\u5de6", L"\u65b9\u5411\u952e\u53f3"}, L"\u53f3\u6273\u673a\u548c\u5de6\u6273\u673a", L"\u53cd\u659c\u6760\u548cShift\u52a0\u53cd\u659c\u6760"},
        {L"\uc5ed\uc2ac\ub798\uc2dc", L"\uc624\ub978\ucabd \ud2b8\ub9ac\uac70", L"\uc67c\ucabd \ud2b8\ub9ac\uac70", L"\ubcf4\uae30 \ubc84\ud2bc\uc744 \ub204\ub978 \ub4a4 ", L" (\ud0a4\ubcf4\ub4dc)", L"\uc774 \uad6c\uc5ed\uc5d0\ub294 \ud37c\uc990 \uc548\ub0b4\uac00 \uc5c6\uc2b5\ub2c8\ub2e4.", L"\ub9c8\uc774\ub108\uc2a4 ",
            {L"\uc544\ub798\ucabd \ubc84\ud2bc", L"\uc624\ub978\ucabd \ubc84\ud2bc", L"\uc67c\ucabd \ubc84\ud2bc", L"\uc704\ucabd \ubc84\ud2bc", L"\uc67c\ucabd \uc2a4\ud2f1 \ub204\ub974\uae30", L"\uc624\ub978\ucabd \uc2a4\ud2f1 \ub204\ub974\uae30", L"\uc67c\ucabd \ubc94\ud37c", L"\uc624\ub978\ucabd \ubc94\ud37c", L"\ubc29\ud5a5 \ud328\ub4dc \uc704", L"\ubc29\ud5a5 \ud328\ub4dc \uc544\ub798", L"\ubc29\ud5a5 \ud328\ub4dc \uc67c\ucabd", L"\ubc29\ud5a5 \ud328\ub4dc \uc624\ub978\ucabd"}, L"\uc624\ub978\ucabd \ubc0f \uc67c\ucabd \ud2b8\ub9ac\uac70", L"\uc5ed\uc2ac\ub798\uc2dc\uc640 Shift+\uc5ed\uc2ac\ub798\uc2dc"},
    };
    return rows[menuLanguageIndex(locale)];
}
}
