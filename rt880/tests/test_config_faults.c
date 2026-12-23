#include "wavex/config.h"
#include "wavex/config_test.h"

#include <assert.h>
#include <stdio.h>

static unsigned int rename_calls;
static unsigned int fail_rename_call_a;
static unsigned int fail_rename_call_b;

static int fault_rename(const char *old_path, const char *new_path)
{
    ++rename_calls;
    if (rename_calls == fail_rename_call_a ||
        rename_calls == fail_rename_call_b) {
        return -1;
    }
    return rename(old_path, new_path);
}

static void remove_if_present(const char *path)
{
    (void)remove(path);
}

static void clear_files(const char *path)
{
    char name[256];
    (void)snprintf(name, sizeof(name), "%s.tmp", path);
    remove_if_present(name);
    (void)snprintf(name, sizeof(name), "%s.bak", path);
    remove_if_present(name);
    (void)snprintf(name, sizeof(name), "%s.bak.prev", path);
    remove_if_present(name);
    remove_if_present(path);
}

static void save_brightness(const char *path, unsigned int brightness)
{
    wavex_config_t config;
    wavex_config_defaults(&config);
    config.brightness = brightness;
    assert(wavex_config_save(path, &config));
}

static void seed_three_generations(const char *path)
{
    save_brightness(path, 6U);
    save_brightness(path, 7U);
    save_brightness(path, 8U);
}

typedef struct {
    unsigned int fail_a;
    unsigned int fail_b;
    unsigned int expected_brightness;
} rename_fault_case_t;

int main(void)
{
    const char *path = "wavex_config_fault_test.cfg";
    static const rename_fault_case_t cases[] = {
        {1U, 0U, 8U}, /* Cannot rotate the older backup. */
        {2U, 0U, 8U}, /* Primary move fails; backup rollback succeeds. */
        {2U, 3U, 8U}, /* Primary move and backup rollback both fail. */
        {3U, 0U, 8U}, /* New primary install fails; both restores succeed. */
        {3U, 4U, 7U}, /* Primary restore fails; older backup is retained. */
        {3U, 5U, 8U}  /* Backup restore fails; restored primary is retained. */
    };
    size_t i;

    for (i = 0U; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        wavex_config_t attempted;
        wavex_config_t recovered;
        wavex_config_file_ops_t ops;

        wavex_config_test_set_file_ops(NULL);
        clear_files(path);
        seed_three_generations(path);

        wavex_config_defaults(&attempted);
        attempted.brightness = 9U;
        rename_calls = 0U;
        fail_rename_call_a = cases[i].fail_a;
        fail_rename_call_b = cases[i].fail_b;
        ops.remove_fn = remove;
        ops.rename_fn = fault_rename;
        wavex_config_test_set_file_ops(&ops);

        assert(!wavex_config_save(path, &attempted));
        assert(rename_calls >= cases[i].fail_a);

        wavex_config_test_set_file_ops(NULL);
        wavex_config_defaults(&recovered);
        assert(wavex_config_load(path, &recovered));
        assert(recovered.brightness == cases[i].expected_brightness);
    }

    wavex_config_test_set_file_ops(NULL);
    clear_files(path);
    puts("RT-880 config rename fault tests: OK");
    return 0;
}
