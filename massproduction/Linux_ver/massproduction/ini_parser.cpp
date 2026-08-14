#include "ini_parser.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace Phison {

IniParser::IniParser(const std::string& filepath) {
    load(filepath);
}

std::string IniParser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string IniParser::to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return std::tolower(c); });
    return result;
}

bool IniParser::load(const std::string& filepath) {
    filepath_ = filepath;
    sections_.clear();
    section_map_.clear();

    std::ifstream file(filepath);
    if (!file.is_open()) {
        return false;
    }

    std::string current_section_name = "";
    std::string line;

    while (std::getline(file, line)) {
        std::string trimmed = trim(line);

        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') {
            if (!sections_.empty()) {
                IniEntry entry;
                entry.key = "";
                entry.value = "";
                entry.raw_line = line;
                entry.is_comment_or_blank = true;
                sections_.back().entries.push_back(entry);
            }
            continue;
        }

        if (trimmed.front() == '[' && trimmed.back() == ']') {
            current_section_name = trim(trimmed.substr(1, trimmed.size() - 2));
            std::string lower_sec = to_lower(current_section_name);

            if (section_map_.find(lower_sec) == section_map_.end()) {
                IniSection sec;
                sec.name = current_section_name;
                sections_.push_back(sec);
                section_map_[lower_sec] = sections_.size() - 1;
            }
            continue;
        }

        size_t eq_pos = trimmed.find('=');
        if (eq_pos != std::string::npos) {
            std::string key = trim(trimmed.substr(0, eq_pos));
            std::string value = trim(trimmed.substr(eq_pos + 1));

            if (sections_.empty()) {
                IniSection default_sec;
                default_sec.name = "Global";
                sections_.push_back(default_sec);
                section_map_["global"] = 0;
            }

            IniSection& sec = sections_.back();
            std::string lower_key = to_lower(key);

            IniEntry entry;
            entry.key = key;
            entry.value = value;
            entry.raw_line = line;
            entry.is_comment_or_blank = false;

            sec.entries.push_back(entry);
            sec.key_map[lower_key] = sec.entries.size() - 1;
        }
    }

    file.close();
    return true;
}

bool IniParser::save(const std::string& filepath) const {
    std::string out_path = filepath.empty() ? filepath_ : filepath;
    if (out_path.empty()) return false;

    std::ofstream file(out_path);
    if (!file.is_open()) return false;

    for (const auto& sec : sections_) {
        file << "[" << sec.name << "]\n";
        for (const auto& entry : sec.entries) {
            if (entry.is_comment_or_blank) {
                file << entry.raw_line << "\n";
            } else {
                file << entry.key << "=" << entry.value << "\n";
            }
        }
        file << "\n";
    }

    file.close();
    return true;
}

bool IniParser::has_section(const std::string& section) const {
    return section_map_.find(to_lower(section)) != section_map_.end();
}

bool IniParser::has_key(const std::string& section, const std::string& key) const {
    auto sec_it = section_map_.find(to_lower(section));
    if (sec_it == section_map_.end()) return false;

    const auto& sec = sections_[sec_it->second];
    return sec.key_map.find(to_lower(key)) != sec.key_map.end();
}

std::string IniParser::get_string(const std::string& section, const std::string& key, const std::string& default_val) const {
    auto sec_it = section_map_.find(to_lower(section));
    if (sec_it == section_map_.end()) return default_val;

    const auto& sec = sections_[sec_it->second];
    auto key_it = sec.key_map.find(to_lower(key));
    if (key_it == sec.key_map.end()) return default_val;

    return sec.entries[key_it->second].value;
}

int IniParser::get_int(const std::string& section, const std::string& key, int default_val) const {
    std::string val = get_string(section, key);
    if (val.empty()) return default_val;
    try {
        return std::stoi(val, nullptr, 0);
    } catch (...) {
        return default_val;
    }
}

uint32_t IniParser::get_hex(const std::string& section, const std::string& key, uint32_t default_val) const {
    std::string val = get_string(section, key);
    if (val.empty()) return default_val;
    try {
        return static_cast<uint32_t>(std::stoul(val, nullptr, 16));
    } catch (...) {
        return default_val;
    }
}

bool IniParser::get_bool(const std::string& section, const std::string& key, bool default_val) const {
    std::string val = to_lower(get_string(section, key));
    if (val.empty()) return default_val;
    if (val == "1" || val == "true" || val == "yes" || val == "enable" || val == "on") return true;
    if (val == "0" || val == "false" || val == "no" || val == "disable" || val == "off") return false;
    return default_val;
}

void IniParser::set_string(const std::string& section, const std::string& key, const std::string& value) {
    std::string lower_sec = to_lower(section);
    std::string lower_key = to_lower(key);

    auto sec_it = section_map_.find(lower_sec);
    if (sec_it == section_map_.end()) {
        IniSection sec;
        sec.name = section;
        sections_.push_back(sec);
        section_map_[lower_sec] = sections_.size() - 1;
        sec_it = section_map_.find(lower_sec);
    }

    IniSection& sec = sections_[sec_it->second];
    auto key_it = sec.key_map.find(lower_key);

    if (key_it != sec.key_map.end()) {
        sec.entries[key_it->second].value = value;
    } else {
        IniEntry entry;
        entry.key = key;
        entry.value = value;
        entry.raw_line = key + "=" + value;
        entry.is_comment_or_blank = false;
        sec.entries.push_back(entry);
        sec.key_map[lower_key] = sec.entries.size() - 1;
    }
}

void IniParser::set_int(const std::string& section, const std::string& key, int value) {
    set_string(section, key, std::to_string(value));
}

std::vector<std::string> IniParser::get_sections() const {
    std::vector<std::string> result;
    for (const auto& sec : sections_) {
        result.push_back(sec.name);
    }
    return result;
}

const std::vector<IniEntry>* IniParser::get_section_entries(const std::string& section) const {
    auto sec_it = section_map_.find(to_lower(section));
    if (sec_it == section_map_.end()) return nullptr;
    return &sections_[sec_it->second].entries;
}

} // namespace Phison
