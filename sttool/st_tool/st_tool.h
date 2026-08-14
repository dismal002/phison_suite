#ifndef ST_TOOL_H
#define ST_TOOL_H

#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <cstring>

#include "../stlibrary_dll/st_library.h"
#include "../stlibrary_dll/st_sorting.h"
#include "../stlibrary_dll/st_flash.h"
#include "../stlibrary_dll/st_cnt_command.h"
#include "../stlibrary_dll/st_isp.h"
#include "../stlibrary_dll/st_ini.h"
#include "../mpall_dll/mpall_dll.h"

/* Operational Modes */
enum class STOperationMode {
    FLASH,      /* Full MPALL & Pretest Flashing Workflow */
    SORTING,    /* NAND Sorting & BIN Assignment Only */
    ISP,        /* Firmware Burner Downloader Only */
    INFO        /* Device Query & Flash ID Inspection */
};

/* Command Line Options */
struct st_cli_opts_t {
    std::string ini_path = "./MP.ini";
    std::string device_path = "";
    STOperationMode mode = STOperationMode::FLASH;
    bool scan_only = false;
    bool verbose = false;
    
    /* Lot Metadata Tracking */
    std::string lot_number = "DEFAULT_LOT";
    std::string pc_number = "PC_01";
    std::string working_number = "WORK_01";
    std::string serial_number = "SN00000001";
    
    /* Sorting Options */
    uint16_t controller_model = ST_CTRL_PS2309_19;
    uint8_t pretest_mode = ST_PRETEST_MODE_LOW_LEVEL;
};

/* Scanned Device Information */
struct st_device_info_t {
    std::string path;
    std::string vendor;
    std::string model;
    std::string rev;
    bool is_phison_target = false;
    st_flash_id_t flash_id;
};

/* Application Function Declarations */
void st_print_banner();
void st_print_usage(const char *prog_name);
int st_scan_devices(std::vector<st_device_info_t> &out_devices);
int st_execute_pipeline(const st_cli_opts_t &opts);

#endif /* ST_TOOL_H */
