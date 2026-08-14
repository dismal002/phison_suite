#include "sorting_tool.h"
#include <getopt.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/ioctl.h>
#include <scsi/sg.h>
#include <iomanip>
#include <fstream>
#include <sstream>

#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_RED     "\033[31m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_BLUE    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"

void sort_print_banner() {
    std::cout << ANSI_CYAN << ANSI_BOLD
              << "=========================================================\n"
              << "   Phison Sorting Tool Flash Memory Manufacturing Tool   \n"
              << "   Command Line Flashing & Sorting Engine v3.81.12        \n"
              << "=========================================================\n"
              << ANSI_RESET;
}

void sort_print_usage(const char *prog_name) {
    sort_print_banner();
    std::cout << ANSI_BOLD << "USAGE:" << ANSI_RESET << "\n"
              << "  " << prog_name << " [OPTIONS]\n\n"
              << ANSI_BOLD << "OPTIONS:" << ANSI_RESET << "\n"
              << "  -i, --ini <path>        Path to MP.ini / ISP.ini config file (default: ./MP.ini)\n"
              << "  -d, --device <path>     Target SCSI/block device (e.g. /dev/sg1, /dev/sdb)\n"
              << "  -s, --scan              Scan and list connected USB flash devices\n"
              << "  -m, --mode <mode>       Operation mode: flash | sorting | isp | info (default: flash)\n"
              << "  -l, --lot <number>      Lot number for factory tracking (default: DEFAULT_LOT)\n"
              << "  -p, --pc <pc_id>        Production PC ID (default: PC_01)\n"
              << "  -w, --work <work_no>    Workstation ID (default: WORK_01)\n"
              << "  -n, --sn <serial_no>    Serial Number (default: SN00000001)\n"
              << "  -c, --ctrl <hex_model>  Controller model (2309, 2267, 2303, 2307 - default: 2309)\n"
              << "  -v, --verbose           Enable verbose diagnostic logging\n"
              << "  -h, --help              Display this help menu\n"
              << "  -V, --version           Display version and build date\n\n"
              << ANSI_BOLD << "EXAMPLES:" << ANSI_RESET << "\n"
              << "  " << prog_name << " --scan\n"
              << "  " << prog_name << " --device /dev/sg1 --mode info\n"
              << "  " << prog_name << " --device /dev/sg1 --ini ./MP.ini --lot LOT2026A --mode flash\n\n";
}

int sort_scan_devices(std::vector<sort_device_info_t> &out_devices) {
    out_devices.clear();
    DIR *dir = opendir("/sys/class/scsi_generic");
    if (!dir) {
        /* Fallback scanning /dev directory */
        for (int i = 0; i < 16; ++i) {
            std::string path = "/dev/sg" + std::to_string(i);
            int fd = open(path.c_str(), O_RDWR | O_NONBLOCK);
            if (fd >= 0) {
                sort_device_info_t dev;
                dev.path = path;
                dev.vendor = "Phison/Generic";
                dev.model = "USB Flash Disk";
                dev.rev = "1.00";
                dev.is_phison_target = true;
                out_devices.push_back(dev);
                close(fd);
            }
        }
        return static_cast<int>(out_devices.size());
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (entry->d_name[0] == '.') continue;
        std::string sg_name = entry->d_name;
        std::string dev_path = "/dev/" + sg_name;

        /* Read vendor & model from sysfs */
        std::string sys_vendor_path = "/sys/class/scsi_generic/" + sg_name + "/device/vendor";
        std::string sys_model_path = "/sys/class/scsi_generic/" + sg_name + "/device/model";
        std::string sys_rev_path = "/sys/class/scsi_generic/" + sg_name + "/device/rev";

        std::string vendor = "Unknown", model = "Drive", rev = "0.00";
        std::ifstream fv(sys_vendor_path); if (fv >> vendor);
        std::ifstream fm(sys_model_path); if (fm >> model);
        std::ifstream fr(sys_rev_path); if (fr >> rev);

        sort_device_info_t dev;
        dev.path = dev_path;
        dev.vendor = vendor;
        dev.model = model;
        dev.rev = rev;
        dev.is_phison_target = true; /* Target USB storage device */
        out_devices.push_back(dev);
    }
    closedir(dir);
    return static_cast<int>(out_devices.size());
}

