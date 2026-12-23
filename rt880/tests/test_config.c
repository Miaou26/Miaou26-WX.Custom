#include "wavex/config.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void write_text(const char *path, const char *content)
{
    FILE *file = fopen(path, "w");
    assert(file != NULL);
    assert(fputs(content, file) >= 0);
    assert(fclose(file) == 0);
}

int main(void)
{
    const char *path = "wavex_config_test.cfg";
    const char *bad_path = "wavex_config_invalid.cfg";
    const char *backup_path = "wavex_config_test.cfg.bak";
    char backup_text[16];
    FILE *backup_file;
    wavex_config_t config;
    wavex_config_t loaded;
    wavex_config_t unchanged;

    wavex_config_defaults(&config);
    assert(config.brightness == 7U);
    assert(!config.dark_theme);
    assert(config.channels.count == 0U);

    config.brightness = 9U;
    config.dark_theme = true;
    assert(wavex_channels_add(&config.channels, "Relais", 446006250U, 12500U));
    assert(wavex_channels_add(&config.channels, "Simplex", 433500000U, 6250U));
    assert(wavex_channels_add(&config.channels, "VHF local", 145500000U, 12500U));
    assert(wavex_channels_select(&config.channels, 1U));
    assert(wavex_config_save(path, &config));

    wavex_config_defaults(&loaded);
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 9U);
    assert(loaded.dark_theme);
    assert(loaded.channels.count == 3U);
    assert(loaded.channels.selected_index == 1U);
    assert(strcmp(loaded.channels.items[0].name, "Relais") == 0);
    assert(loaded.channels.items[1].frequency_hz == 433500000U);
    assert(loaded.channels.items[2].frequency_hz == 145500000U);

    /*
     * A successful save rotates the previous backup to .bak.prev and the
     * previous primary to .bak, without discarding either generation.
     */
    write_text(backup_path, "keep-backup");
    config.brightness = 8U;
    assert(wavex_config_save(path, &config));
    backup_file = fopen(backup_path, "r");
    assert(backup_file != NULL);
    assert(fgets(backup_text, sizeof(backup_text), backup_file) != NULL);
    assert(fclose(backup_file) == 0);
    wavex_config_defaults(&loaded);
    assert(wavex_config_load(backup_path, &loaded));
    assert(loaded.brightness == 9U);
    {
        FILE *previous_file = fopen("wavex_config_test.cfg.bak.prev", "r");
        assert(previous_file != NULL);
        assert(fgets(backup_text, sizeof(backup_text), previous_file) != NULL);
        assert(strcmp(backup_text, "keep-backup") == 0);
        assert(fclose(previous_file) == 0);
    }
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 8U);

    /* A second save advances the ring and retains the former .bak as .prev. */
    config.brightness = 7U;
    assert(wavex_config_save(path, &config));
    wavex_config_defaults(&loaded);
    assert(wavex_config_load("wavex_config_test.cfg.bak.prev", &loaded));
    assert(loaded.brightness == 9U);
    wavex_config_defaults(&loaded);
    assert(wavex_config_load(backup_path, &loaded));
    assert(loaded.brightness == 8U);
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 7U);

    unchanged = loaded;
    write_text(bad_path, "WAVEX_RT880_CONFIG 99\nbrightness=7\ntheme=0\nselected=0\n");
    assert(!wavex_config_load(bad_path, &loaded));
    assert(loaded.brightness == unchanged.brightness);
    assert(loaded.channels.count == unchanged.channels.count);

    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=11\ntheme=0\nselected=0\n");
    assert(!wavex_config_load(bad_path, &loaded));
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness= 7\ntheme=0\nselected=0\n");
    assert(!wavex_config_load(bad_path, &loaded));
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=7 \ntheme=0\nselected=0\n");
    assert(!wavex_config_load(bad_path, &loaded));
    assert(loaded.brightness == unchanged.brightness);
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=7\ntheme=0\nselected=2\n");
    assert(!wavex_config_load(bad_path, &loaded));
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=7\ntheme=0\nselected=0\nchannel=Broken|399000000|12500\n");
    assert(!wavex_config_load(bad_path, &loaded));
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=7\ntheme=0\nselected=0\nchannel=Gap|200000000|12500\n");
    assert(!wavex_config_load(bad_path, &loaded));

    /* A syntactically plausible final record without its newline is truncated. */
    write_text(bad_path, "WAVEX_RT880_CONFIG 1\nbrightness=7\ntheme=0\nselected=0");
    assert(!wavex_config_load(bad_path, &loaded));
    assert(loaded.brightness == unchanged.brightness);

    /* A record longer than the fixed input buffer must not be partially parsed. */
    {
        char long_name[181];
        char long_config[320];
        memset(long_name, 'A', sizeof(long_name) - 1U);
        long_name[sizeof(long_name) - 1U] = '\0';
        assert(snprintf(long_config, sizeof(long_config),
                        "WAVEX_RT880_CONFIG 1\nbrightness=7\ntheme=0\nselected=0\nchannel=%s|446006250|12500\n",
                        long_name) > 0);
        write_text(bad_path, long_config);
        assert(!wavex_config_load(bad_path, &loaded));
        assert(loaded.brightness == unchanged.brightness);
    }

    /* The older generation is used when both newer copies are invalid. */
    write_text(path, "invalid primary config\n");
    write_text(backup_path, "invalid backup config\n");
    wavex_config_defaults(&loaded);
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 9U);

    /* A valid persistent backup recovers a missing or invalid primary file. */
    assert(wavex_config_save(backup_path, &config));
    write_text(path, "invalid primary config\n");
    wavex_config_defaults(&loaded);
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == config.brightness);

    /* A valid primary always wins over a corrupt backup. */
    config.brightness = 6U;
    assert(wavex_config_save(path, &config));
    write_text(backup_path, "invalid backup config\n");
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 6U);

    /* If no generation validates, the caller's configuration stays untouched. */
    write_text(path, "invalid primary config\n");
    write_text("wavex_config_test.cfg.bak.prev", "invalid previous backup\n");
    unchanged = loaded;
    unchanged.brightness = 4U;
    loaded = unchanged;
    assert(!wavex_config_load(path, &loaded));
    assert(loaded.brightness == unchanged.brightness);

    /* A missing primary can also be restored from a valid backup. */
    assert(wavex_config_save(backup_path, &config));
    assert(remove(path) == 0);
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == config.brightness);

    assert(!wavex_config_save("missing-directory/config.cfg", &config));

    (void)remove(path);
    (void)remove(bad_path);
    (void)remove(backup_path);
    (void)remove("wavex_config_test.cfg.bak.prev");
    (void)remove("wavex_config_test.cfg.bak.bak");
    (void)remove("wavex_config_test.cfg.bak.bak.prev");
    puts("RT-880 config persistence tests: OK");
    return 0;
}
