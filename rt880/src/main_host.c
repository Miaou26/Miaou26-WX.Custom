#include "wavex/config.h"
#include "wavex/bands.h"
#include "wavex/diagnostics.h"
#include "wavex/hal.h"
#include "wavex/hal_host.h"
#include "wavex/menu.h"
#include "wavex/radio.h"

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RT880_MIN_FREQUENCY_HZ WAVEX_VHF_MIN_FREQUENCY_HZ
#define RT880_MAX_FREQUENCY_HZ WAVEX_UHF_MAX_FREQUENCY_HZ
#define RT880_INITIAL_FREQUENCY_HZ 433500000U
#define RT880_DEFAULT_STEP_HZ 12500U
#define RT880_CONFIG_PATH "wavex_rt880.cfg"

typedef struct {
    wavex_radio_t radio;
    wavex_hal_t hal;
    wavex_hal_host_context_t hal_host;
    wavex_storage_t storage;
    wavex_diagnostics_t diagnostics;
    wavex_menu_state_t menu;
    int menu_open;
    int scan_simulated;
    unsigned int brightness;
    int dark_theme;
} host_app_t;


static const char *log_level_name(wavex_log_level_t level)
{
    switch (level) {
    case WAVEX_LOG_WARNING: return "WARN";
    case WAVEX_LOG_ERROR: return "ERROR";
    case WAVEX_LOG_INFO:
    default: return "INFO";
    }
}

static const char *event_name(wavex_event_code_t code)
{
    switch (code) {
    case WAVEX_EVENT_STARTUP: return "startup";
    case WAVEX_EVENT_CONFIG_LOADED: return "config-loaded";
    case WAVEX_EVENT_CONFIG_DEFAULTS: return "config-defaults";
    case WAVEX_EVENT_CONFIG_SAVED: return "config-saved";
    case WAVEX_EVENT_CONFIG_SAVE_FAILED: return "config-save-failed";
    case WAVEX_EVENT_VFO_TUNED: return "vfo-tuned";
    case WAVEX_EVENT_CHANNEL_ADDED: return "channel-added";
    case WAVEX_EVENT_CHANNEL_UPDATED: return "channel-updated";
    case WAVEX_EVENT_CHANNEL_DELETED: return "channel-deleted";
    case WAVEX_EVENT_CHANNEL_SELECTED: return "channel-selected";
    case WAVEX_EVENT_MENU_ACTION: return "menu-action";
    case WAVEX_EVENT_SCAN_TOGGLED: return "scan-toggled";
    case WAVEX_EVENT_DISPLAY_CHANGED: return "display-changed";
    default: return "unknown";
    }
}

static void show_diagnostics(const wavex_diagnostics_t *diagnostics)
{
    size_t i;
    size_t count = wavex_diagnostics_count(diagnostics);
    wavex_log_entry_t entry;

    printf("\n--- Journal diagnostique (%u/%u) ---\n",
           (unsigned int)count, (unsigned int)WAVEX_DIAGNOSTICS_CAPACITY);
    for (i = 0U; i < count; ++i) {
        if (wavex_diagnostics_get(diagnostics, i, &entry)) {
            printf("#%lu %-5s %-20s valeur=%ld\n",
                   (unsigned long)entry.sequence, log_level_name(entry.level),
                   event_name(entry.code), (long)entry.value);
        }
    }
    puts("------------------------------------");
}

static void print_frequency(uint32_t frequency_hz)
{
    printf("%u.%06u MHz", (unsigned int)(frequency_hz / 1000000U),
           (unsigned int)(frequency_hz % 1000000U));
}

