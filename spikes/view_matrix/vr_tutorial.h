#pragma once

#include <stddef.h>

namespace vrtutorial {

enum class Language : unsigned char { Polish = 1, English = 2 };

struct Step {
    const char* title;
    const char* line[4];
};

// Strings are UTF-8. The in-game 5x7 renderer decodes the Polish letters used here.
static constexpr Step kPolish[] = {
    { "RUCH I SKOK", {
        "LEWA GA\xC5\x81KA PORUSZA POSTACI\xC4\x84",
        "PRAWA GA\xC5\x81KA W G\xC3\x93R\xC4\x98 = SKOK",
        "PRAWA GA\xC5\x81KA W D\xC3\x93\xC5\x81 = KUCANIE", "" } },
    { "U\xC5\xBBYCIE I APTECZKA", {
        "PODNIE\xC5\x9A PRZEDMIOT PRAWYM CHWYTEM",
        "NACI\xC5\x9ANIJ X, ABY U\xC5\xBBY\xC4\x86 APTECZKI",
        "SPRAWD\xC5\xB9 PODPOWIED\xC5\xBA NA EKRANIE", "" } },
    { "ZMIANA BRONI", {
        "PRZYTRZYMAJ R3, ABY OTWORZY\xC4\x86 KO\xC5\x81O",
        "PORUSZ PRAW\xC4\x84 D\xC5\x81ONI\xC4\x84, ABY WYBRA\xC4\x86 SLOT",
        "PU\xC5\x9A\xC4\x86 R3, ABY ZATWIERDZI\xC4\x86; L3 ANULUJE", "" } },
    { "VALKYRIE", {
        "NACI\xC5\x9ANIJ O, ABY ZWOLNI\xC4\x86 MAGAZYNEK",
        "LEWYM CHWYTEM WE\xC5\xB9 NOWY ZZA LEWEGO BARKU",
        "W\xC5\x81\xC3\x93\xC5\xBB GO W BRO\xC5\x83 I PU\xC5\x9A\xC4\x86 CHWYT",
        "BEZ MACHNI\xC4\x98" "CIA; SPRAWD\xC5\xB9 LICZNIK AMUNICJI" } },
    { "CENTURION", {
        "NACI\xC5\x9ANIJ O, ABY OTWORZY\xC4\x86 B\xC4\x98" "BEN",
        "UNIE\xC5\x9A LUF\xC4\x98, ABY WYSYPA\xC4\x86 \xC5\x81USKI",
        "WE\xC5\xB9 NOWY B\xC4\x98" "BEN ZZA LEWEGO BARKU",
        "W\xC5\x81\xC3\x93\xC5\xBB GO I MACHNIJ, ABY ZAMKN\xC4\x84\xC4\x86" } },
    { "PAUZA I POWR\xC3\x93T", {
        "NACI\xC5\x9ANIJ TR\xC3\x93JK\xC4\x84T, ABY OTWORZY\xC4\x86 MENU",
        "U\xC5\xBBYJ LASERA I R2, ABY WYBRA\xC4\x86 OPCJ\xC4\x98",
        "WR\xC3\x93\xC4\x86 PRZYCISKIEM O", "" } },
    { "VOLK S4", {
        "NACI\xC5\x9ANIJ O, ABY ZWOLNI\xC4\x86 MAGAZYNEK",
        "LEWYM CHWYTEM WE\xC5\xB9 NOWY ZZA LEWEGO BARKU",
        "W\xC5\x81\xC3\x93\xC5\xBB GO W BRO\xC5\x83 I PU\xC5\x9A\xC4\x86 CHWYT",
        "BEZ MACHNI\xC4\x98" "CIA; SPRAWD\xC5\xB9 LICZNIK AMUNICJI" } },
    { "KASIMOV SNV-E99", {
        "NACI\xC5\x9ANIJ O, ABY ZWOLNI\xC4\x86 MAGAZYNEK",
        "LEWYM CHWYTEM WE\xC5\xB9 NOWY ZZA LEWEGO BARKU",
        "W\xC5\x81\xC3\x93\xC5\xBB GO W BRO\xC5\x83 I PU\xC5\x9A\xC4\x86 CHWYT",
        "BEZ MACHNI\xC4\x98" "CIA; SPRAWD\xC5\xB9 LICZNIK AMUNICJI" } },
};

static constexpr Step kEnglish[] = {
    { "MOVE AND JUMP", {
        "LEFT STICK MOVES YOUR CHARACTER",
        "PUSH RIGHT STICK UP TO JUMP",
        "PUSH RIGHT STICK DOWN TO CROUCH", "" } },
    { "USE AND HEAL", {
        "PICK UP ITEMS WITH RIGHT GRIP",
        "PRESS X TO USE A MEDKIT",
        "FOLLOW THE CONTROL PROMPT ON SCREEN", "" } },
    { "SWITCH WEAPONS", {
        "HOLD R3 TO OPEN THE WEAPON WHEEL",
        "MOVE YOUR RIGHT HAND TO A SLOT",
        "RELEASE R3 TO EQUIP; L3 CANCELS", "" } },
    { "VALKYRIE", {
        "PRESS O TO RELEASE THE MAGAZINE",
        "LEFT GRIP: GRAB ONE BEHIND LEFT SHOULDER",
        "INSERT INTO THE GUN AND RELEASE GRIP",
        "NO FLICK; CHECK THE AMMO COUNTER" } },
    { "CENTURION", {
        "PRESS O TO OPEN THE CYLINDER",
        "TILT THE MUZZLE UP TO DUMP THE CASES",
        "GET A FRESH DRUM BEHIND LEFT SHOULDER",
        "INSERT IT, THEN FLICK TO CLOSE" } },
    { "PAUSE AND RETURN", {
        "PRESS TRIANGLE TO OPEN THE MENU",
        "AIM THE LASER AND PRESS R2 TO SELECT",
        "PRESS O TO GO BACK", "" } },
    { "VOLK S4", {
        "PRESS O TO RELEASE THE MAGAZINE",
        "LEFT GRIP: GRAB ONE BEHIND LEFT SHOULDER",
        "INSERT INTO THE GUN AND RELEASE GRIP",
        "NO FLICK; CHECK THE AMMO COUNTER" } },
    { "KASIMOV SNV-E99", {
        "PRESS O TO RELEASE THE MAGAZINE",
        "LEFT GRIP: GRAB ONE BEHIND LEFT SHOULDER",
        "INSERT INTO THE GUN AND RELEASE GRIP",
        "NO FLICK; CHECK THE AMMO COUNTER" } },
};

static constexpr int kStepCount = (int)(sizeof(kEnglish) / sizeof(kEnglish[0]));
static_assert(sizeof(kPolish)/sizeof(kPolish[0])==kStepCount,"Language pages must match");

// Audited first-person mesh identities; unknown weapons receive no reload recipe.
inline int ReloadStep(unsigned vertices) {
    return vertices==5799?4:vertices==11387?3:vertices==8297?6:vertices==11389?7:-1;
}

inline Step GetStep(Language language, int index, bool leftHanded=false) {
    if (index < 0) index = 0;
    if (index >= kStepCount) index = kStepCount - 1;
    const bool polish=language==Language::Polish;
    Step s=polish?kPolish[index]:kEnglish[index];
    if(!leftHanded)return s;
    // Face buttons mirror with the weapon hand: Cross-Square, Circle-Triangle.
    if(index==1){
        s.line[0]=polish?"PODNIES PRZEDMIOT LEWYM CHWYTEM (L1)":"PICK UP ITEMS WITH LEFT GRIP (L1)";
        s.line[1]=polish?"NACISNIJ KWADRAT, ABY UZYC APTECZKI":"PRESS SQUARE TO USE A MEDKIT";
    }
    if(index==2){
        s.line[0]=polish?"PRZYTRZYMAJ L3, ABY OTWORZYC KOLO":"HOLD L3 TO OPEN THE WEAPON WHEEL";
        s.line[1]=polish?"PORUSZ LEWA DLONIA, ABY WYBRAC SLOT":"MOVE YOUR LEFT HAND TO A SLOT";
        s.line[2]=polish?"PUSC L3, ABY ZATWIERDZIC; R3 ANULUJE":"RELEASE L3 TO EQUIP; R3 CANCELS";
    }
    if(index==3||index==6||index==7){
        s.line[0]=polish?"NACISNIJ TROJKAT, ABY ZWOLNIC MAGAZYNEK":"PRESS TRIANGLE TO RELEASE THE MAGAZINE";
        s.line[1]=polish?"PRAWYM CHWYTEM WEZ NOWY ZZA PRAWEGO BARKU":
            "RIGHT GRIP: GRAB ONE BEHIND RIGHT SHOULDER";
    }
    if(index==4){
        s.line[0]=polish?"NACISNIJ TROJKAT, ABY OTWORZYC BEBEN":"PRESS TRIANGLE TO OPEN THE CYLINDER";
        s.line[2]=polish?"WEZ NOWY BEBEN ZZA PRAWEGO BARKU":
            "GET A FRESH DRUM BEHIND RIGHT SHOULDER";
    }
    if(index==5){
        s.line[0]=polish?"NACISNIJ O, ABY OTWORZYC MENU":"PRESS O TO OPEN THE MENU";
        s.line[1]=polish?"UZYJ LASERA I L2, ABY WYBRAC OPCJE":"AIM THE LASER AND PRESS L2 TO SELECT";
        s.line[2]=polish?"WROC PRZYCISKIEM TROJKAT":"PRESS TRIANGLE TO GO BACK";
    }
    return s;
}

inline const char* LanguageLabel(Language language) {
    return language == Language::Polish ? "POLSKI" : "ENGLISH";
}

} // namespace vrtutorial
