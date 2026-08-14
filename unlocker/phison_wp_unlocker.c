#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <scsi/sg.h>
#include <scsi/scsi.h>

#define PHISON_DATA_BUF_SIZE  528   /* 0x210 bytes */
#define WP_STATUS_BYTE_OFFSET 175   /* 0xAF byte index in response buffer */
#define DEV_MODE_BYTE_OFFSET  172   /* 0xAC byte index in response buffer */
#define DEV_MODE_NORMAL       0x03  /* Expected normal controller mode */

/* SCSI Command direction wrapper */
typedef enum {
    SCSI_DIR_IN  = SG_DXFER_FROM_DEV,
    SCSI_DIR_OUT = SG_DXFER_TO_DEV,
    SCSI_DIR_NONE = SG_DXFER_NONE
} scsi_dir_t;

/* Execute raw SCSI CDB command via Linux SG_IO ioctl */
static int send_phison_scsi_cmd(int fd, const uint8_t *cdb, uint8_t cdb_len,
                                uint8_t *data_buf, uint32_t data_len, scsi_dir_t dir)
{
    unsigned char sense_buffer[32];
    sg_io_hdr_t io_hdr;

    if (fd < 0 || !cdb || cdb_len == 0) {
        return -EINVAL;
    }

    memset(&io_hdr, 0, sizeof(sg_io_hdr_t));
    memset(sense_buffer, 0, sizeof(sense_buffer));

    io_hdr.interface_id = 'S';
    io_hdr.cmd_len = cdb_len;
    io_hdr.mx_sb_len = sizeof(sense_buffer);
    io_hdr.dxfer_direction = (int)dir;
    io_hdr.dxfer_len = data_len;
    io_hdr.dxferp = data_buf;
    io_hdr.cmdp = (unsigned char *)cdb;
    io_hdr.sbp = sense_buffer;
    io_hdr.timeout = 10000; /* 10 second timeout */

    if (ioctl(fd, SG_IO, &io_hdr) < 0) {
        return -errno;
    }

    if ((io_hdr.info & SG_INFO_OK_MASK) != SG_INFO_OK) {
        return -EIO;
    }

    return 0;
}