static void print_radio(host_app_t *app)
{
    wavex_radio_view_t view;

    if (!wavex_radio_get_view(&app->radio, &view)) {
        puts("Radio state unavailable.");
        return;
    }

    if (!app->hal.display_present(app->hal.context, &view, app->brightness,
                                  app->dark_theme != 0)) {
        puts("HAL display callback failed.");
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
    printf("Ecran  : luminosite %u/10 | theme %s\n", app->brightness,
           app->dark_theme ? "sombre" : "clair");
    puts("----------------------------------");
    if (app->menu_open) {
        const wavex_menu_item_t *item = wavex_menu_current_item(&app->menu);
        printf("MENU (niveau %u) : %s\n",
               (unsigned int)(app->menu.depth + 1U),
               item != NULL ? item->label : "(vide)");
        puts("n/p: naviguer | s: ouvrir/valider | b: retour");
    } else if (view.screen == WAVEX_RADIO_SCREEN_VFO) {
        puts("u/d: accord +/- | c: canaux | e: gerer memoires | m: menu | l: journal | q: quitter");
    } else {
        puts("n/p: canal suivant/precedent | e: gerer memoires | v: VFO | m: menu | l: journal | q: quitter");
    }
    puts("==================================");
}

static char *next_field(char **cursor)
{
    char *field;
    char *separator;

    if (cursor == NULL || *cursor == NULL) {
        return NULL;
    }
    field = *cursor;
    separator = strchr(field, '|');
    if (separator != NULL) {
        *separator = '\0';
        *cursor = separator + 1;
    } else {
        *cursor = NULL;
    }
    return field;
}

static int parse_index(const char *text, size_t *index)
{
    char *end;
    unsigned long value;

    if (text == NULL || index == NULL || *text == '\0') {
        return 0;
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || value == 0UL ||
        value > WAVEX_CHANNEL_MAX_COUNT) {
        return 0;
    }
    *index = (size_t)(value - 1UL);
    return 1;
}

static int parse_frequency(const char *text, uint32_t *frequency_hz)
{
    char *end;
    double mhz;
    double hz;

    if (text == NULL || frequency_hz == NULL || *text == '\0') {
        return 0;
    }
    errno = 0;
    mhz = strtod(text, &end);
    if (errno != 0 || *end != '\0' || !(mhz >= 136.0 && mhz <= 480.0)) {
        return 0;
    }
    hz = mhz * 1000000.0 + 0.5;
    *frequency_hz = (uint32_t)hz;
    return wavex_frequency_is_supported(*frequency_hz) ? 1 : 0;
}

static int parse_step(const char *text, uint32_t *step_hz)
{
    char *end;
    unsigned long value;

    if (text == NULL || step_hz == NULL || *text == '\0') {
        return 0;
    }
    errno = 0;
    value = strtoul(text, &end, 10);
    if (errno != 0 || *end != '\0' || value == 0UL ||
        value > UINT32_MAX) {
        return 0;
    }
    *step_hz = (uint32_t)value;
    return 1;
}

static void print_channels(const wavex_radio_t *radio)
{
    size_t i;

    puts("\n--- Gestion des mémoires ---");
    if (radio->channels.count == 0U) {
        puts("(aucun canal)");
    }
    for (i = 0U; i < radio->channels.count; ++i) {
        const wavex_channel_t *channel =
            wavex_channels_get(&radio->channels, i);
        printf("%c %2u. %-15s ", i == radio->channels.selected_index ? '*' : ' ',
               (unsigned int)(i + 1U), channel->name);
        print_frequency(channel->frequency_hz);
        printf("  pas %u Hz\n", (unsigned int)channel->step_hz);
    }
    puts("Commandes: a|nom|MHz|pasHz  u|no|nom|MHz|pasHz");
    puts("           d|no  s|no  q (quitter)");
}

static void manage_channels(host_app_t *app)
{
    char line[128];

    for (;;) {
        char *cursor;
        char *command;

        print_channels(&app->radio);
        fputs("memoires> ", stdout);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            return;
        }
        line[strcspn(line, "\r\n")] = '\0';
        cursor = line;
        command = next_field(&cursor);
        if (command == NULL || command[0] == '\0') {
            continue;
        }
        if (strcmp(command, "q") == 0) {
            return;
        }
        if (strcmp(command, "a") == 0 || strcmp(command, "u") == 0) {
            size_t index = 0U;
            char *name;
            char *frequency_text;
            char *step_text;
            uint32_t frequency_hz;
            uint32_t step_hz;
            int valid = 1;

            if (strcmp(command, "u") == 0) {
                char *index_text = next_field(&cursor);
                valid = parse_index(index_text, &index);
            }
            name = next_field(&cursor);
            frequency_text = next_field(&cursor);
            step_text = next_field(&cursor);
            if (name == NULL || frequency_text == NULL || step_text == NULL ||
                cursor != NULL || name[0] == '\0' ||
                !parse_frequency(frequency_text, &frequency_hz) ||
                !parse_step(step_text, &step_hz)) {
                valid = 0;
            }
            if (valid && strcmp(command, "a") == 0) {
                valid = wavex_radio_channel_add(&app->radio, name,
                                                frequency_hz, step_hz);
                if (valid) wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_ADDED, (int32_t)app->radio.channels.count);
            } else if (valid) {
                valid = wavex_radio_channel_update(&app->radio, index, name,
                                                   frequency_hz, step_hz);
                if (valid) wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_UPDATED, (int32_t)(index + 1U));
            }
            puts(valid ? "Canal enregistré." :
                         "Erreur: commande, nom, fréquence, pas ou index invalide.");
        } else if (strcmp(command, "d") == 0 ||
                   strcmp(command, "s") == 0) {
            size_t index;
            if (cursor == NULL || !parse_index(cursor, &index)) {
                puts("Index invalide (utiliser un numéro de 1 à 32).");
            } else if (command[0] == 'd') {
                if (wavex_radio_channel_delete(&app->radio, index)) {
                    puts("Canal supprimé.");
                    wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_DELETED, (int32_t)(index + 1U));
                } else { puts("Suppression impossible."); }
            } else {
                if (wavex_radio_channel_select(&app->radio, index)) {
                    puts("Canal sélectionné.");
                    wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_SELECTED, (int32_t)(index + 1U));
                } else { puts("Sélection impossible."); }
            }
        } else {
            puts("Commande inconnue.");
        }
    }
}


