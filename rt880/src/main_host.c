#include "wavex/menu.h"
#include "wavex/radio.h"

#include <stdio.h>

#define RT880_MIN_FREQUENCY_HZ 400000000U
#define RT880_MAX_FREQUENCY_HZ 480000000U
#define RT880_INITIAL_FREQUENCY_HZ 433500000U
#define RT880_DEFAULT_STEP_HZ 12500U

typedef struct {
    wavex_radio_t radio;
    wavex_menu_state_t menu;
    int menu_open;
    int scan_simulated;
} host_app_t;

static void print_frequency(uint32_t frequency_hz)
{
    printf("%u.%06u MHz", (unsigned int)(frequency_hz / 1000000U),
           (unsigned int)(frequency_hz % 1000000U));
}

static void print_radio(const host_app_t *app)
{
    wavex_radio_view_t view;

    if (!wavex_radio_get_view(&app->radio, &view)) {
        puts("Radio state unavailable.");
        return;
    }

    puts("\n========== WaveX RT-880 ==========");
    printf("Screen : %s\n",
           view.screen == WAVEX_RADIO_SCREEN_VFO ? "VFO" : "CHANNELS");
    printf("Freq.  : ");
    print_frequency(view.frequency_hz);
    printf("\nStep   : %u Hz\n", (unsigned int)view.step_hz);

    if (view.has_selected_channel) {
        printf("Canal  : %u/%u - %s\n",
               (unsigned int)(view.selected_channel + 1U),
               (unsigned int)view.channel_count, view.channel_name);
    } else {
        printf("Canal  : aucun canal mémorisé\n");
    }

    printf("Scan   : %s\n", app->scan_simulated ? "simulation active" : "arrêté");
    puts("----------------------------------");
    if (app->menu_open) {
        const wavex_menu_item_t *item = wavex_menu_current_item(&app->menu);
        printf("MENU (niveau %u) : %s\n",
               (unsigned int)(app->menu.depth + 1U),
               item != NULL ? item->label : "(vide)");
        puts("n/p: naviguer | s: ouvrir/valider | b: retour");
    } else if (view.screen == WAVEX_RADIO_SCREEN_VFO) {
        puts("u/d: accord +/- | c: canaux | m: menu | q: quitter");
    } else {
        puts("n/p: canal suivant/precedent | v: VFO | m: menu | q: quitter");
    }
    puts("==================================");
}

static void apply_menu_action(host_app_t *app, wavex_menu_action_t action)
{
    switch (action) {
    case WAVEX_MENU_ACTION_OPEN_VFO:
        app->scan_simulated = 0;
        wavex_radio_show_screen(&app->radio, WAVEX_RADIO_SCREEN_VFO);
        break;
    case WAVEX_MENU_ACTION_OPEN_CHANNELS:
        app->scan_simulated = 0;
        wavex_radio_show_screen(&app->radio, WAVEX_RADIO_SCREEN_CHANNELS);
        break;
    case WAVEX_MENU_ACTION_START_SCAN:
        app->scan_simulated = !app->scan_simulated;
        break;
    case WAVEX_MENU_ACTION_SET_BRIGHTNESS:
        puts("Luminosite : option d'interface a implementer.");
        break;
    case WAVEX_MENU_ACTION_SET_THEME:
        puts("Theme : option d'interface a implementer.");
        break;
    case WAVEX_MENU_ACTION_SHOW_ABOUT:
        puts("WaveX RT-880 host harness - modele logiciel sans pilote materiel.");
        break;
    case WAVEX_MENU_ACTION_NONE:
    default:
        break;
    }
}

static int initialize(host_app_t *app)
{
    size_t menu_count;
    const wavex_menu_item_t *menu_items;

    if (!wavex_radio_init(&app->radio, RT880_MIN_FREQUENCY_HZ,
                          RT880_MAX_FREQUENCY_HZ, RT880_INITIAL_FREQUENCY_HZ,
                          RT880_DEFAULT_STEP_HZ)) {
        return 0;
    }

    (void)wavex_radio_channel_add(&app->radio, "Canal 1", 433500000U, 12500U);
    (void)wavex_radio_channel_add(&app->radio, "Canal 2", 446006250U, 12500U);
    (void)wavex_radio_channel_add(&app->radio, "Canal 3",  446093750U, 12500U);
    (void)wavex_radio_channel_select(&app->radio, 0U);

    menu_items = wavex_menu_default_items(&menu_count);
    wavex_menu_init(&app->menu, menu_items, menu_count);
    app->menu_open = 0;
    app->scan_simulated = 0;
    return 1;
}

int main(void)
{
    host_app_t app = {0};
    int character;

    if (!initialize(&app)) {
        fputs("Unable to initialize the radio model.\n", stderr);
        return 1;
    }

    print_radio(&app);
    while ((character = getchar()) != EOF) {
        if (character == '\n' || character == '\r') {
            continue;
        }
        if (character == 'q') {
            break;
        }

        if (app.menu_open) {
            switch (character) {
            case 'n':
                wavex_menu_move(&app.menu, 1);
                break;
            case 'p':
                wavex_menu_move(&app.menu, -1);
                break;
            case 's':
                (void)wavex_menu_select(&app.menu);
                apply_menu_action(&app, wavex_menu_take_action(&app.menu));
                break;
            case 'b':
                if (!wavex_menu_back(&app.menu)) {
                    app.menu_open = 0;
                }
                break;
            default:
                break;
            }
        } else {
            switch (character) {
            case 'm':
                app.menu_open = 1;
                break;
            case 'u':
                (void)wavex_radio_tune_up(&app.radio);
                break;
            case 'd':
                (void)wavex_radio_tune_down(&app.radio);
                break;
            case 'c':
                wavex_radio_show_screen(&app.radio, WAVEX_RADIO_SCREEN_CHANNELS);
                break;
            case 'v':
                wavex_radio_show_screen(&app.radio, WAVEX_RADIO_SCREEN_VFO);
                break;
            case 'n':
                if (app.radio.screen == WAVEX_RADIO_SCREEN_CHANNELS) {
                    (void)wavex_radio_channel_next(&app.radio);
                }
                break;
            case 'p':
                if (app.radio.screen == WAVEX_RADIO_SCREEN_CHANNELS) {
                    (void)wavex_radio_channel_previous(&app.radio);
                }
                break;
            case 'b':
                app.scan_simulated = 0;
                wavex_radio_show_screen(&app.radio, WAVEX_RADIO_SCREEN_VFO);
                break;
            default:
                break;
            }
        }
        print_radio(&app);
    }

    puts("WaveX RT-880 host harness closed.");
    return 0;
}
