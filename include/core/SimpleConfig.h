#pragma once

#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>

// 极简配置持久化：按键值对读写文本文件。
// 格式：每行 key=value，空行和 # 开头的行被忽略。
// 不需要外部 JSON 库，适合少量配置项。
class SimpleConfig
{
public:
    bool Load(const std::filesystem::path& path)
    {
        entries_.clear();
        std::ifstream file(path);
        if (!file.is_open())
            return false;

        std::string line;
        while (std::getline(file, line))
        {
            if (line.empty() || line[0] == '#')
                continue;

            const std::size_t eq = line.find('=');
            if (eq == std::string::npos)
                continue;

            const std::string key = Trim(line.substr(0, eq));
            const std::string value = Trim(line.substr(eq + 1));
            if (!key.empty())
                entries_[key] = value;
        }
        return true;
    }

    bool Save(const std::filesystem::path& path) const
    {
        std::ofstream file(path);
        if (!file.is_open())
            return false;

        file << "# CatCatCard settings\n";
        for (const auto& [key, value] : entries_)
            file << key << '=' << value << '\n';
        return true;
    }

    void Set(const std::string& key, const std::string& value)
    {
        entries_[key] = value;
    }

    void SetInt(const std::string& key, int value)
    {
        entries_[key] = std::to_string(value);
    }

    std::optional<std::string> Get(const std::string& key) const
    {
        const auto it = entries_.find(key);
        if (it == entries_.end())
            return std::nullopt;
        return it->second;
    }

    std::optional<int> GetInt(const std::string& key) const
    {
        const auto raw = Get(key);
        if (!raw)
            return std::nullopt;
        try { return std::stoi(*raw); }
        catch (...) { return std::nullopt; }
    }

private:
    static std::string Trim(const std::string& s)
    {
        const std::size_t start = s.find_first_not_of(" \t\r\n");
        const std::size_t end = s.find_last_not_of(" \t\r\n");
        if (start == std::string::npos)
            return {};
        return s.substr(start, end - start + 1);
    }

    std::unordered_map<std::string, std::string> entries_;
};
