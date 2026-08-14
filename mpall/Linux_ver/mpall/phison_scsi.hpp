#ifndef PHISON_SCSI_HPP
#define PHISON_SCSI_HPP

#include <string>
#include <vector>
#include <cstdint>
#include <cstddef>
#include <scsi/sg.h>

namespace Phison {

enum DriveMode {
    MODE_UNKNOWN = 0,
    MODE_NORMAL_MSC,
    MODE_MASS_PRODUCTION,
    MODE_BOOTROM,
    MODE_ISP_ACTIVE
};

enum ControllerModel {
    CTRL_UNKNOWN = 0,
    CTRL_MODEL_PS2251_03,
    CTRL_MODEL_PS2251_07,
    CTRL_MODEL_PS2251_67,
    CTRL_MODEL_PS2251_68,
    CTRL_MODEL_PS2251_50,
    CTRL_MODEL_PS2251_60,
    CTRL_MODEL_PS2251_61,
    CTRL_MODEL_PS2251_33,
    CTRL_MODEL_PS2251_38
};

struct DeviceTargetInfo {
    std::string sg_device_path;     // e.g. /dev/sg1
    std::string block_device_path;  // e.g. /dev/sdb
    std::string sysfs_path;
    uint16_t vid;
    uint16_t pid;
    std::string vendor_string;
    std::string product_string;
    std::string rev_string;
    std::string serial_number;
    ControllerModel controller_model;
    std::string controller_model_str;
    DriveMode mode;
    std::string mode_str;
    uint64_t total_capacity_bytes;
    uint8_t flash_id[12];
    std::string fw_version;
    std::string mp_version;
    std::string ic_version;
    bool is_phison_device;
};

class PhisonScsi {
public:
    explicit PhisonScsi(const std::string& dev_path);
    ~PhisonScsi();

    bool open_device();
    void close_device();
    bool is_open() const { return fd_ >= 0; }

    int send_cmd(uint8_t *cdb, uint8_t cdb_len, uint8_t *data, uint32_t data_len, int dxfer_direction, uint8_t *sense_buf = nullptr, unsigned int timeout_ms = 10000);

    bool query_inquiry(uint8_t *out_inquiry_96b);
    bool query_capacity(uint64_t &capacity_bytes);
    bool query_vendor_info_ff21(uint8_t *out_512b);
    bool query_vendor_info_ff22(uint8_t *out_512b);
    bool query_vendor_info_06(uint8_t *out_512b);
    bool query_vendor_status_ff23(uint8_t *out_status_byte);

    bool jump_to_isp_mode();
    bool send_vendor_data(uint8_t opcode, uint8_t subcode, const uint8_t *data, uint32_t len);
    bool read_vendor_data(uint8_t opcode, uint8_t subcode, uint8_t *data, uint32_t len);

    DeviceTargetInfo read_full_device_info();

    static std::string normalize_device_path(const std::string& input);
    static std::string resolve_sd_to_sg(const std::string& sd_dev);
    static std::string resolve_sg_to_sd(const std::string& sg_dev);

    static std::vector<DeviceTargetInfo> enumerate_phison_devices();
    static ControllerModel parse_controller_model(const std::string& product_str);
    static const char* controller_model_to_string(ControllerModel model);
    static const char* drive_mode_to_string(DriveMode mode);

private:
    std::string dev_path_;
    int fd_;
};

} // namespace Phison

#endif // PHISON_SCSI_HPP
