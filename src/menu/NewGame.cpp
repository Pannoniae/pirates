#include "menu/NewGame.h"

#include <ctype.h>
#include <new>

#include "audio/AudioControl.h"
#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "game/GameState.h"
#include "input/Input.h"
#include "menu/IntroScene.h"
#include "menu/PauseMenu.h"
#include "render/FAnimation.h"
#include "render/HudDraw.h"
#include "scene/TownScenery.h"
#include "town/TownScene.h"
#include "ui/FFont.h"
#include "ui/Fonts.h"
#include "ui/FxWidgets.h"

int g_signupCursor = -1;
bool g_signupChoicesEnabled = true;
const char* g_signupBoxOffTexture = "box_off.dds";
const char* g_signupBoxOnTexture = "box_on.dds";
const char* g_signupPortraits[SIGNUP_CHOICE_COUNT][SIGNUP_CHOICE_COUNT] = {
    {
        "signup_pc_difficulty_01_skill_sword.dds",
        "signup_pc_difficulty_01_skill_gunnery.dds",
        "signup_pc_difficulty_01_skill_navigation.dds",
        "signup_pc_difficulty_01_skill_Medicine.dds",
        "signup_pc_difficulty_01_skill_wittandcharm.dds",
    },
    {
        "signup_pc_difficulty_02_skill_sword.dds",
        "signup_pc_difficulty_02_skill_gunnery.dds",
        "signup_pc_difficulty_02_skill_navigation.dds",
        "signup_pc_difficulty_02_skill_Medicine.dds",
        "signup_pc_difficulty_02_skill_wittandcharm.dds",
    },
    {
        "signup_pc_difficulty_03_skill_sword.dds",
        "signup_pc_difficulty_03_skill_gunnery.dds",
        "signup_pc_difficulty_03_skill_navigation.dds",
        "signup_pc_difficulty_03_skill_Medicine.dds",
        "signup_pc_difficulty_03_skill_wittandcharm.dds",
    },
    {
        "signup_pc_difficulty_04_skill_sword.dds",
        "signup_pc_difficulty_04_skill_gunnery.dds",
        "signup_pc_difficulty_04_skill_navigation.dds",
        "signup_pc_difficulty_04_skill_Medicine.dds",
        "signup_pc_difficulty_04_skill_wittandcharm.dds",
    },
    {
        "signup_pc_difficulty_05_skill_sword.dds",
        "signup_pc_difficulty_05_skill_gunnery.dds",
        "signup_pc_difficulty_05_skill_navigation.dds",
        "signup_pc_difficulty_05_skill_Medicine.dds",
        "signup_pc_difficulty_05_skill_wittandcharm.dds",
    },
};
KfmButton* g_pSignupContinueButton;
FFont* g_pSignupFont;
NiTexturePtr g_spSignUpBackground;

// ARGB.
static const unsigned int s_signupTextColour = 0xff3e2816;
static const unsigned int s_signupHighlightColour = 0xffbf8507;
// The text colour at half opacity: a choice that cannot be picked now.
static const unsigned int s_signupDisabledColour = 0x803e2816;
static const unsigned int s_signupNameColour = 0xffc00000;
static const unsigned int s_signupWhite = 0xffffffff;

static const int s_signupAlignLeft = 1;
static const int s_signupAlignCentred = 4;
// The background is drawn under everything else.
static const int s_signupBackgroundFlags = 0x200;
static const int s_signupScreenFlag = 0x1000;

// Sizes in percent.
static const int s_signupHeadingSize = 75;
static const int s_signupChoiceSize = 40;
static const int s_signupNameSize = 120;
static const int s_signupHintSize = 75;
static const int s_signupContinueSize = 67;
// The widest the player's name may be drawn; a longer name is drawn smaller.
static const int s_signupNameMaxWidth = 331;
static const int s_signupHintLineLength = 26;

// The menu font the player's name is drawn in.
static const int s_signupNameFont = 2;

