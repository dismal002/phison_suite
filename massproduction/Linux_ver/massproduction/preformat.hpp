#ifndef PREFORMAT_HPP
#define PREFORMAT_HPP

#include "phison_scsi.hpp"
#include <string>
#include <cstdint>

namespace Phison {

struct PreformatConfig {
    int preformat_type;      // 0 = Full Erase & Scan, 1 = Low Level, 2 = High Level Only
    uint64_t target_capacity_mb;
    int file_system;         // 1 = FAT16, 2 = FAT32, 3 = exFAT
    std::string volume_label;
    bool do_bad_block_test;
};

class Preformat {
public:
    explicit Preformat(PhisonScsi& scsi);

    bool run_preformat(const PreformatConfig& config);
    bool execute_low_level_erase();
    bool execute_high_level_format(int file_system, const std::string& volume_label);

private:
    PhisonScsi& scsi_;

    bool create_mbr_partition_table(uint64_t total_sectors, int file_system);
};

} // namespace Phison

#endif // PREFORMAT_HPP
