// SPDX-License-Identifier: GPL-3.0-or-later
// The FileDataID index built from a listfile (include/wxl-formats/FileDataIds.hpp).

#include "wxl-formats/FileDataIds.hpp"

namespace wxl::formats
{
    std::vector<uint8_t> BuildFdidIndex(std::string_view csv, uint64_t sourceHash)
    {
        std::vector<FdidRow> rows;
        std::vector<char> names;
        for (size_t at = 0; at < csv.size();)
        {
            size_t end = csv.find('\n', at);
            if (end == std::string_view::npos)
                end = csv.size();
            std::string_view line = csv.substr(at, end - at);
            at = end + 1;
            if (!line.empty() && line.back() == '\r')
                line.remove_suffix(1);
            const size_t semi = line.find(';');
            if (semi == 0 || semi == std::string_view::npos || semi + 1 >= line.size() || semi > 10)
                continue;
            uint64_t id = 0;
            bool digits = true;
            for (char c : line.substr(0, semi))
                digits = digits && c >= '0' && c <= '9', id = id * 10 + static_cast<uint64_t>(c - '0');
            if (!digits || id > UINT32_MAX)
                continue;
            rows.push_back({static_cast<uint32_t>(id), static_cast<uint32_t>(names.size())});
            for (char c : line.substr(semi + 1))
                names.push_back(c == '/' ? '\\' : c);
            names.push_back('\0');
        }
        std::stable_sort(rows.begin(), rows.end(), [](const FdidRow& a, const FdidRow& b) { return a.id < b.id; });
        rows.erase(std::unique(rows.begin(), rows.end(), [](const FdidRow& a, const FdidRow& b) { return a.id == b.id; }),
                   rows.end());
        const FdidIndexHeader header{{'W', 'X', 'L', 'F'}, kFdidIndexVersion, static_cast<uint32_t>(rows.size()),
                                     static_cast<uint32_t>(names.size()), sourceHash};
        std::vector<uint8_t> out(sizeof header + rows.size() * sizeof(FdidRow) + names.size());
        std::memcpy(out.data(), &header, sizeof header);
        std::memcpy(out.data() + sizeof header, rows.data(), rows.size() * sizeof(FdidRow));
        std::memcpy(out.data() + sizeof header + rows.size() * sizeof(FdidRow), names.data(), names.size());
        return out;
    }
}