static void discard_input_line(void)
{
    int ch;
    do {
        ch = getchar();
    } while (ch != '\n' && ch != EOF);
}

static void set_brightness(host_app_t *app)
{
    char line[32];
    char *end;
    unsigned long value;

    printf("Luminosite actuelle: %u/10. Nouvelle valeur (1-10): ",
           app->brightness);
    if (fgets(line, sizeof(line), stdin) == NULL) {
        return;
    }
    errno = 0;
    value = strtoul(line, &end, 10);
    while (*end == ' ' || *end == '\t' || *end == '\r' || *end == '\n') {
        ++end;
    }
    if (errno != 0 || end == line || *end != '\0' ||
        value < 1UL || value > 10UL) {
        puts("Valeur invalide; luminosite conservee.");
        return;
    }
    app->brightness = (unsigned int)value;
    wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_DISPLAY_CHANGED, (int32_t)app->brightness);
    printf("Luminosite reglee a %u/10 (simulation logicielle).\n",
           app->brightness);
}

static void apply_menu_action(host_app_t *app, wavex_menu_action_t action)
{
    if (action != WAVEX_MENU_ACTION_NONE) {
        wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_MENU_ACTION, (int32_t)action);
    }
    switch (action) {
    case WAVEX_MENU_ACTION_OPEN_VFO:
        app->scan_simulated = 0;
        wavex_radio_show_screen(&app->radio, WAVEX_RADIO_SCREEN_VFO);
        break;
    case WAVEX_MENU_ACTION_OPEN_CHANNELS:
        app->scan_simulated = 0;
        wavex_radio_show_screen(&app->radio, WAVEX_RADIO_SCREEN_CHANNELS);
        break;
    case WAVEX_MENU_ACTION_MANAGE_CHANNELS:
        manage_channels(app);
        break;
    case WAVEX_MENU_ACTION_START_SCAN:
        app->scan_simulated = !app->scan_simulated;
        wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_SCAN_TOGGLED, app->scan_simulated);
        break;
    case WAVEX_MENU_ACTION_SET_BRIGHTNESS:
        set_brightness(app);
        break;
    case WAVEX_MENU_ACTION_SET_THEME:
        app->dark_theme = !app->dark_theme;
        wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_DISPLAY_CHANGED, app->dark_theme ? 1 : 0);
        printf("Theme %s active (simulation logicielle).\n",
               app->dark_theme ? "sombre" : "clair");
        break;
    case WAVEX_MENU_ACTION_SHOW_ABOUT:
        puts("WaveX RT-880 host harness - modele logiciel sans pilote materiel.");
        break;
    case WAVEX_MENU_ACTION_NONE:
    default:
        break;
    }
}

static void load_config_into_app(host_app_t *app)
{
    wavex_config_t config;
    size_t i;

    wavex_config_defaults(&config);
    if (!wavex_config_load_storage(&app->storage, &config) &&
        !wavex_config_load(RT880_CONFIG_PATH, &config)) {
        puts("Configuration absente ou invalide; utilisation des valeurs de demonstration.");
        (void)wavex_radio_channel_add(&app->radio, "Canal 1", 433500000U, 12500U);
        (void)wavex_radio_channel_add(&app->radio, "Canal 2", 446006250U, 12500U);
        (void)wavex_radio_channel_add(&app->radio, "Canal 3", 446093750U, 12500U);
        (void)wavex_radio_channel_select(&app->radio, 0U);
        app->brightness = WAVEX_CONFIG_DEFAULT_BRIGHTNESS;
        app->dark_theme = 0;
        wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_WARNING, WAVEX_EVENT_CONFIG_DEFAULTS, 0);
        return;
    }

    app->brightness = config.brightness;
    app->dark_theme = config.dark_theme ? 1 : 0;
    for (i = 0U; i < config.channels.count; ++i) {
        const wavex_channel_t *channel = &config.channels.items[i];
        if (!wavex_radio_channel_add(&app->radio, channel->name,
                                     channel->frequency_hz, channel->step_hz)) {
            puts("Une memoire de configuration n'a pas pu etre appliquee.");
            return;
        }
    }
    if (config.channels.count > 0U) {
        (void)wavex_radio_channel_select(&app->radio,
                                         config.channels.selected_index);
    }
    puts("Configuration chargee (stockage HAL ou fichier hote).");
    wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CONFIG_LOADED, (int32_t)config.channels.count);
}