static const int s_signupSoundSelect = 0x35;
static const int s_signupSoundHighlight = 0x36;
static const int s_signupUiSoundHighlight = 4;    // PlayUiSound
static const int s_signupMenuSoundHighlight = 5;  // PlayMenuSound

static const int s_signupKeyUp = INPUT_KEY_VIRTUAL + VK_UP;
static const int s_signupKeyDown = INPUT_KEY_VIRTUAL + VK_DOWN;
static const int s_signupKeyEnter = '\r';
static const int s_signupKeyEscape = 27;
static const int s_signupKeySelect = ' ';
static const int s_nameKeyBackspace = 8;

// Typing a name: the longest name, the cursor's blink, the sounds (PlayMenuSound's, UnkPlaySound1's).
static const int s_nameMaxLength = 25;
static const int s_nameCursorBlinkMs = 250;
static const char* const s_nameCursor = "_";
static const int s_nameMenuSoundKey = 3;
static const int s_nameMenuSoundErase = 4;
static const int s_nameSoundTyped = 0x49;
static const int s_nameSoundDone = 0x2d;
// The typed name on the sheet: where it starts, and the widest it may be drawn before it is drawn smaller.
static const int s_signupNameX = 237;
static const int s_signupNameY = 68;
static const int s_signupTypedNameMaxWidth = 300;

// The ship's name: its dialog under the prompt, in screen units.
static const int s_shipNameTop = 138;
static const int s_shipNameTextY = 150;
static const int s_shipNameMargin = 8;
static const int s_shipNameFrameHeight = 24;
static const unsigned int s_shipNamePromptColour = 0xffffff80;
static const int s_shipNameKeyWaitMs = 250;
static const int s_shipNameKeyPollMs = 10;

static const int s_signupScreenId = 0x80700;
static const int s_signupContinueX = 543;
static const int s_signupContinueY = 408;
static const int s_signupContinueUnk = -10;
static const int MENU_FONT_COUNT = 3;

