#include "suite_common.hpp"

namespace Suite {

void print_banner() {
    std::cout << ANSI_CYAN << ANSI_BOLD
              << "===================================================================\n"
              << "          PHISON MULTI-GENERATION FACTORY UTILITY SUITE           \n"
              << "               Mass Production, Sorting & Diagnostics              \n"
              << "===================================================================\n"
              << ANSI_RESET;
}

void print_version() {
    print_banner();
    std::cout << ANSI_BOLD << "Phison Suite Version: " << ANSI_GREEN << "v3.81.12-Linux-Unified" << ANSI_RESET << "\n"
              << "Build Architecture : POSIX x86_64 / SCSI Generic (SG_IO)\n"
              << "Supported Chips    : PS2251-32/33/38/50/60/61/67/68 (Legacy USB 2.0)\n"
              << "                     PS2251-01/03/07/08/09/11/2309/2319 (Modern USB 3.0)\n"
              << "Safety Protection  : Active Cross-Generation Hardware Isolation\n\n";
}

void log_info(const std::string &msg) {
    std::cout << ANSI_BLUE << "[*] " << msg << ANSI_RESET << std::endl;
}

void log_success(const std::string &msg) {
    std::cout << ANSI_GREEN << "[+] " << msg << ANSI_RESET << std::endl;
}

void log_warn(const std::string &msg) {
    std::cout << ANSI_YELLOW << "[!] WARN: " << msg << ANSI_RESET << std::endl;
}

void log_error(const std::string &msg) {
    std::cerr << ANSI_RED << "[-] ERROR: " << msg << ANSI_RESET << std::endl;
}

void log_critical(const std::string &msg) {
    std::cerr << ANSI_RED << ANSI_BOLD << "\n[CRITICAL SAFETY GUARD BLOCK]\n" 
              << msg << ANSI_RESET << "\n" << std::endl;
}

} // namespace Suite
