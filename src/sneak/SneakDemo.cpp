#include "sneak/SneakDemo.h"

#include "core/TextFormat.h"
#include "game/GameGlobals.h"
#include "sneak/SneakAroundTown.h"
#include "ui/MessageBox.h"

int RunSneakDemo()
{
    g_textFormatter.SetText("Escape From Cartagena Prison!\n\nUse arrow keys to turn/move.\nUse shift-arrow to run.\n"
                            "Avoid the guard lanterns!\nGet out of town!\n");
    g_textFormatter.AppendText("Choose difficulty:\n Argh (sneak in)\n Aaargh! (sneak out)\n Aaaaargh!!!\n");
    int choice = ShowMessageBox(g_hudWidth / 2 + 24, g_hudHeight / 4, "hostage.pcx", 0,
                                (unsigned long)-1, NULL, NULL, -1, 0, 0);
    g_difficulty = choice;
    if (choice != -1) {
        // The odd choices sneak out of town.
        choice = SneakAroundTown(SNEAK_TEST_TOWN, NAT_Spanish, 0, choice & 1);
    }
    return choice;
}