void DrawSignupHint(int item, bool enteringName)
{
    if (enteringName) {
        g_struct1.SetText("Type your name and press ENTER to continue.");
    } else {
        switch (item) {
            case SI_Difficulty + DIF_Apprentice:
                g_struct1.SetText("The best choice for the new player. Includes numerous play suggestions and milder "
                                  "opponents.");
                break;
            case SI_Difficulty + DIF_Journeyman:
                g_struct1.SetText("Try Journeyman once you've gotten your sea legs. Opponents are tougher and "
                                  "swordfights more decisive.");
                break;
            case SI_Difficulty + DIF_Adventurer:
                g_struct1.SetText("Adventurer is for the experienced pirate. Sea battles are more dangerous and "
                                  "villains more treacherous.");
                break;
            case SI_Difficulty + DIF_Rogue:
                g_struct1.SetText("Only the bold will attempt the Rogue level. Skilled opponents will constantly "
                                  "challenge your command of the seas.");
                break;
            case SI_Difficulty + DIF_Swashbuckler:
                g_struct1.SetText("For the consumate sea-dog, Swashbuckler will test every aspect of your pirating "
                                  "skills!");
                break;
            case SI_Skill + PS_Fencing:
                g_struct1.SetText("Improves your quickness and reflexes during swordfighting.");
                break;
            case SI_Skill + PS_Gunnery:
                g_struct1.SetText("Improves your aim and accuracy during ship battles.");
                break;
            case SI_Skill + PS_Navigation:
                g_struct1.SetText("Improves your seamanship and helps in sailing against the wind.");
                break;
            case SI_Skill + PS_Medicine:
                g_struct1.SetText("Improves your health and extends your career as a pirate.");
                break;
            case SI_Skill + PS_Romance:
                g_struct1.SetText("Very useful when romancing the lovely local governors' daughters.");
                break;
            case SI_Era + 0:
                g_struct1.SetText("After the 1590s the Spanish Empire begins a slow slide into decay and chaos, both "
                                  "militarily and economically. ");
                g_struct1.AppendText("Conversely, England and France are growing, vital nations. ");
                g_struct1.AppendText("The reputed riches, pleasant climate, and emptiness of the Americas all beckon, "
                                     "and a miscellaneous assortment of Frenchmen and Englishmen start new colonial "
                                     "ventures.");
                break;
            case SI_Era + 1:
                g_struct1.SetText("The new colonial ports are a godsend to privateers, who now have legal employ "
                                  "thanks to renewed warfare in Europe. ");
                g_struct1.AppendText("Pinnaces and barques with piratical intent are everywhere in the Caribbean. "
                                     "Spanish strength continues to wane, especially at sea. ");
                g_struct1.AppendText("A well outfitted force can even attempt to capture the treasure fleet on the "
                                     "high seas.");
                break;
            case SI_Era + 2:
                g_struct1.SetText("Opportunities abound and success awaits. ");
                g_struct1.AppendText("Spain is almost always at war with somebody, and not uncommonly with everybody! ");
                g_struct1.AppendText("Since Spanish military power is a joke, the opportunities for plunder are "
                                     "legion. ");
                g_struct1.AppendText("After a rich cruise against the hapless Spanish, no voyage is complete without "
                                     "a wild party at Tortuga, Barbados, or Curacao!");
                break;
            case SI_Era + 3:
                g_struct1.SetText("This era is sometimes called the \"Golden Age of Buccaneering.\" ");
                g_struct1.AppendText("There's plenty of warfare to legalize your actions, and a plethora of rich "
                                     "Spanish and non-Spanish ports to either raid or use as bases, as you prefer. ");
                g_struct1.AppendText("Because of her military weakness, Spain's ships and towns are the popular "
                                     "target for buccaneers and pirates of all nationalities.");
                break;
            case SI_Era + 4:
                g_struct1.SetText("Prospects in this era appear as good as the 1660s and 1670s. ");
                g_struct1.AppendText("However pirate-hunting warships appear more frequently, while the non-Spanish "
                                     "ports are larger and better fortified. ");
                g_struct1.AppendText("Take advantage of pirate amnesties when offered, so you are prepared for a "
                                     "sudden outbreak of peace.");
                break;
            default:
                g_strBuffer[0] = '\0';
                return;
        }
    }
    if (g_strBuffer[0] != '\0') {
        g_unkDisplayedMessage = s_signupHintSize;
        WordWrap(s_signupHintLineLength, 0);
        int scale = g_windowWidth * g_unkDisplayedMessage / 1024;
        g_pCurrentFont = WorldLabelManager;
        float textHeight = (float)MeasureTextHeight(g_strBuffer, WorldLabelManager);
        int frameHeight = 24 - (int)((textHeight * g_windowHeight3 / g_windowHeight + 2.0f) * scale * -0.01f);
        int top = g_windowHeight2 - frameHeight - 16;
        DrawDialogFrame(176, frameHeight, 8, top);
        DrawHudText(NULL, g_strBuffer, 16, top + 12, g_unkDisplayedMessage, s_signupWhite, s_signupAlignLeft, -1, 0);
    }
}

