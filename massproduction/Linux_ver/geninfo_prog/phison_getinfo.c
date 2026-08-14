#include "phison_getinfo.h"

int main(int argc, char *argv[]) {
    DIR *dir;
    struct dirent *ent;

    printf("╔════════════════════════════════════════════════════════════╗\n");
    printf("║         Phison USB Drive Information Utility v2.2          ║\n");
    printf("║  Modularized: vendor + USB sysfs + main entrypoint         ║\n");
    printf("╚════════════════════════════════════════════════════════════╝\n");

    if (argc > 1) {
        char *dev_path = argv[1];
        printf("\nQuerying device: %s\n\n", dev_path);
        print_phison_info(dev_path);
        return EXIT_SUCCESS;
    }

    printf("\nUsage: %s [/dev/sgX or /dev/sdX]\n", argv[0]);
    printf("       If no device specified, scans all /dev/sg* and /dev/sd* devices\n\n");
    printf("Scanning for Phison USB Drives...\n\n");

    if ((dir = opendir("/dev")) != NULL) {
        int found_count = 0;
        while ((ent = readdir(dir)) != NULL) {
            bool is_sg = (strncmp(ent->d_name, "sg", 2) == 0);
            bool is_sd = (strncmp(ent->d_name, "sd", 2) == 0);

            if (is_sd) {
                size_t len = strlen(ent->d_name);
                if (len > 2 && isdigit((unsigned char)ent->d_name[len - 1])) {
                    is_sd = false; // Skip partition entries like sda1
                }
            }

            if (is_sg || is_sd) {
                char dev_path[256];
                snprintf(dev_path, sizeof(dev_path), "/dev/%.250s", ent->d_name);

                if (access(dev_path, F_OK) == 0) {
                    print_phison_info(dev_path);
                    found_count++;
                }
            }
        }
        closedir(dir);

        if (found_count == 0) {
            printf("No Phison USB devices found in /dev/sg* or /dev/sd*.\n");
        }
    } else {
        perror("Could not open /dev");
        return EXIT_FAILURE;
    }

    printf("\nScan complete.\n");
    return EXIT_SUCCESS;
}
