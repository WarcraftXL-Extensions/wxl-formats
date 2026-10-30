// SPDX-License-Identifier: GPL-3.0-or-later
// The corpus walk, the tag census and the memory budget of host/corpus/Corpus.hpp.

#include "Corpus.hpp"

#include "wxl-formats/Chunks.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>

namespace wxl::corpus
{
    long Walk(const std::string& root, const std::function<bool(const std::string&)>& keep,
              const std::function<void(const File&)>& fn)
    {
        namespace fs = std::filesystem;
        std::error_code error;
        std::vector<std::string> paths;
        for (fs::recursive_directory_iterator it(root, error), end; !error && it != end; it.increment(error))
        {
            if (!it->is_regular_file())
                continue;
            std::string rel = fs::relative(it->path(), root, error).generic_string();
            if (keep(rel))
                paths.push_back(std::move(rel));
        }
        if (error && paths.empty())
            return -1;
        std::sort(paths.begin(), paths.end());
        std::vector<uint8_t> buffer;
        long read = 0;
        for (const std::string& rel : paths)
        {
            std::ifstream in(fs::path(root) / rel, std::ios::binary | std::ios::ate);
            const auto size = static_cast<size_t>(in.tellg());
            buffer.resize(size);
            in.seekg(0);
            in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(size));
            fn({rel, {buffer.data(), size}});
            ++read;
        }
        return read;
    }

    void Census::Count(const std::string& kind, uint32_t tag, uint64_t bytes)
    {
        TagCount& c = m_kinds[kind][tag];
        ++c.count;
        c.bytes += bytes;
        bool& seen = m_inFile[{kind, tag}];
        if (!seen)
            ++c.files, seen = true;
    }

    void Census::EndFile() { m_inFile.clear(); }

    void Census::Handled(const std::string& kind, uint32_t tag, const char* handler) { m_handlers[kind][tag] = handler; }

    int Census::Unhandled(FILE* out) const
    {
        int missing = 0;
        char text[5];
        for (const auto& [kind, tags] : m_kinds)
            for (const auto& [tag, count] : tags)
            {
                const auto k = m_handlers.find(kind);
                if (k != m_handlers.end() && k->second.count(tag))
                    continue;
                ++missing;
                std::fprintf(out, "UNHANDLED %-12s %s  %llu in %llu files\n", kind.c_str(), formats::TagText(tag, text),
                             static_cast<unsigned long long>(count.count), static_cast<unsigned long long>(count.files));
            }
        return missing;
    }

    void Census::Print(FILE* out) const
    {
        char text[5];
        for (const auto& [kind, tags] : m_kinds)
            for (const auto& [tag, count] : tags)
            {
                const auto k = m_handlers.find(kind);
                const char* handler = "-";
                if (k != m_handlers.end() && k->second.count(tag))
                    handler = k->second.at(tag).c_str();
                std::fprintf(out, "%-12s %s %10llu occ %8llu files %14llu B  %s\n", kind.c_str(), formats::TagText(tag, text),
                             static_cast<unsigned long long>(count.count), static_cast<unsigned long long>(count.files),
                             static_cast<unsigned long long>(count.bytes), handler);
            }
    }

    void Budget::Add(const std::string& asset, uint64_t fileBytes, uint64_t keptBytes, uint64_t allowedBytes)
    {
        ++m_assets;
        m_file += fileBytes;
        m_kept += keptBytes;
        m_allowed += allowedBytes;
        if (keptBytes > allowedBytes)
        {
            ++m_over;
            m_worst = std::max(m_worst, keptBytes - allowedBytes);
            if (m_examples.size() < 10)
                m_examples.push_back(asset);
        }
    }

    uint64_t Budget::Over(FILE* out, size_t examples) const
    {
        for (size_t i = 0; i < m_examples.size() && i < examples; ++i)
            std::fprintf(out, "OVER BUDGET %s\n", m_examples[i].c_str());
        return m_over;
    }

    void Budget::Print(FILE* out) const
    {
        const double n = m_assets ? static_cast<double>(m_assets) : 1.0;
        std::fprintf(out, "budget: %llu assets, file %.1f KB, kept %.1f KB, allowed %.1f KB (averages); %llu over (worst +%llu B)\n",
                     static_cast<unsigned long long>(m_assets), static_cast<double>(m_file) / n / 1024.0,
                     static_cast<double>(m_kept) / n / 1024.0, static_cast<double>(m_allowed) / n / 1024.0,
                     static_cast<unsigned long long>(m_over), static_cast<unsigned long long>(m_worst));
    }
}