// Positions are in 1024 x 768 screen units.
void DrawSignupSheet(bool enteringName)
{
    kRegionN = 0;
    kHudQuad(g_spSignUpBackground, 0, 0, 1024, 768, 0, 0, g_windowWidth2, g_windowHeight2, s_signupWhite,
             s_signupBackgroundFlags);
    g_screenId |= s_signupScreenFlag;
    int portraitWidth = 256;
    int portraitHeight = 512;
    NiTexture* portrait =
        FUN_004cddf0(g_signupPortraits[g_difficulty][g_playerSkill], 0, 0, &portraitWidth, &portraitHeight);
    kHudQuad(portrait, 0, 0, portraitWidth, portraitHeight, 21, 34, 160, 320, s_signupWhite, 0);
    g_struct1.SetText("Crew Signups");
    DrawHudText(g_pSignupFont, g_strBuffer, 398, 20, 100, s_signupTextColour, s_signupAlignCentred, -1, 0);
    g_struct1.SetText("Name: ");
    DrawHudText(g_pSignupFont, g_strBuffer, 237, 61, s_signupHeadingSize, s_signupTextColour, s_signupAlignLeft, -1,
                0);
    if (!enteringName) {
        g_unkDisplayedMessage = s_signupHeadingSize;
        int nameX = (int)MeasureTextScaled(g_pSignupFont, g_strBuffer);
        int nameY = 68;
        g_unkDisplayedMessage = s_signupNameSize;
        while ((int)MeasureTextScaled(g_fonts[s_signupNameFont], g_playerName.text.m_chars) > s_signupNameMaxWidth) {
            g_unkDisplayedMessage = g_unkDisplayedMessage * 9 / 10;
            nameY = (nameY | 1) + 2;
        }
        DrawHudText(g_fonts[s_signupNameFont], g_playerName.text.m_chars, nameX + 237, nameY, g_unkDisplayedMessage,
                    s_signupNameColour, s_signupAlignLeft, -1, 0);
    }
    if (g_signupChoicesEnabled) {
        g_struct1.SetText("Experience");
        unsigned int headingColour = enteringName ? s_signupDisabledColour : s_signupTextColour;
        DrawHudText(g_pSignupFont, g_strBuffer, 237, 91, s_signupHeadingSize, headingColour, s_signupAlignLeft, -1, 0);
        int i = 0;
        for (int y = 126; y < 206; y += 16) {
            g_struct1.SetText("@DIFFICULTY", i);
            unsigned int colour = s_signupTextColour;
            if (g_signupCursor == SI_Difficulty + i) {
                colour = s_signupHighlightColour;
            }
            if (enteringName) {
                colour = s_signupDisabledColour;
            }
            DrawHudText(g_pSignupFont, g_strBuffer, 270, y - 3, s_signupChoiceSize, colour, s_signupAlignLeft, -1, 0);
            int boxWidth = 32;
            int boxHeight = 32;
            NiTexture* box = FUN_004cddf0(g_signupBoxOffTexture, 0, 0, &boxWidth, &boxHeight);
            kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16, colour, 0);
            if (g_difficulty == i) {
                boxWidth = 32;
                boxHeight = 32;
                box = FUN_004cddf0(g_signupBoxOnTexture, 0, 0, &boxWidth, &boxHeight);
                kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16,
                         colour != s_signupDisabledColour ? s_signupWhite : s_signupDisabledColour, 0);
            }
            if (colour != s_signupDisabledColour) {
                AddClickRegion(SI_Difficulty + i, 250, y, 370, y + 16);
            }
            ++i;
        }
        g_struct1.SetText("Skill");
        DrawHudText(g_pSignupFont, g_strBuffer, 237, 213, s_signupHeadingSize, headingColour, s_signupAlignLeft, -1,
                    0);
        i = 0;
        for (int y = 248; y < 328; y += 16) {
            g_struct1.SetText("@SPECIALSKILL", i);
            unsigned int colour = s_signupTextColour;
            if (g_signupCursor == SI_Skill + i) {
                colour = s_signupHighlightColour;
            }
            if (enteringName) {
                colour = s_signupDisabledColour;
            }
            DrawHudText(g_pSignupFont, g_strBuffer, 270, y - 3, s_signupChoiceSize, colour, s_signupAlignLeft, -1, 0);
            int boxWidth = 32;
            int boxHeight = 32;
            NiTexture* box = FUN_004cddf0(g_signupBoxOffTexture, 0, 0, &boxWidth, &boxHeight);
            kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16, colour, 0);
            if (g_playerSkill == i) {
                boxWidth = 32;
                boxHeight = 32;
                box = FUN_004cddf0(g_signupBoxOnTexture, 0, 0, &boxWidth, &boxHeight);
                kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16,
                         colour != s_signupDisabledColour ? s_signupWhite : s_signupDisabledColour, 0);
            }
            if (colour != s_signupDisabledColour) {
                AddClickRegion(SI_Skill + i, 250, y, 400, y + 16);
            }
            ++i;
        }
        g_struct1.SetText("Start Date");
        DrawHudText(g_pSignupFont, g_strBuffer, 237, 334, s_signupHeadingSize, headingColour, s_signupAlignLeft, -1,
                    0);
        i = 0;
        for (int y = 369; y < 449; y += 16) {
            g_struct1.SetText("@ERAS", i);
            unsigned int colour = s_signupTextColour;
            if (g_signupCursor == SI_Era + i) {
                colour = s_signupHighlightColour;
            }
            if (enteringName || g_difficulty == DIF_Apprentice) {
                colour = s_signupDisabledColour;
            }
            DrawHudText(g_pSignupFont, g_strBuffer, 270, y - 3, s_signupChoiceSize, colour, s_signupAlignLeft, -1, 0);
            if (colour != s_signupDisabledColour) {
                AddClickRegion(SI_Era + i, 250, y, 510, y + 16);
            }
            bool ticked = g_eraStartYear == i;
            if (g_difficulty == DIF_Apprentice) {
                ticked = i == SIGNUP_APPRENTICE_ERA;
            }
            int boxWidth = 32;
            int boxHeight = 32;
            NiTexture* box = FUN_004cddf0(g_signupBoxOffTexture, 0, 0, &boxWidth, &boxHeight);
            kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16, colour, 0);
            if (ticked) {
                boxWidth = 32;
                boxHeight = 32;
                box = FUN_004cddf0(g_signupBoxOnTexture, 0, 0, &boxWidth, &boxHeight);
                kHudQuad(box, 0, 0, boxWidth, boxHeight, 250, y, 16, 16,
                         colour != s_signupDisabledColour ? s_signupWhite : s_signupDisabledColour, 0);
            }
            ++i;
        }
    }
    DrawSignupHint(g_signupCursor, enteringName);
    AddClickRegion(SI_Continue, 522, 388, 564, 428);
    if (HitTestClickRegions(kCursorX, kCursorY) == SI_Continue) {
        g_struct1.SetText("Continue");
        g_unkDisplayedMessage = s_signupContinueSize;
        DrawHudText(NULL, g_strBuffer, 523, 388, s_signupContinueSize, s_signupTextColour, s_signupAlignCentred, -1,
                    0);
    }
}

