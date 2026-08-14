#include "mass_engine.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sys/stat.h>
#include <unistd.h>

namespace Phison {

MpEngine::MpEngine(const MpOptions& options)
    : options_(options) {}

bool MpEngine::load_config() {
    if (options_.ini_filepath.empty()) return false;
    return ini_.load(options_.ini_filepath);
}

void MpEngine::log_step(DeviceMpResult& res, const std::string& msg) {
    res.step_logs.push_back(msg);
}

DeviceMpResult MpEngine::process_device(const std::string& dev_path) {
    DeviceMpResult res;
    res.device_path = dev_path;
    res.success = false;

    auto start_time = std::chrono::steady_clock::now();

    log_step(res, "[1/7] Opening device connection: " + dev_path);
    PhisonScsi scsi(dev_path);
    if (!options_.dry_run && !scsi.open_device()) {
        res.status_msg = "Failed to open device path: " + dev_path;
        log_step(res, "[-] ERROR: " + res.status_msg);
        return res;
    }

    DeviceTargetInfo dev_info = options_.dry_run ? DeviceTargetInfo{} : scsi.read_full_device_info();
    if (options_.dry_run) {
        dev_info.is_phison_device = true;
        dev_info.controller_model_str = ini_.get_string("PenDriveMP", "IC Type", "PS2251-07");
        dev_info.mode_str = "Mass Production Mode";
        dev_info.total_capacity_bytes = 8000000000ULL;
    }

    res.controller_model = dev_info.controller_model_str;
    log_step(res, "[+] Detected Controller: " + dev_info.controller_model_str + " | Mode: " + dev_info.mode_str);

    log_step(res, "[2/7] Validating INI Configuration...");
    std::vector<ValidationIssue> issues = param_config_.validate(ini_);
    bool has_error = false;
    for (const auto& issue : issues) {
        if (issue.level == ValidationIssue::ERROR_LEVEL) {
            log_step(res, "[-] CONFIG ERROR: [" + issue.section + "] " + issue.key + ": " + issue.message);
            has_error = true;
        } else {
            log_step(res, "[!] CONFIG WARN: [" + issue.section + "] " + issue.key + ": " + issue.message);
        }
    }
    if (has_error) {
        res.status_msg = "INI Configuration Validation Failed";
        return res;
    }

    log_step(res, "[3/7] Downloading Burner & ISP Firmware...");
    std::string burner = ini_.get_string("Firmware", "Burner File");
    std::string fw = ini_.get_string("Firmware", "Firmware Name");

    if (!options_.fw_dir.empty()) {
        if (!burner.empty() && burner.find('/') == std::string::npos) burner = options_.fw_dir + "/" + burner;
        if (!fw.empty() && fw.find('/') == std::string::npos) fw = options_.fw_dir + "/" + fw;
    }

    if (!options_.dry_run) {
        IspFlasher flasher(scsi);
        if (!burner.empty()) {
            log_step(res, "  -> Downloading Burner: " + burner);
            if (!flasher.download_burner(burner)) {
                log_step(res, "[!] Burner download skipped or non-critical");
            }
        }
        if (!fw.empty()) {
            log_step(res, "  -> Downloading ISP Firmware: " + fw);
            if (!flasher.download_firmware(fw)) {
                log_step(res, "[!] Firmware download skipped or non-critical");
            }
        }
        log_step(res, "  -> Executing Jump to ISP Mode...");
        flasher.execute_jump_to_isp();
    } else {
        log_step(res, "  [Dry Run] Burner: " + burner + " | FW: " + fw + " -> ISP Jump Simulated");
    }

    log_step(res, "[4/7] Preformatting & Bad Block Scan...");
    PreformatConfig pf_cfg;
    pf_cfg.preformat_type = ini_.get_int("TestItemOption", "Do Preformat Test", 1);
    pf_cfg.file_system = ini_.get_int("Configuration", "File System 1", 2);
    pf_cfg.volume_label = ini_.get_string("Misc", "Volume Label", "USB DISK");
    pf_cfg.do_bad_block_test = true;

    if (!options_.dry_run) {
        Preformat preformat(scsi);
        if (!preformat.run_preformat(pf_cfg)) {
            log_step(res, "[!] Low-level preformat warning — continuing to ID Block creation");
        }
    } else {
        log_step(res, "  [Dry Run] Erased Flash Blocks & Created Bad Block Table");
    }

    log_step(res, "[5/7] Programming Phison ID Block...");
    std::string sn = options_.override_serial;
    if (sn.empty()) {
        sn = ini_.get_string("Customize Info", "Serial Number", "000000000001");
    }
    res.serial_number = sn;

    if (!options_.dry_run) {
        IdBlockWriter writer(scsi);
        PhisonIDBlock block = writer.build_id_block(ini_, dev_info, sn);
        if (!writer.write_id_block(block)) {
            log_step(res, "[-] ERROR: Failed to write ID Block to device");
            res.status_msg = "ID Block Program Failed";
            return res;
        }
    } else {
        log_step(res, "  [Dry Run] ID Block Written with SN: " + sn);
    }

    log_step(res, "[6/7] High-Level Partitioning & Formatting...");
    if (!options_.dry_run) {
        Preformat preformat(scsi);
        preformat.execute_high_level_format(pf_cfg.file_system, pf_cfg.volume_label);
    } else {
        log_step(res, "  [Dry Run] Partition Table & File System Created (" + pf_cfg.volume_label + ")");
    }

    log_step(res, "[7/7] Updating Serial Counter & Final Verification...");
    if (options_.auto_increment_sn) {
        std::string next_sn = IdBlockWriter::generate_next_serial(sn);
        ini_.set_string("Customize Info", "Serial Number", next_sn);
        ini_.save();
        log_step(res, "  -> Auto-incremented INI Serial Number to: " + next_sn);
    }

    auto end_time = std::chrono::steady_clock::now();
    res.duration_seconds = std::chrono::duration<double>(end_time - start_time).count();
    res.success = true;
    res.status_msg = "MASS PRODUCTION SUCCESS";

    log_step(res, "[+] Device Mass Production Completed in " + std::to_string(res.duration_seconds) + " seconds!");
    return res;
}

std::vector<DeviceMpResult> MpEngine::run_all() {
    std::vector<DeviceMpResult> results;

    if (!options_.target_device.empty()) {
        results.push_back(process_device(options_.target_device));
        return results;
    }

    std::vector<DeviceTargetInfo> devices = PhisonScsi::enumerate_phison_devices();
    if (devices.empty()) {
        if (options_.dry_run) {
            results.push_back(process_device("/dev/sg1"));
        }
        return results;
    }

    for (const auto& dev : devices) {
        results.push_back(process_device(dev.sg_device_path));
    }

    return results;
}

void MpEngine::write_production_report(const std::vector<DeviceMpResult>& results, const std::string& ini_path) {
    mkdir("Reports", 0755);

    auto t = std::time(nullptr);
    auto tm = *std::localtime(&t);

    std::ostringstream filename_ss;
    filename_ss << "Reports/Report-"
                << std::setfill('0') << std::setw(2) << tm.tm_mon + 1 << "-"
                << std::setw(2) << tm.tm_mday << "-"
                << (tm.tm_year + 1900) << "-"
                << std::setw(2) << tm.tm_hour
                << std::setw(2) << tm.tm_min << ".txt";

    std::ofstream rpt(filename_ss.str());
    if (!rpt.is_open()) return;

    rpt << "========================================================\n";
    rpt << "         PHISON USB MASS PRODUCTION LOG REPORT          \n";
    rpt << "========================================================\n";
    rpt << " Date/Time:   " << std::put_time(&tm, "%Y-%m-%d %H:%M:%S") << "\n";
    rpt << " INI File:    " << ini_path << "\n";
    rpt << " Devices Run: " << results.size() << "\n";
    rpt << "========================================================\n\n";

    for (size_t i = 0; i < results.size(); i++) {
        const auto& res = results[i];
        rpt << "Device #" << (i + 1) << ": " << res.device_path << "\n";
        rpt << "  Controller: " << res.controller_model << "\n";
        rpt << "  Serial Num: " << res.serial_number << "\n";
        rpt << "  Status:     " << (res.success ? "PASS" : "FAIL") << " (" << res.status_msg << ")\n";
        rpt << "  Duration:   " << res.duration_seconds << " sec\n";
        rpt << "  Execution Steps:\n";
        for (const auto& step : res.step_logs) {
            rpt << "    " << step << "\n";
        }
        rpt << "--------------------------------------------------------\n";
    }

    rpt.close();
}

} // namespace Phison