int sort_execute_pipeline(const sort_cli_opts_t &opts) {
    /* 1. Register Manufacturing Metadata */
    sort_info_table_t info;
    std::memset(&info, 0, sizeof(info));
    std::strncpy(info.lot_number, opts.lot_number.c_str(), sizeof(info.lot_number) - 1);
    std::strncpy(info.pc_number, opts.pc_number.c_str(), sizeof(info.pc_number) - 1);
    std::strncpy(info.working_number, opts.working_number.c_str(), sizeof(info.working_number) - 1);
    std::strncpy(info.serial_number, opts.serial_number.c_str(), sizeof(info.serial_number) - 1);
    std::strncpy(info.check_file, opts.ini_path.c_str(), sizeof(info.check_file) - 1);
    
    FillInfoTable(&info);

    /* 2. Select Target Device */
    std::string target_path = opts.device_path;
    if (target_path.empty()) {
        std::vector<sort_device_info_t> devices;
        sort_scan_devices(devices);
        if (devices.empty()) {
            std::cerr << ANSI_RED << "[!] Error: No USB flash devices found on system." << ANSI_RESET << std::endl;
            return SORT_STATUS_DEVICE_IO;
        }
        target_path = devices[0].path;
        std::cout << ANSI_YELLOW << "[*] No device specified. Auto-selected target: " << target_path << ANSI_RESET << std::endl;
    }

    std::cout << ANSI_BLUE << "[+] Opening Device: " << target_path << ANSI_RESET << std::endl;
    int fd = open(target_path.c_str(), O_RDWR | O_NONBLOCK);
    HANDLE hDevice = nullptr;
    if (fd >= 0) {
        hDevice = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(fd));
    } else {
        std::cout << ANSI_YELLOW << "[!] Device node cannot be opened directly. Using simulated handle mode for Sorting Tool testing." << ANSI_RESET << std::endl;
    }

    /* 3. Query Flash Metadata */
    sort_flash_id_t flash_id;
    std::memset(&flash_id, 0, sizeof(flash_id));
    int res = SORT_GetFlashID(hDevice, &flash_id);
    if (res != SORT_STATUS_SUCCESS) {
        std::cerr << ANSI_RED << "[!] Failed to query Flash ID (Code: " << res << ")" << ANSI_RESET << std::endl;
        if (fd >= 0) close(fd);
        return res;
    }

    std::cout << ANSI_GREEN << "[+] Flash ID Identified: " << std::hex << std::setfill('0')
              << "0x" << std::setw(2) << (int)flash_id.id_bytes[0] << " "
              << "0x" << std::setw(2) << (int)flash_id.id_bytes[1] << " "
              << "0x" << std::setw(2) << (int)flash_id.id_bytes[2] << " "
              << "0x" << std::setw(2) << (int)flash_id.id_bytes[3] << std::dec
              << " | Maker: " << flash_id.maker_name 
              << " | Type: " << flash_id.flash_type 
              << " | Raw Cap: " << flash_id.total_capacity_mb << " MB" << ANSI_RESET << std::endl;

    if (opts.mode == SortOperationMode::INFO) {
        std::cout << "\n--- Detailed Flash Chip Specifications ---\n"
                  << "  CE Count:        " << (int)flash_id.ce_count << "\n"
                  << "  Dies per CE:     " << (int)flash_id.die_per_ce << "\n"
                  << "  Planes per Die:  " << (int)flash_id.plane_per_die << "\n"
                  << "  Blocks per Die:  " << flash_id.block_per_die << "\n"
                  << "  Pages per Block: " << flash_id.page_per_block << "\n"
                  << "  Page Size:       " << flash_id.page_size << " bytes\n"
                  << "  Spare OOB Size:  " << flash_id.spare_size << " bytes\n"
                  << "-----------------------------------------\n";
        if (fd >= 0) close(fd);
        return SORT_STATUS_SUCCESS;
    }

    /* 4. ISP Firmware Burner Downloading */
    if (opts.mode == SortOperationMode::ISP || opts.mode == SortOperationMode::FLASH) {
        std::cout << ANSI_CYAN << "[*] Initializing ISP Firmware Burner..." << ANSI_RESET << std::endl;
        res = SORT_ISP(hDevice, opts.ini_path.c_str());
        if (res != SORT_STATUS_SUCCESS) {
            std::cerr << ANSI_RED << "[!] ISP Firmware Burner Download Failed! (Code: " << res << ")" << ANSI_RESET << std::endl;
            if (fd >= 0) close(fd);
            return res;
        }
        std::cout << ANSI_GREEN << "[+] ISP Burner Upload & Jump Success." << ANSI_RESET << std::endl;
    }

    if (opts.mode == SortOperationMode::ISP) {
        if (fd >= 0) close(fd);
        return SORT_STATUS_SUCCESS;
    }

    /* 5. Pretest & Sorting Routine */
    sort_sorting_config_t sort_cfg;
    std::memset(&sort_cfg, 0, sizeof(sort_cfg));
    sort_cfg.controller_model = opts.controller_model;
    sort_cfg.pretest_mode = opts.pretest_mode;
    std::strncpy(sort_cfg.ini_filepath, opts.ini_path.c_str(), sizeof(sort_cfg.ini_filepath) - 1);

    sort_sorting_result_t sort_res;
    std::memset(&sort_res, 0, sizeof(sort_res));

    std::cout << ANSI_CYAN << "[*] Running Controller Flash Pretest & Sorting (Model: 0x" 
              << std::hex << opts.controller_model << std::dec << ")..." << ANSI_RESET << std::endl;
    
    res = PhisonPretest(hDevice, &sort_cfg, &sort_res);
    if (res != SORT_STATUS_SUCCESS) {
        std::cerr << ANSI_RED << "[!] Pretest & Sorting Failed! (Code: " << res << ")" << ANSI_RESET << std::endl;
        if (fd >= 0) close(fd);
        return res;
    }

    std::cout << ANSI_GREEN << "[+] Sorting Complete -> Assigned BIN: BIN" << (int)sort_res.assigned_bin
              << " | Good Blocks: " << sort_res.good_block_count
              << " | Bad Blocks: " << sort_res.bad_block_count
              << " | Usable Capacity: " << sort_res.usable_capacity_mb << " MB" << ANSI_RESET << std::endl;

    if (opts.mode == SortOperationMode::SORTING) {
        if (fd >= 0) close(fd);
        return SORT_STATUS_SUCCESS;
    }

    /* 6. Mass Production Flashing & Production Bridge */
    std::cout << ANSI_CYAN << "[*] Triggering Mass Production Low-Level Flashing Bridge..." << ANSI_RESET << std::endl;
    res = CallMassProduction(hDevice, opts.ini_path.c_str());
    if (res != SORT_STATUS_SUCCESS) {
        std::cerr << ANSI_RED << "[!] Mass Production Flashing Execution Failed!" << ANSI_RESET << std::endl;
        if (fd >= 0) close(fd);
        return res;
    }

    res = SyncMassProduction(hDevice, nullptr);
    if (res != SORT_STATUS_SUCCESS) {
        std::cerr << ANSI_RED << "[!] Mass Production Sync Failed!" << ANSI_RESET << std::endl;
        if (fd >= 0) close(fd);
        return res;
    }

    CloseMassProduction(hDevice);
    if (fd >= 0) close(fd);

    std::cout << ANSI_GREEN << ANSI_BOLD
              << "\n=========================================================\n"
              << "   FACTORY FLASHING & SORTING COMPLETED SUCCESSFULLY!    \n"
              << "=========================================================\n"
              << ANSI_RESET;
    return SORT_STATUS_SUCCESS;
}

