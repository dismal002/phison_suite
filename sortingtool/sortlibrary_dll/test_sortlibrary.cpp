#include <iostream>
#include <vector>
#include <cstring>
#include <cassert>
#include "sort_library.h"
#include "sort_ini.h"
#include "sort_isp.h"

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  Testing Sorting Tool Shared Library (Linux)  " << std::endl;
    std::cout << "==========================================" << std::endl;

    /* 1. Test Library Version */
    sort_lib_version_t ver;
    int res = SORT_GetLibraryVersion(&ver);
    assert(res == SORT_STATUS_SUCCESS);
    std::cout << "[+] Library Version: " << ver.version_str << " (Build Date: " << ver.build_date << ")" << std::endl;

    char version_str[128];
    SORT_GetCodeVersionDate(version_str, sizeof(version_str));
    std::cout << "[+] Code Version Date: " << version_str << std::endl;

    /* 2. Test Flash Identification */
    sort_flash_id_t flash_id;
    res = SORT_GetFlashID(nullptr, &flash_id);
    assert(res == SORT_STATUS_SUCCESS);
    std::cout << "[+] Flash ID: " 
              << std::hex << (int)flash_id.id_bytes[0] << " "
              << (int)flash_id.id_bytes[1] << " "
              << (int)flash_id.id_bytes[2] << " "
              << (int)flash_id.id_bytes[3] << std::dec
              << " (" << flash_id.maker_name << " " << flash_id.flash_type << ")" << std::endl;

    /* 3. Test Controller Sorting Routines */
    sort_sorting_config_t cfg;
    std::memset(&cfg, 0, sizeof(cfg));
    cfg.controller_model = SORT_CTRL_PS2309_19;
    cfg.pretest_mode = SORT_PRETEST_MODE_LOW_LEVEL;
    
    sort_sorting_result_t sresult;
    res = PhisonPretest(nullptr, &cfg, &sresult);
    assert(res == SORT_STATUS_SUCCESS);
    std::cout << "[+] Pretest Assignment: BIN" << (int)sresult.assigned_bin 
              << " | Good Blocks: " << sresult.good_block_count 
              << " | Usable Cap: " << sresult.usable_capacity_mb << " MB" << std::endl;

    /* Test Controller-specific sorting handlers */
    res = C2267FlashSorting(nullptr, &cfg, &sresult);
    assert(res == SORT_STATUS_SUCCESS);

    res = Micron16nmTLCFlashSorting(nullptr, &cfg, &sresult);
    assert(res == SORT_STATUS_SUCCESS);

    /* 4. Test INI Config Parser */
    char buf[128];
    sort_ini_get_string("./non_existent.ini", "General", "MPProgram", "v372_0B", buf, sizeof(buf));
    assert(std::strcmp(buf, "v372_0B") == 0);
    std::cout << "[+] POSIX INI Parser Default Fallback: " << buf << std::endl;

    /* 5. Test ISP Burner Downloader */
    res = SORT_ISP(nullptr, nullptr);
    assert(res == SORT_STATUS_SUCCESS);
    std::cout << "[+] SORT_ISP Firmware Burner Downloader initialized OK." << std::endl;

    /* 6. Test libmassproduction.so Bridge Integration */
    res = CallMassProduction(nullptr, nullptr);
    assert(res == SORT_STATUS_SUCCESS);
    res = SyncMassProduction(nullptr, nullptr);
    assert(res == SORT_STATUS_SUCCESS);
    res = CloseMassProduction(nullptr);
    assert(res == SORT_STATUS_SUCCESS);

    /* 7. Test BCH ECC Codec */
    std::vector<uint8_t> test_data(1024, 0xA5);
    std::vector<uint8_t> parity(BCH_1023_278_PARITY_LEN, 0);
    int err_cnt = 0;
    
    res = BCH_1023_278_Encode(test_data.data(), test_data.size(), parity.data(), parity.size(), &err_cnt);
    assert(res == SORT_STATUS_SUCCESS);

    test_data[10] ^= 0x01;
    uint32_t syndrome = 0;
    int corrected_bits = 0;
    res = BCH_1023_278_Decode(test_data.data(), test_data.size(), parity.data(), parity.size(), &syndrome, 8, &corrected_bits);
    assert(res == SORT_STATUS_SUCCESS);
    std::cout << "[+] BCH(1023, 278) Codec Corrected Bit Flips: " << corrected_bits << std::endl;

    std::cout << "==========================================" << std::endl;
    std::cout << "  ALL SORTING TOOL + MASS PRODUCTION TESTS PASSED!  " << std::endl;
    std::cout << "==========================================" << std::endl;
    return 0;
}
