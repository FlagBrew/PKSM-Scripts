/*
 * Yancy/Curtis Quest Editor for Pokemon Black 2 and White 2.
 *
 * Based on reverse engineering of the EU Black 2 ROM
 *
 * Direct appointment scheduling uses the game's original
 * Ferris wheel event without injecting Pokemon or patching ROM code.
 */

#include <pksm.h>
#include <stdio.h>
#include <string.h>

#define CALL_COUNT       0x23BB9
#define CONTACT_ENABLED  0x23BC1
#define PENDING_EVENT    0x23BC4
#define EVENT_FLAGS      0x23BC5
#define LAST_SPECIES     0x23BC6
#define TRADE_INDEX      0x20212

#define MAX_CALLS        51
#define TRADE_EVENT      2
#define TRADE_COUNT      12
#define COOLDOWN_MASK    0x01

int main(int argc, char **argv)
{
    unsigned char version = *argv[0];

    char *options[] = {
        "Schedule Next Trade",
        "Choose and Schedule Trade",
        "Skip Phone Calls",
        "Reset Event Cooldown",
        "View Quest Status",
        "Exit"
    };

    char *trades[] = {
        "Meowth", "Wobbuffet", "Ralts", "Shieldon",
        "Rhyhorn", "Shellos (West)", "Mawile", "Spiritomb",
        "Snorlax", "Teddiursa", "Spinda", "Togepi", "Cancel"
    };

    int choice;
    int trade;
    int pending;
    int calls;
    int index;
    unsigned char flags;
    char message[256] = {0};

    if (version != 22 && version != 23)
    {
        gui_warn("This script requires Black 2 or White 2.");
        return 0;
    }

    /* Curtis trades with female protagonists. */
    if (sav_get_value(SAV_GENDER) == 1)
    {
        trades[0] = "Mankey";
        trades[3] = "Cranidos";
        trades[5] = "Shellos (East)";
        trades[6] = "Sableye";
        trades[9] = "Phanpy";
    }

    do
    {
        choice = gui_menu_10x2(
            "Yancy/Curtis Quest Editor", 6, options);

        if (choice < 0 || choice >= 5)
        {
            break;
        }

        pending = sav_get_byte(PENDING_EVENT, 0);
        calls = sav_get_byte(CALL_COUNT, 0);
        flags = sav_get_byte(EVENT_FLAGS, 0);
        index = sav_get_short(TRADE_INDEX, 0);

        /* Schedule the next trade appointment. */
        if (choice == 0)
        {
            if (pending == TRADE_EVENT)
            {
                gui_warn("An appointment is already scheduled.");
            }
            else if (pending != 0)
            {
                gui_warn("Another quest event is pending.");
            }
            else if (index < 0 || index >= TRADE_COUNT)
            {
                gui_warn("Invalid trade index.");
            }
            else
            {
                memset(message, 0, sizeof(message));

                sprintf(message,
                    "Schedule a trade for %s?",
                    trades[index]);

                if (gui_choice(message))
                {
                    sav_set_byte(TRADE_EVENT, PENDING_EVENT, 0);

                    gui_warn(
                        "Appointment scheduled!\n"
                        "Visit the Nimbasa City Ferris wheel.\n"
                        "Trading requires entering the Hall of Fame.");
                }
            }
        }

        /* Select a Pokemon and schedule its trade. */
        else if (choice == 1)
        {
            if (pending != 0 && pending != TRADE_EVENT)
            {
                gui_warn("Another quest event is pending.");
            }
            else
            {
                trade = gui_menu_10x2(
                    "Choose Trade Pokemon", 13, trades);

                if (trade >= 0 && trade < TRADE_COUNT)
                {
                    memset(message, 0, sizeof(message));

                    sprintf(message,
                        "Schedule a trade for %s?",
                        trades[trade]);

                    if (gui_choice(message))
                    {
                        sav_set_short(trade, TRADE_INDEX, 0);
                        sav_set_byte(TRADE_EVENT, PENDING_EVENT, 0);

                        memset(message, 0, sizeof(message));

                        sprintf(message,
                            "%s selected!\n"
                            "Visit the Nimbasa City Ferris wheel.\n"
                            "Trading requires entering the Hall of Fame.",
                            trades[trade]);

                        gui_warn(message);
                    }
                }
            }
        }

        /* Skip the original phone call progression. */
        else if (choice == 2)
        {
            if (calls == MAX_CALLS)
            {
                gui_warn("Phone call progression already complete.");
            }
            else if (calls < 0 || calls > MAX_CALLS)
            {
                gui_warn("Invalid phone call count.");
            }
            else if (calls < 10 ||
                     sav_get_byte(CONTACT_ENABLED, 0) != 1)
            {
                gui_warn("Return the Lost Xtransceiver first.");
            }
            else if (pending != 0)
            {
                gui_warn("Complete the pending event first.");
            }
            else if (gui_choice("Set phone call count to 51?"))
            {
                sav_set_byte(MAX_CALLS, CALL_COUNT, 0);

                gui_warn("Phone calls skipped.");
            }
        }

        /* Clear only the special event cooldown bit. */
        else if (choice == 3)
        {
            if (pending != 0)
            {
                gui_warn("Complete the pending event first.");
            }
            else if (!(flags & COOLDOWN_MASK))
            {
                gui_warn("The cooldown is already inactive.");
            }
            else if (gui_choice("Reset special event cooldown?"))
            {
                sav_set_byte(
                    flags & ~COOLDOWN_MASK, EVENT_FLAGS, 0);

                gui_warn("Cooldown reset.");
            }
        }

        /* Display quest information without editing. */
        else if (choice == 4)
        {
            memset(message, 0, sizeof(message));

            sprintf(message,
                "Phone calls: %d/51\n"
                "Contact enabled: %d\n"
                "Pending event: %d\n"
                "Cooldown: %s\n"
                "Next Pokemon: %s\n"
                "Last given species: %d",
                calls,
                sav_get_byte(CONTACT_ENABLED, 0),
                pending,
                (flags & COOLDOWN_MASK) ? "Active" : "Inactive",
                (index >= 0 && index < TRADE_COUNT)
                    ? trades[index] : "Unknown",
                sav_get_short(LAST_SPECIES, 0));

            gui_warn(message);
        }

        memset(message, 0, sizeof(message));

    } while (choice != 5);

    return 0;
}