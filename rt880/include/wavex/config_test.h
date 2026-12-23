#ifndef WAVEX_CONFIG_TEST_H
#define WAVEX_CONFIG_TEST_H

#ifdef WAVEX_CONFIG_TESTING
typedef struct {
    int (*remove_fn)(const char *path);
    int (*rename_fn)(const char *old_path, const char *new_path);
} wavex_config_file_ops_t;

void wavex_config_test_set_file_ops(const wavex_config_file_ops_t *ops);
#endif

#endif