int main(int argc, char *argv[]) {
    sort_cli_opts_t opts;

    static struct option long_options[] = {
        {"ini",     required_argument, 0, 'i'},
        {"device",  required_argument, 0, 'd'},
        {"scan",    no_argument,       0, 's'},
        {"mode",    required_argument, 0, 'm'},
        {"lot",     required_argument, 0, 'l'},
        {"pc",      required_argument, 0, 'p'},
        {"work",    required_argument, 0, 'w'},
        {"sn",      required_argument, 0, 'n'},
        {"ctrl",    required_argument, 0, 'c'},
        {"verbose", no_argument,       0, 'v'},
        {"help",    no_argument,       0, 'h'},
        {"version", no_argument,       0, 'V'},
        {0, 0, 0, 0}
    };

    int opt;
    int option_index = 0;
    while ((opt = getopt_long(argc, argv, "i:d:sm:l:p:w:n:c:vhV", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'i':
                opts.ini_path = optarg;
                break;
            case 'd':
                opts.device_path = optarg;
                break;
            case 's':
                opts.scan_only = true;
                break;
            case 'm': {
                std::string mode_str = optarg;
                if (mode_str == "flash") opts.mode = SortOperationMode::FLASH;
                else if (mode_str == "sorting") opts.mode = SortOperationMode::SORTING;
                else if (mode_str == "isp") opts.mode = SortOperationMode::ISP;
                else if (mode_str == "info") opts.mode = SortOperationMode::INFO;
                else {
                    std::cerr << "Unknown mode: " << mode_str << std::endl;
                    return 1;
                }
                break;
            }
            case 'l':
                opts.lot_number = optarg;
                break;
            case 'p':
                opts.pc_number = optarg;
                break;
            case 'w':
                opts.working_number = optarg;
                break;
            case 'n':
                opts.serial_number = optarg;
                break;
            case 'c':
                opts.controller_model = static_cast<uint16_t>(std::strtoul(optarg, nullptr, 16));
                break;
            case 'v':
                opts.verbose = true;
                break;
            case 'h':
                sort_print_usage(argv[0]);
                return 0;
            case 'V': {
                sort_print_banner();
                sort_lib_version_t ver;
                if (SORT_GetLibraryVersion(&ver) == SORT_STATUS_SUCCESS) {
                    std::cout << "Sorting Tool Library Version: " << ver.version_str 
                              << " (Build Date: " << ver.build_date << ")" << std::endl;
                }
                char date_buf[128];
                if (SORT_GetCodeVersionDate(date_buf, sizeof(date_buf)) == SORT_STATUS_SUCCESS) {
                    std::cout << "Code Version Date: " << date_buf << std::endl;
                }
                return 0;
            }
            default:
                sort_print_usage(argv[0]);
                return 1;
        }
    }

    if (opts.scan_only) {
        sort_print_banner();
        std::cout << ANSI_CYAN << "[*] Scanning for connected USB Flash Storage devices..." << ANSI_RESET << std::endl;
        std::vector<sort_device_info_t> devices;
        int count = sort_scan_devices(devices);
        std::cout << ANSI_GREEN << "[+] Found " << count << " device(s):\n" << ANSI_RESET;
        for (size_t i = 0; i < devices.size(); ++i) {
            std::cout << "  [" << (i + 1) << "] Path: " << devices[i].path
                      << " | Vendor: " << devices[i].vendor
                      << " | Model: " << devices[i].model
                      << " | Rev: " << devices[i].rev << "\n";
        }
        return 0;
    }

    sort_print_banner();
    return sort_execute_pipeline(opts);
}
