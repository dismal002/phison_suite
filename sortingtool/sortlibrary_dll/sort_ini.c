#include "sort_ini.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static char *trim_whitespace(char *str) {
    char *end;
    while (isspace((unsigned char)*str)) str++;
    if (*str == 0) return str;
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) end--;
    end[1] = '\0';
    return str;
}

SORT_API int sort_ini_get_string(const char *filename, const char *section, const char *key, const char *default_val, char *out_buf, int max_len) {
    if (!out_buf || max_len <= 0) return 0;
    
    if (!default_val) default_val = "";
    snprintf(out_buf, max_len, "%s", default_val);

    if (!filename || !section || !key) return (int)strlen(out_buf);

    FILE *fp = fopen(filename, "r");
    if (!fp) return (int)strlen(out_buf);

    char line[512];
    int in_target_section = 0;
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        char *p = trim_whitespace(line);
        if (*p == ';' || *p == '#' || *p == '\0') continue;

        if (*p == '[') {
            char *end_sec = strchr(p, ']');
            if (end_sec) {
                *end_sec = '\0';
                char *sec_name = trim_whitespace(p + 1);
                if (strcasecmp(sec_name, section) == 0) {
                    in_target_section = 1;
                } else {
                    in_target_section = 0;
                }
            }
            continue;
        }

        if (in_target_section) {
            char *eq = strchr(p, '=');
            if (eq) {
                *eq = '\0';
                char *k = trim_whitespace(p);
                char *v = trim_whitespace(eq + 1);
                if (strcasecmp(k, key) == 0) {
                    snprintf(out_buf, max_len, "%s", v);
                    found = 1;
                    break;
                }
            }
        }
    }

    fclose(fp);
    (void)found;
    return (int)strlen(out_buf);
}

SORT_API int sort_ini_get_int(const char *filename, const char *section, const char *key, int default_val) {
    char buf[64];
    sort_ini_get_string(filename, section, key, "", buf, sizeof(buf));
    if (buf[0] == '\0') return default_val;
    return atoi(buf);
}
