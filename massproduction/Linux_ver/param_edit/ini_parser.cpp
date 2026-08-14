#include "ini_parser.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace Phison {

std::string IniParser::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

std::string IniParser::to_lower(const std::string& str) {
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c){ return std::tolower(c); });
    return result;
}

bool IniParser::load_from_file(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    std::stringstream buffer;
    buffer << file.rdbuf();
    load_from_string(buffer.str());
    return true;
}

bool IniParser::save_to_file(const std::string& filename) const {
    std::ofstream file(filename, std::ios::trunc);
    if (!file.is_open()) return false;
    file << to_string();
    return true;
}

void IniParser::load_from_string(const std::string& content) {
    sections_.clear();
    section_index_map_.clear();

    std::stringstream ss(content);
    std::string line;
    std::string current_sec_name = "";
    size_t current_sec_idx = 0;

    // Start with default empty section for comments at top of file
    sections_.push_back({"", {}, {}});
    section_index_map_[""] = 0;

    while (std::getline(ss, line)) {
        std::string trimmed = trim(line);

        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') {
            IniEntry entry;
            entry.key = "";
            entry.value = "";
            entry.raw_line = line;
            entry.is_comment_or_blank = true;
            sections_[current_sec_idx].entries.push_back(entry);
            continue;
        }

        if (trimmed.front() == '[' && trimmed.back() == ']') {
            current_sec_name = trim(trimmed.substr(1, trimmed.length() - 2));
            current_sec_idx = get_or_create_section(current_sec_name);
            continue;
        }

        size_t eq_pos = trimmed.find('=');
        if (eq_pos != std::string::npos) {
            std::string k = trim(trimmed.substr(0, eq_pos));
            std::string v = trim(trimmed.substr(eq_pos + 1));
            std::string k_lower = to_lower(k);

            IniEntry entry;
            entry.key = k;
            entry.value = v;
            entry.raw_line = k + "=" + v;
            entry.is_comment_or_blank = false;

            IniSection& sec = sections_[current_sec_idx];
            if (sec.key_index_map.find(k_lower) != sec.key_index_map.end()) {
                // Update existing
                size_t e_idx = sec.key_index_map[k_lower];
                sec.entries[e_idx] = entry;
            } else {
                sec.key_index_map[k_lower] = sec.entries.size();
                sec.entries.push_back(entry);
            }
        } else {
            // Unparsed line
            IniEntry entry;
            entry.key = "";
            entry.value = "";
            entry.raw_line = line;
            entry.is_comment_or_blank = true;
            sections_[current_sec_idx].entries.push_back(entry);
        }
    }
}

std::string IniParser::to_string() const {
    std::stringstream ss;
    for (const auto& sec : sections_) {
        if (!sec.name.empty()) {
            ss << "[" << sec.name << "]\n";
        }
        for (const auto& entry : sec.entries) {
            if (entry.is_comment_or_blank) {
                ss << entry.raw_line << "\n";
            } else {
                ss << entry.key << "=" << entry.value << "\n";
            }
        }
        if (!sec.entries.empty() && sec.entries.back().is_comment_or_blank == false) {
            ss << "\n";
        }
    }
    return ss.str();
}

size_t IniParser::get_or_create_section(const std::string& section_name) {
    std::string sec_lower = to_lower(section_name);
    auto it = section_index_map_.find(sec_lower);
    if (it != section_index_map_.end()) {
        return it->second;
    }
    size_t new_idx = sections_.size();
    sections_.push_back({section_name, {}, {}});
    section_index_map_[sec_lower] = new_idx;
    return new_idx;
}

bool IniParser::has_section(const std::string& section_name) const {
    return section_index_map_.find(to_lower(section_name)) != section_index_map_.end();
}

bool IniParser::has_key(const std::string& section_name, const std::string& key_name) const {
    std::string sec_lower = to_lower(section_name);
    auto sec_it = section_index_map_.find(sec_lower);
    if (sec_it == section_index_map_.end()) return false;
    const IniSection& sec = sections_[sec_it->second];
    return sec.key_index_map.find(to_lower(key_name)) != sec.key_index_map.end();
}

std::string IniParser::get_string(const std::string& section_name, const std::string& key_name, const std::string& default_val) const {
    std::string sec_lower = to_lower(section_name);
    auto sec_it = section_index_map_.find(sec_lower);
    if (sec_it == section_index_map_.end()) return default_val;
    const IniSection& sec = sections_[sec_it->second];
    auto key_it = sec.key_index_map.find(to_lower(key_name));
    if (key_it == sec.key_index_map.end()) return default_val;
    return sec.entries[key_it->second].value;
}

int IniParser::get_int(const std::string& section_name, const std::string& key_name, int default_val) const {
    std::string val_str = get_string(section_name, key_name, "");
    if (val_str.empty()) return default_val;
    try {
        if (val_str.find("0x") == 0 || val_str.find("0X") == 0) {
            return std::stoi(val_str, nullptr, 16);
        }
        return std::stoi(val_str);
    } catch (...) {
        return default_val;
    }
}

void IniParser::set_string(const std::string& section_name, const std::string& key_name, const std::string& value) {
    size_t sec_idx = get_or_create_section(section_name);
    IniSection& sec = sections_[sec_idx];
    std::string k_lower = to_lower(key_name);

    IniEntry entry;
    entry.key = key_name;
    entry.value = value;
    entry.raw_line = key_name + "=" + value;
    entry.is_comment_or_blank = false;

    auto key_it = sec.key_index_map.find(k_lower);
    if (key_it != sec.key_index_map.end()) {
        sec.entries[key_it->second] = entry;
    } else {
        sec.key_index_map[k_lower] = sec.entries.size();
        sec.entries.push_back(entry);
    }
}

void IniParser::set_int(const std::string& section_name, const std::string& key_name, int value) {
    set_string(section_name, key_name, std::to_string(value));
}

void IniParser::remove_key(const std::string& section_name, const std::string& key_name) {
    std::string sec_lower = to_lower(section_name);
    auto sec_it = section_index_map_.find(sec_lower);
    if (sec_it == section_index_map_.end()) return;
    IniSection& sec = sections_[sec_it->second];
    std::string k_lower = to_lower(key_name);
    auto key_it = sec.key_index_map.find(k_lower);
    if (key_it == sec.key_index_map.end()) return;

    size_t e_idx = key_it->second;
    sec.entries.erase(sec.entries.begin() + e_idx);
    sec.key_index_map.clear();
    for (size_t i = 0; i < sec.entries.size(); ++i) {
        if (!sec.entries[i].is_comment_or_blank) {
            sec.key_index_map[to_lower(sec.entries[i].key)] = i;
        }
    }
}

std::vector<std::string> IniParser::get_section_names() const {
    std::vector<std::string> names;
    for (const auto& sec : sections_) {
        if (!sec.name.empty()) {
            names.push_back(sec.name);
        }
    }
    return names;
}

std::vector<std::pair<std::string, std::string>> IniParser::get_section_entries(const std::string& section_name) const {
    std::vector<std::pair<std::string, std::string>> result;
    std::string sec_lower = to_lower(section_name);
    auto sec_it = section_index_map_.find(sec_lower);
    if (sec_it == section_index_map_.end()) return result;
    const IniSection& sec = sections_[sec_it->second];
    for (const auto& entry : sec.entries) {
        if (!entry.is_comment_or_blank) {
            result.push_back({entry.key, entry.value});
        }
    }
    return result;
}

} // namespace Phison
