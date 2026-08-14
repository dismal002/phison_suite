#ifndef SORTING_TOOL_H
#define SORTING_TOOL_H

#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>

#include "../sortlibrary_dll/sort_library.h"
#include "../sortlibrary_dll/sort_sorting.h"
#include "../sortlibrary_dll/sort_flash.h"
#include "../sortlibrary_dll/sort_cnt_command.h"
#include "../sortlibrary_dll/sort_isp.h"
#include "../sortlibrary_dll/sort_ini.h"
#include "../massproduction_dll/massproduction_dll.h"

/* Operational Modes */
enum class SortOperationMode {
    FLASH,      /* Full Mass Production & Pretest Flashing Workflow */
    SORTING,    /* NAND Sorting & BIN Assignment Only */
    ISP,        /* Firmware Burner Downloader Only */
    INFO        /* Device Query & Flash ID Inspection */
};

/* Command Line Options */
struct sort_cli_opts_t {
    std::string ini_path = "./MP.ini";
    std::string device_path = "";
    SortOperationMode mode = SortOperationMode::FLASH;
    bool scan_only = false;
    bool verbose = false;
    
    /* Lot Metadata Tracking */
    std::string lot_number = "DEFAULT_LOT";
    std::string pc_number = "PC_01";
    std::string working_number = "WORK_01";
    std::string serial_number = "SN00000001";
    
    /* Sorting Options */
    uint16_t controller_model = SORT_CTRL_PS2309_19;
    uint8_t pretest_mode = SORT_PRETEST_MODE_LOW_LEVEL;
};

/* Scanned Device Information */
struct sort_device_info_t {
    std::string path;
    std::string vendor;
    std::string model;
    std::string rev;
    bool is_phison_target = false;
    sort_flash_id_t flash_id;
};

/* Application Function Declarations */
void sort_print_banner();
void sort_print_usage(const char *prog_name);
int sort_scan_devices(std::vector<sort_device_info_t> &out_devices);
int sort_execute_pipeline(const sort_cli_opts_t &opts);

#endif /* SORTING_TOOL_H */
