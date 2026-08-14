#ifndef MASS_ENGINE_HPP
#define MASS_ENGINE_HPP

#include "ini_parser.hpp"
#include "param_config.hpp"
#include "phison_scsi.hpp"
#include "isp_flasher.hpp"
#include "preformat.hpp"
#include "idblock_writer.hpp"
#include <string>
#include <vector>

namespace Phison {

enum MpStep {
    STEP_INIT = 0,
    STEP_SCAN_DEVICE,
    STEP_VALIDATE_CONFIG,
    STEP_DOWNLOAD_ISP,
    STEP_PREFORMAT,
    STEP_WRITE_IDBLOCK,
    STEP_HIGH_FORMAT,
    STEP_FINAL_VERIFY,
    STEP_COMPLETE,
    STEP_FAILED
};

struct DeviceMpResult {
    std::string device_path;
    std::string serial_number;
    std::string controller_model;
    std::string status_msg;
    bool success;
    double duration_seconds;
    std::vector<std::string> step_logs;
};

struct MpOptions {
    std::string ini_filepath;
    std::string target_device; // Empty for all devices, or specific /dev/sgX
    std::string override_serial;
    std::string fw_dir;
    bool dry_run;
    bool batch_mode;
    bool auto_increment_sn;
};

class MpEngine {
public:
    explicit MpEngine(const MpOptions& options);

    bool load_config();
    const IniParser& get_config() const { return ini_; }

    DeviceMpResult process_device(const std::string& dev_path);
    std::vector<DeviceMpResult> run_all();

    static void write_production_report(const std::vector<DeviceMpResult>& results, const std::string& ini_path);

private:
    MpOptions options_;
    IniParser ini_;
    ParamConfig param_config_;

    void log_step(DeviceMpResult& res, const std::string& msg);
};

} // namespace Phison

#endif // MASS_ENGINE_HPP