bool ChooseSignupOptions()
{
    FlushInput();
    int lastCursorX = -1;
    int lastCursorY = -1;
    int key;
    do {
        DrawSignupSheet(false);
        if (lastCursorX == -1 || lastCursorX != kCursorX || lastCursorY != kCursorY) {
            lastCursorX = kCursorX;
            lastCursorY = kCursorY;
            int hovered = HitTestClickRegions(lastCursorX, lastCursorY);
            if (hovered != g_signupCursor) {
                g_signupCursor = hovered;
                if (hovered != -1) {
                    FUN_004889c0(&g_menuHighlightSound, s_signupSoundHighlight, -1, -1, -1, -1.0f, -1);
                }
            }
        }
        FUN_004d0cd0(0, 0.0f, 0);
        key = GetInput("Menu");
        if (key == INPUT_KEY_REGION + SI_Continue) {
            key = s_signupKeyEnter;
            FUN_00506040(g_pSignupContinueButton->animation, 3, 1.0f, 1, 0, 1.0f);
            FUN_00505fc0(g_pSignupContinueButton->animation, 0, 1.0f, 1, 0.0f, 1.0f);
        } else if (MOUSE_MODE == 1) {
            key = s_signupKeySelect;
        }
        if (key == s_signupKeySelect) {
            if (g_signupCursor >= SI_Difficulty && g_signupCursor < SI_Skill) {
                g_difficulty = g_signupCursor - SI_Difficulty;
            } else if (g_signupCursor >= SI_Skill && g_signupCursor < SI_Era) {
                g_playerSkill = (ePlayerSkill)(g_signupCursor - SI_Skill);
            } else if (g_signupCursor >= SI_Era && g_signupCursor < SI_EraEnd && g_difficulty != DIF_Apprentice) {
                g_eraStartYear = g_signupCursor - SI_Era;
            } else {
                continue;
            }
            FUN_004889c0(&g_menuSelectSound, s_signupSoundSelect, -1, -1, -1, -1.0f, -1);
        } else if (key == s_signupKeyUp) {
            if (g_signupCursor == -1) {
                if (g_difficulty == DIF_Apprentice) {
                    g_signupCursor = SI_Era - 1;
                    FUN_004889c0(&g_menuHighlightSound, s_signupSoundHighlight, -1, -1, -1, -1.0f, -1);
                } else {
                    g_signupCursor = SI_EraEnd - 1;
                    FUN_004889c0(&g_menuHighlightSound, s_signupSoundHighlight, -1, -1, -1, -1.0f, -1);
                }
            } else if (g_signupCursor > 0) {
                g_signupCursor--;
                PlayUiSound(s_signupUiSoundHighlight);
            }
        } else if (key == s_signupKeyDown) {
            int last = g_difficulty == DIF_Apprentice ? SI_Era - 1 : SI_EraEnd - 1;
            if (g_signupCursor < last) {
                g_signupCursor++;
                PlayMenuSound(s_signupMenuSoundHighlight);
            }
        } else if (key == s_signupKeyEscape || key == s_signupKeyEnter) {
            break;
        }
    } while (!g_bQuitting);
    return key != s_signupKeyEscape;
}