static int save_app_config(const host_app_t *app)
{
    wavex_config_t config;

    wavex_config_defaults(&config);
    config.brightness = app->brightness;
    config.dark_theme = app->dark_theme != 0;
    config.channels = app->radio.channels;
    if (wavex_config_save_storage(&app->storage, &config)) return 1;
    return wavex_config_save(RT880_CONFIG_PATH, &config);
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

    wavex_hal_host_init(&app->hal, &app->hal_host);
    if (!wavex_hal_validate(&app->hal) || !wavex_hal_start(&app->hal) ||
        !wavex_storage_init(&app->storage, &app->hal)) {
        return 0;
    }

    wavex_diagnostics_init(&app->diagnostics);
    wavex_diagnostics_record(&app->diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_STARTUP, 0);
    load_config_into_app(app);
    menu_items = wavex_menu_default_items(&menu_count);
    wavex_menu_init(&app->menu, menu_items, menu_count);
    app->menu_open = 0;
    app->scan_simulated = 0;
    return 1;
}

static int read_host_input(host_app_t *app)
{
    wavex_hal_input_event_t event;

    if (app->hal.input_read(app->hal.context, &event)) {
        switch (event.code) {
        case WAVEX_HAL_INPUT_UP:
            return (app->menu_open ||
                    app->radio.screen == WAVEX_RADIO_SCREEN_CHANNELS) ? 'n' : 'u';
        case WAVEX_HAL_INPUT_DOWN:
            return (app->menu_open ||
                    app->radio.screen == WAVEX_RADIO_SCREEN_CHANNELS) ? 'p' : 'd';
        case WAVEX_HAL_INPUT_SELECT:
            return app->menu_open ? 's' : 'm';
        case WAVEX_HAL_INPUT_BACK: return 'b';
        case WAVEX_HAL_INPUT_NONE:
        default: break;
        }
    }
    return getchar();
}

int main(void)
{
    host_app_t app = {0};
    size_t menu_count;
    const wavex_menu_item_t *menu_items;
    int character;

    if (!initialize(&app)) {
        fputs("Unable to initialize the radio model.\n", stderr);
        return 1;
    }

    print_radio(&app);
    while ((character = read_host_input(&app)) != EOF) {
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
            case 's': {
                wavex_menu_action_t action;
                (void)wavex_menu_select(&app.menu);
                action = wavex_menu_take_action(&app.menu);
                discard_input_line();
                apply_menu_action(&app, action);
                if (action != WAVEX_MENU_ACTION_NONE) {
                    app.menu_open = 0;
                    menu_items = wavex_menu_default_items(&menu_count);
                    wavex_menu_init(&app.menu, menu_items, menu_count);
                }
                break;
            }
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
            case 'l':
                show_diagnostics(&app.diagnostics);
                break;
            case 'u':
                if (wavex_radio_tune_up(&app.radio)) wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_VFO_TUNED, 1);
                break;
            case 'd':
                if (wavex_radio_tune_down(&app.radio)) wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_VFO_TUNED, -1);
                break;
            case 'c':
                wavex_radio_show_screen(&app.radio, WAVEX_RADIO_SCREEN_CHANNELS);
                break;
            case 'e':
                discard_input_line();
                manage_channels(&app);
                break;
            case 'v':
                wavex_radio_show_screen(&app.radio, WAVEX_RADIO_SCREEN_VFO);
                break;
            case 'n':
                if (app.radio.screen == WAVEX_RADIO_SCREEN_CHANNELS &&
                    wavex_radio_channel_next(&app.radio)) {
                    wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_SELECTED, (int32_t)(app.radio.channels.selected_index + 1U));
                }
                break;
            case 'p':
                if (app.radio.screen == WAVEX_RADIO_SCREEN_CHANNELS &&
                    wavex_radio_channel_previous(&app.radio)) {
                    wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CHANNEL_SELECTED, (int32_t)(app.radio.channels.selected_index + 1U));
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

    if (save_app_config(&app)) {
        wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_INFO, WAVEX_EVENT_CONFIG_SAVED, (int32_t)app.radio.channels.count);
        puts("Configuration sauvegardee (stockage HAL ou fichier hote).");
    } else {
        wavex_diagnostics_record(&app.diagnostics, WAVEX_LOG_ERROR, WAVEX_EVENT_CONFIG_SAVE_FAILED, -1);
        fprintf(stderr, "Impossible de sauvegarder %s.\n", RT880_CONFIG_PATH);
        wavex_hal_stop(&app.hal);
        return 1;
    }
    wavex_hal_stop(&app.hal);
    puts("WaveX RT-880 host harness closed.");
    return 0;
}
