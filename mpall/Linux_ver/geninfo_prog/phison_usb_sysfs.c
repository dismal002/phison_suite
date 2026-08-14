#include "phison_getinfo.h"

int get_sg_device_usb_info(const char *sg_dev_name, PhisonDeviceInfo *info) {
    char sg_path[512];
    char usb_dev_path[1024];
    char buf[1536];
    FILE *f;

    const char *dev_basename = strrchr(sg_dev_name, '/');
    dev_basename = dev_basename ? dev_basename + 1 : sg_dev_name;

    int sg_num;
    if (sscanf(dev_basename, "sg%d", &sg_num) == 1) {
        snprintf(sg_path, sizeof(sg_path), "/sys/class/scsi_generic/sg%d", sg_num);
    } else {
        snprintf(sg_path, sizeof(sg_path), "/sys/class/block/%s", dev_basename);
    }

    snprintf(usb_dev_path, sizeof(usb_dev_path), "%s/device", sg_path);

    char resolved_path[1024];
    if (realpath(usb_dev_path, resolved_path) == NULL) {
        return -1;
    }

    snprintf(buf, sizeof(buf), "%s/idVendor", resolved_path);
    f = fopen(buf, "r");
    if (!f) {
        snprintf(buf, sizeof(buf), "%s/../idVendor", resolved_path);
        f = fopen(buf, "r");
    }
    if (f) {
        char vid_buf[16];
        if (fgets(vid_buf, sizeof(vid_buf), f) != NULL) {
            info->vendor_id = (uint16_t)strtol(vid_buf, NULL, 16);
        }
        fclose(f);
    }

    snprintf(buf, sizeof(buf), "%s/idProduct", resolved_path);
    f = fopen(buf, "r");
    if (!f) {
        snprintf(buf, sizeof(buf), "%s/../idProduct", resolved_path);
        f = fopen(buf, "r");
    }
    if (f) {
        char pid_buf[16];
        if (fgets(pid_buf, sizeof(pid_buf), f) != NULL) {
            info->product_id = (uint16_t)strtol(pid_buf, NULL, 16);
        }
        fclose(f);
    }

    snprintf(buf, sizeof(buf), "%s/manufacturer", resolved_path);
    f = fopen(buf, "r");
    if (!f) {
        snprintf(buf, sizeof(buf), "%s/../manufacturer", resolved_path);
        f = fopen(buf, "r");
    }
    if (f) {
        if (fgets(buf, sizeof(buf), f) != NULL) {
            buf[strcspn(buf, "\n")] = '\0';
            snprintf(info->usb_manufacturer, sizeof(info->usb_manufacturer), "%.255s", buf);
        }
        fclose(f);
    } else {
        snprintf(info->usb_manufacturer, sizeof(info->usb_manufacturer), "%s", "N/A");
    }

    snprintf(buf, sizeof(buf), "%s/product", resolved_path);
    f = fopen(buf, "r");
    if (!f) {
        snprintf(buf, sizeof(buf), "%s/../product", resolved_path);
        f = fopen(buf, "r");
    }
    if (f) {
        if (fgets(buf, sizeof(buf), f) != NULL) {
            buf[strcspn(buf, "\n")] = '\0';
            snprintf(info->usb_product, sizeof(info->usb_product), "%.255s", buf);
        }
        fclose(f);
    } else {
        snprintf(info->usb_product, sizeof(info->usb_product), "%s", "N/A");
    }

    snprintf(buf, sizeof(buf), "%s/serial", resolved_path);
    f = fopen(buf, "r");
    if (!f) {
        snprintf(buf, sizeof(buf), "%s/../serial", resolved_path);
        f = fopen(buf, "r");
    }
    if (f) {
        if (fgets(buf, sizeof(buf), f) != NULL) {
            buf[strcspn(buf, "\n")] = '\0';
            snprintf(info->serial_number, sizeof(info->serial_number), "%.31s", buf);
        }
        fclose(f);
    }

    return 0;
}