bool TrimNameToFit(String* name)
{
    int maxWidth = g_windowWidth2 / 4;
    bool fitted = true;
    g_unkDisplayedMessage = 100;
    while (name->Length() != 0) {
        if (name->Length() <= s_nameMaxLength && (int)MeasureTextScaled(NULL, name->m_chars) <= maxWidth) {
            break;
        }
        name->Delete(name->Length() - 1, 1);
        fitted = false;
    }
    return fitted;
}

void EnterPlayerName()
{
    String saved(g_playerName.text.m_chars);
    FlushInput();
    bool cursorShown = true;
    String name(g_playerName.text.m_chars);
    int startMs = GetElapsedTimeMs();
    int key;
    do {
        DrawSignupSheet(true);
        g_unkDisplayedMessage = s_signupHeadingSize;
        g_struct1.SetText("Name: ");
        int x = s_signupNameX + (int)MeasureTextScaled(g_pSignupFont, g_strBuffer);
        int y = s_signupNameY;
        g_unkDisplayedMessage = s_signupNameSize;
        while ((int)MeasureTextScaled(g_fonts[s_signupNameFont], name.m_chars) > s_signupTypedNameMaxWidth) {
            g_unkDisplayedMessage = g_unkDisplayedMessage * 9 / 10;
            y = (y | 1) + 2;
        }
        if (cursorShown) {
            name.Append(s_nameCursor, 1);
            DrawHudText(g_fonts[s_signupNameFont], name.m_chars, x, y, g_unkDisplayedMessage, s_signupNameColour,
                        s_signupAlignLeft, -1, 0);
            string_trimEndChar(&name, s_nameCursor[0]);
        } else {
            DrawHudText(g_fonts[s_signupNameFont], name.m_chars, x, y, g_unkDisplayedMessage, s_signupNameColour,
                        s_signupAlignLeft, -1, 0);
        }
        cursorShown = ((int)(GetElapsedTimeMs() - startMs) / s_nameCursorBlinkMs & 1) != 0;
        FUN_004d0cd0(0, 0.0f, 0);
        key = GetInput("Menu");
        if (key == INPUT_KEY_REGION + SI_Continue) {
            FUN_00506040(g_pSignupContinueButton->animation, 3, 1.0f, 1, 0, 1.0f);
            FUN_00505fc0(g_pSignupContinueButton->animation, 0, 1.0f, 1, 0.0f, 1.0f);
            goto finish;
        }
        if (key > 0 && key < INPUT_KEY_VIRTUAL) {
            int sound;
            if (key == s_signupKeyEscape) {
                sound = s_nameMenuSoundErase;
                name.Clear();
                cursorShown = true;
            } else if (key == s_nameKeyBackspace) {
                sound = s_nameMenuSoundErase;
                name = name.Left(name.Length() - 1);
                cursorShown = true;
            } else if (key == s_signupKeyEnter) {
            finish:
                string_trimStart(&name);
                string_trimEnd(&name);
                if (name.Length() != 0) {
                    break;
                }
                sound = s_nameMenuSoundKey;
                name = saved;
                key = 0;
            } else {
                sound = s_nameMenuSoundKey;
                if ((key >= -128 && isalnum((unsigned char)key)) || key == ' ') {
                    name.AppendChar((char)key);
                    if (TrimNameToFit(&name)) {
                        UnkPlaySound1(0, -1, -1, s_nameSoundTyped, -1, -1, -1.0f);
                        cursorShown = true;
                        continue;
                    }
                }
            }
            PlayMenuSound(sound);
        }
    } while (key != s_signupKeyEnter && !g_bQuitting);
    UnkPlaySound1(0, -1, -1, s_nameSoundDone, -1, -1, -1.0f);
    string_trimStart(&name);
    string_trimEnd(&name);
    if (name.Length() != 0) {
        g_playerName.text = name.m_chars;
    }
}

