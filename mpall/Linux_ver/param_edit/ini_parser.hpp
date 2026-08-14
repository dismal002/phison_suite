#ifndef INI_PARSER_HPP
#define INI_PARSER_HPP

#include <string>
#include <vector>
#include <map>
#include <memory>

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
    std::map<std::string, size_t> key_index_map; // lowercase key -> index in entries
};

class IniParser {
public:
    IniParser() = default;

    bool load_from_file(const std::string& filename);
    bool save_to_file(const std::string& filename) const;
    void load_from_string(const std::string& content);
    std::string to_string() const;

    bool has_section(const std::string& section_name) const;
    bool has_key(const std::string& section_name, const std::string& key_name) const;

    std::string get_string(const std::string& section_name, const std::string& key_name, const std::string& default_val = "") const;
    int get_int(const std::string& section_name, const std::string& key_name, int default_val = 0) const;

    void set_string(const std::string& section_name, const std::string& key_name, const std::string& value);
    void set_int(const std::string& section_name, const std::string& key_name, int value);
    void remove_key(const std::string& section_name, const std::string& key_name);

    std::vector<std::string> get_section_names() const;
    std::vector<std::pair<std::string, std::string>> get_section_entries(const std::string& section_name) const;

private:
    std::vector<IniSection> sections_;
    std::map<std::string, size_t> section_index_map_; // lowercase section name -> index in sections_

    static std::string trim(const std::string& str);
    static std::string to_lower(const std::string& str);
    size_t get_or_create_section(const std::string& section_name);
};

} // namespace Phison

#endif // INI_PARSER_HPP
