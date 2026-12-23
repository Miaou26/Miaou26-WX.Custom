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

    config.brightness = 8U;
    assert(wavex_config_save(path, &config));
    assert(wavex_config_load(path, &loaded));
    assert(loaded.brightness == 8U);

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
    assert(!wavex_config_save("missing-directory/config.cfg", &config));

    (void)remove(path);
    (void)remove(bad_path);
    puts("RT-880 config persistence tests: OK");
    return 0;
}
