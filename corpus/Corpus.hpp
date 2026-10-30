// SPDX-License-Identifier: GPL-3.0-or-later
// A corpus harness: every file of a folder read once into one reused buffer, chunk tags counted per kind.

#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <map>
#include <span>
#include <string>
#include <vector>

namespace wxl::corpus
{
    /// One file of the corpus: its path relative to the root and its bytes (valid during the callback).
    struct File
    {
        std::string path;
        std::span<const uint8_t> bytes;
    };

    /// Walks a folder's files in sorted order; `keep(path)` picks them, `fn(file)` reads each.
    /// Returns the number of files read, or -1 when the folder cannot be opened.
    long Walk(const std::string& root, const std::function<bool(const std::string&)>& keep,
              const std::function<void(const File&)>& fn);

    /// Counts of one tag in one kind of file: occurrences, files holding it, bytes.
    struct TagCount
    {
        uint64_t count = 0;
        uint64_t files = 0;
        uint64_t bytes = 0;
    };

    /// Tags met per kind ("root", "root/MCNK", "tex0"...), and which of them a handler names.
    class Census
    {
    public:
        void Count(const std::string& kind, uint32_t tag, uint64_t bytes);
        void EndFile();

        /// Marks a tag of a kind as handled, by the handler's name.
        void Handled(const std::string& kind, uint32_t tag, const char* handler);

        /// Every tag met without a handler, printed; the number of them.
        int Unhandled(FILE* out) const;

        /// The whole table: kind, tag, counts, handler.
        void Print(FILE* out) const;

    private:
        std::map<std::string, std::map<uint32_t, TagCount>> m_kinds;
        std::map<std::string, std::map<uint32_t, std::string>> m_handlers;
        std::map<std::pair<std::string, uint32_t>, bool> m_inFile;
    };

    /// Bytes kept against a budget, per asset and in total; Over() lists the assets past it.
    class Budget
    {
    public:
        void Add(const std::string& asset, uint64_t fileBytes, uint64_t keptBytes, uint64_t allowedBytes);
        uint64_t Over(FILE* out, size_t examples = 10) const;
        void Print(FILE* out) const;

    private:
        uint64_t m_assets = 0, m_file = 0, m_kept = 0, m_allowed = 0, m_over = 0, m_worst = 0;
        std::vector<std::string> m_examples;
    };
}
