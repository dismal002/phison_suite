#ifndef SUITE_COMMON_HPP
#define SUITE_COMMON_HPP

#include <string>
#include <vector>
#include <iostream>
#include <iomanip>
#include <cstdint>
#include <cstring>

#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_RED     "\033[31m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_BLUE    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_WHITE   "\033[37m"

namespace Suite {

void print_banner();
void print_version();
void log_info(const std::string &msg);
void log_success(const std::string &msg);
void log_warn(const std::string &msg);
void log_error(const std::string &msg);
void log_critical(const std::string &msg);

} // namespace Suite

#endif // SUITE_COMMON_HPP
