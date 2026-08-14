#ifndef INI_PARSER_HPP
#define INI_PARSER_HPP

#include <string>
#include <vector>
#include <map>
#include <iostream>
#include <cstdint>

namespace Phison {

struct IniEntry {
    std::string key;
    std::string value;
    std::string raw_line;
    bool is_comment_or_blank;
};

struct IniSection {
    std::string name;
    std::vector<IniEntry> entries;
    std::map<std::string, size_t> key_map;
};

class IniParser {
public:
    IniParser() = default;
    explicit IniParser(const std::string& filepath);

    bool load(const std::string& filepath);
    bool save(const std::string& filepath = "") const;

    bool has_section(const std::string& section) const;
    bool has_key(const std::string& section, const std::string& key) const;

    std::string get_string(const std::string& section, const std::string& key, const std::string& default_val = "") const;
    int get_int(const std::string& section, const std::string& key, int default_val = 0) const;
    uint32_t get_hex(const std::string& section, const std::string& key, uint32_t default_val = 0) const;
    bool get_bool(const std::string& section, const std::string& key, bool default_val = false) const;

    void set_string(const std::string& section, const std::string& key, const std::string& value);
    void set_int(const std::string& section, const std::string& key, int value);

    std::vector<std::string> get_sections() const;
    const std::vector<IniEntry>* get_section_entries(const std::string& section) const;

    const std::string& get_filepath() const { return filepath_; }

private:
    std::string filepath_;
    std::vector<IniSection> sections_;
    std::map<std::string, size_t> section_map_;

    static std::string trim(const std::string& str);
    static std::string to_lower(const std::string& str);
};

} // namespace Phison

#endif // INI_PARSER_HPP