void EnterShipName(int shipIndex)
{
    int key = 0;
    FlushInput();
    int width = 0;
    int height = 0;
    NiTexturePtr background = FUN_004cddf0("pauseMenuBG.dds", 0, 0, &width, &height);
    bool cursorShown = true;
    String name(g_playerShipNames[shipIndex].text.m_chars);
    String saved(name);
    ship* pShip = &g_ships[shipIndex];
    do {
        // The backdrop is the top left 1024 x 768 (or 512 x 384) of its texture.
        if (width == 1024) {
            height = 768;
        } else if (width == 512) {
            height = 384;
        }
        kHudQuad(background, 0, 0, width, height, 0, 0, g_windowWidth2, g_windowHeight2, s_signupWhite, 0);
        g_struct1.SetText("Name your @SHIPTYPE:  ", (int)pShip->type);
        float promptWidth = (float)MeasureTextScaled(NULL, g_strBuffer);
        int frameWidth = g_windowWidth2 / 4 + (int)MeasureTextScaled(NULL, s_nameCursor) + (int)promptWidth;
        int halfWidth = frameWidth / 2;
        DrawDialogFrame(frameWidth + 2 * s_shipNameMargin,
                        s_shipNameFrameHeight + (int)GetHudTextHeight(NULL, NULL),
                        g_windowWidth2 / 2 - halfWidth - s_shipNameMargin, s_shipNameTop);
        DrawHudText(NULL, g_strBuffer, g_windowWidth2 / 2 - halfWidth, s_shipNameTextY, 100, s_shipNamePromptColour,
                    s_signupAlignLeft, -1, 0);
        if (cursorShown) {
            name.Append(s_nameCursor, 1);
            DrawHudText(NULL, name.m_chars,
                        g_windowWidth2 / 2 + (int)MeasureTextScaled(NULL, g_strBuffer) - halfWidth, s_shipNameTextY,
                        100, s_signupWhite, s_signupAlignLeft, -1, 0);
            string_trimEndChar(&name, s_nameCursor[0]);
        } else {
            DrawHudText(NULL, name.m_chars,
                        g_windowWidth2 / 2 + (int)MeasureTextScaled(NULL, g_strBuffer) - halfWidth, s_shipNameTextY,
                        100, s_signupWhite, s_signupAlignLeft, -1, 0);
        }
        cursorShown = !cursorShown;
        FUN_004d0cd0(0, 0.0f, 0);
        int waitStartMs = GetElapsedTimeMs();
        while (!g_bQuitting) {
            key = GetInput("Menu");
            if (key != 0) {
                break;
            }
            if ((int)(GetElapsedTimeMs() - waitStartMs) >= s_shipNameKeyWaitMs) {
                break;
            }
            Sleep(s_shipNameKeyPollMs);
        }
        if (key > 0 && key < INPUT_KEY_VIRTUAL) {
            int sound;
            if (key == s_signupKeyEscape) {
                sound = s_nameMenuSoundErase;
                name.Clear();
                cursorShown = true;
            } else if (key == s_nameKeyBackspace) {
                sound = s_nameMenuSoundErase;
                name = name.Left(name.Length() - 1);
                cursorShown = true;
            } else if (key == s_signupKeyEnter) {
                string_trimStart(&name);
                string_trimEnd(&name);
                if (name.Length() != 0) {
                    break;
                }
                sound = s_nameMenuSoundKey;
                name = saved;
                key = 0;
            } else {
                sound = s_nameMenuSoundKey;
                if ((key >= -128 && isalnum((unsigned char)key)) || key == ' ') {
                    name.AppendChar((char)key);
                    if (TrimNameToFit(&name)) {
                        sound = s_nameMenuSoundErase;
                        cursorShown = true;
                    }
                }
            }
            PlayMenuSound(sound);
        }
    } while (key != s_signupKeyEnter && !g_bQuitting);
    UnkPlaySound1(0, -1, -1, s_nameSoundDone, -1, -1, -1.0f);
    string_trimStart(&name);
    string_trimEnd(&name);
    g_playerShipNames[shipIndex].text = name.m_chars;
    g_playerShipNames[shipIndex].gender = 0;
    g_playerShipNames[shipIndex].plural = 0;
    background = NULL;
}