/* Query Write Protect Status (CDB: 06 05 00 00 00 00 00 00 00 00) */
static int phison_get_wp_status(int fd, bool *wp_enabled)
{
    uint8_t cdb[10] = { 0x06, 0x05, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
    uint8_t buf[PHISON_DATA_BUF_SIZE];
    int res;

    memset(buf, 0, sizeof(buf));
    res = send_phison_scsi_cmd(fd, cdb, sizeof(cdb), buf, sizeof(buf), SCSI_DIR_IN);
    if (res < 0) {
        return res;
    }

    *wp_enabled = (buf[WP_STATUS_BYTE_OFFSET] != 0);
    return 0;
}

/* Query Device Info / Check Controller Mode (CDB: 06 05 'I' 'N' 'F' 'O' 00 00 00 00) */
static int phison_get_dev_info(int fd, uint8_t *mode_out)
{
    uint8_t cdb[10] = { 0x06, 0x05, 'I', 'N', 'F', 'O', 0x00, 0x00, 0x00, 0x00 };
    uint8_t buf[PHISON_DATA_BUF_SIZE];
    int res;

    memset(buf, 0, sizeof(buf));
    res = send_phison_scsi_cmd(fd, cdb, sizeof(cdb), buf, sizeof(buf), SCSI_DIR_IN);
    if (res < 0) {
        return res;
    }

    if (mode_out) {
        *mode_out = buf[DEV_MODE_BYTE_OFFSET];
    }
    return 0;
}

/* Set Write Protect State (CDB: 06 31 00 <val> 00 00 00 00 00 00) */
static int phison_set_wp_status(int fd, bool enable_wp)
{
    uint8_t cdb[10] = { 0x06, 0x31, 0x00, (uint8_t)(enable_wp ? 0x01 : 0x00), 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

    return send_phison_scsi_cmd(fd, cdb, sizeof(cdb), NULL, 0, SCSI_DIR_NONE);
}

static void print_usage(const char *prog_name)
{
    printf("\nPhison Flash Drive Write-Protect Utility (Linux CLI)\n");
    printf("====================================================\n");
    printf("Usage: %s <device_path> [ON|OFF]\n\n", prog_name);
    printf("Arguments:\n");
    printf("  <device_path> : Target drive device node (e.g., /dev/sdb, /dev/sg1, or sdb)\n");
    printf("  [ON|OFF]      : Optional action. 'OFF' unlocks/clears write protection;\n");
    printf("                  'ON' enables write protection. If omitted, queries status.\n\n");
    printf("Examples:\n");
    printf("  sudo %s /dev/sdb OFF   (Unlock Phison drive /dev/sdb)\n", prog_name);
    printf("  sudo %s /dev/sdb       (Query WP status of /dev/sdb)\n\n", prog_name);
}

int main(int argc, char *argv[])
{
    char dev_path[256];
    int req_action = -1; /* -1: Query only, 0: OFF (unlock), 1: ON (lock) */
    int fd;
    bool current_wp = false;
    bool new_wp = false;
    uint8_t mode = 0;
    int res;

    printf("\nPhison Drive Unlocker Utility v1.0 (Linux)\n");
    printf("------------------------------------------\n");

    if (argc < 2) {
        print_usage(argv[0]);
        return 2;
    }

    /* Check for help flag */
    if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0) {
        print_usage(argv[0]);
        return 0;
    }

    /* Resolve device path */
    if (strncmp(argv[1], "/dev/", 5) == 0) {
        snprintf(dev_path, sizeof(dev_path), "%s", argv[1]);
    } else {
        snprintf(dev_path, sizeof(dev_path), "/dev/%s", argv[1]);
    }

    /* Parse optional ON/OFF command */
    if (argc >= 3) {
        char cmd[16];
        size_t len = strlen(argv[2]);
        if (len < sizeof(cmd)) {
            for (size_t i = 0; i < len; i++) {
                cmd[i] = (char)toupper((unsigned char)argv[2][i]);
            }
            cmd[len] = '\0';

            if (strcmp(cmd, "OFF") == 0 || strcmp(cmd, "UNLOCK") == 0 || strcmp(cmd, "CLR") == 0) {
                req_action = 0; /* OFF */
            } else if (strcmp(cmd, "ON") == 0 || strcmp(cmd, "LOCK") == 0 || strcmp(cmd, "SET") == 0) {
                req_action = 1; /* ON */
            } else {
                fprintf(stderr, "Error: Invalid command '%s'. Must be 'ON' or 'OFF'.\n", argv[2]);
                print_usage(argv[0]);
                return 3;
            }
        }
    }

    printf("Target Drive     : %s\n", dev_path);
    if (req_action == 0) {
        printf("Requested Action : UNLOCK (Write-Protect OFF)\n");
    } else if (req_action == 1) {
        printf("Requested Action : LOCK (Write-Protect ON)\n");
    } else {
        printf("Requested Action : QUERY STATUS ONLY\n");
    }
    printf("Opening device...\n");

    fd = open(dev_path, O_RDWR);
    if (fd < 0) {
        fprintf(stderr, "Error: Failed to open %s (%s).\n", dev_path, strerror(errno));
        if (errno == EACCES || errno == EPERM) {
            fprintf(stderr, "Hint: Superuser privileges are required. Try running with 'sudo'.\n");
        }
        return 4;
    }

    printf("[1/4] Device opened successfully.\n");
    printf("[2/4] Reading Write-Protect status... ");

    res = phison_get_wp_status(fd, &current_wp);
    if (res < 0) {
        printf("FAILED\n");
        fprintf(stderr, "Error: SCSI command execution failed (%s).\n", strerror(-res));
        close(fd);
        return 5;
    }
    printf("OK\n");
    printf("  -> Current Write-Protect status: %s\n", current_wp ? "ENABLED (Locked)" : "DISABLED (Unlocked)");

    printf("[3/4] Checking controller mode... ");
    res = phison_get_dev_info(fd, &mode);
    if (res < 0) {
        printf("FAILED\n");
        fprintf(stderr, "Error: Failed to read controller info (%s).\n", strerror(-res));
        close(fd);
        return 6;
    }
    printf("OK (Mode: 0x%02X)\n", mode);

    /* Check if target controller mode is normal (0x03) */
    if (mode != DEV_MODE_NORMAL) {
        fprintf(stderr, "Error: Drive is not in normal operating mode (mode=0x%02X, expected 0x%02X).\n",
                mode, DEV_MODE_NORMAL);
        fprintf(stderr, "Drive status check failed.\n");
        close(fd);
        return 7;
    }

    /* Check if any changes are required */
    if (req_action == -1 || (req_action == 0 && !current_wp) || (req_action == 1 && current_wp)) {
        printf("\n  No changes required!\n\n");
        close(fd);
        return 0;
    }

    /* Apply state change */
    printf("[4/4] Sending Write-Protect command (%s)... ", (req_action == 1) ? "ON" : "OFF");
    res = phison_set_wp_status(fd, req_action == 1);
    if (res < 0) {
        printf("FAILED\n");
        fprintf(stderr, "Error: Failed to send WP command (%s).\n", strerror(-res));
        close(fd);
        return 8;
    }
    printf("OK\n");

    /* Verify new status */
    printf("Verifying WP status... ");
    res = phison_get_wp_status(fd, &new_wp);
    if (res < 0) {
        printf("FAILED\n");
        fprintf(stderr, "Error: Failed to verify new status.\n");
        close(fd);
        return 9;
    }
    printf("OK\n");
    printf("  -> New Write-Protect status: %s\n", new_wp ? "ENABLED (Locked)" : "DISABLED (Unlocked)");

    if ((req_action == 0 && !new_wp) || (req_action == 1 && new_wp)) {
        printf("\n  WP-status changed!\n\n");
    } else {
        printf("\n  WP- status NOT changed :(\n\n");
    }

    close(fd);
    return 0;
}