void BeginSignupSheet()
{
    int width = 0;
    int height = 0;
    g_spSignUpBackground = FUN_004cddf0("signUp_BG.dds", 0, 0, &width, &height);
    g_pFxWidgetLibrary = new FxWidgetLibrary;
    g_pFxWidgetLibrary->m_widgets = g_pPauseMenu->m_widgets;
    g_pSignupContinueButton = AddPauseMenuButton(g_pPauseMenu, SIGNUP_CONTINUE_BUTTON, "Continue",
                                                 "button_continueExit.kfm", s_signupContinueX, s_signupContinueY,
                                                 s_signupContinueUnk);
    PushScreenState(s_signupScreenId);
    for (int i = 0; i < MENU_FONT_COUNT; ++i) {
        LoadMenuFont(i);
    }
    g_pSignupFont = new FFont;
    FUN_00508670(g_pSignupFont, "signupfont_48pt.fnt");
    g_pSignupFont->m_unk64 = g_pUnkFontSource->Unk1(2, 0);
    g_signupChoicesEnabled = FUN_004b04e0() != 0;
}

void EndSignupSheet()
{
    PopScreenState();
    RemovePauseMenuButton(g_pPauseMenu, SIGNUP_CONTINUE_BUTTON);
    if (g_pFxWidgetLibrary != NULL) {
        delete g_pFxWidgetLibrary;
        g_pFxWidgetLibrary = NULL;
    }
    if (g_pSignupFont != NULL) {
        delete g_pSignupFont;
        g_pSignupFont = NULL;
    }
    FreeMenuFonts();
    g_spSignUpBackground = NULL;
}

void RunSignupSheet()
{
    BeginSignupSheet();
    g_difficulty = DIF_Apprentice;
    g_playerSkill = PS_Fencing;
    g_eraStartYear = SIGNUP_APPRENTICE_ERA;
    do {
        EnterPlayerName();
    } while (g_signupChoicesEnabled && !ChooseSignupOptions());
    int era = SIGNUP_APPRENTICE_ERA;
    if (g_difficulty != DIF_Apprentice) {
        era = g_eraStartYear;
    }
    g_eraStartYear = SIGNUP_FIRST_YEAR + era * SIGNUP_ERA_YEARS;
    EndSignupSheet();
}
