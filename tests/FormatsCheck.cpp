// SPDX-License-Identifier: GPL-3.0-or-later
// The format library on made-up bytes: the chunk walk, the FileDataID index, memory accounts, the census.

#include "corpus/Corpus.hpp"
#include "wxl-formats/Chunks.hpp"
#include "wxl-formats/FileDataIds.hpp"
#include "wxl-formats/Memory.hpp"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

namespace
{
    int g_checks = 0, g_failures = 0;

    void Check(bool ok, const char* what)
    {
        ++g_checks;
        g_failures += ok ? 0 : 1;
        std::printf("%-4s %s\n", ok ? "ok" : "FAIL", what);
    }

    void Put(std::vector<uint8_t>& out, const char (&tag)[5], std::vector<uint8_t> data,
             wxl::formats::TagOrder order = wxl::formats::TagOrder::Reversed)
    {
        const uint32_t head[2] = {wxl::formats::Tag(tag, order), static_cast<uint32_t>(data.size())};
        out.insert(out.end(), reinterpret_cast<const uint8_t*>(head), reinterpret_cast<const uint8_t*>(head) + 8);
        out.insert(out.end(), data.begin(), data.end());
    }

    void Chunks()
    {
        using namespace wxl::formats;
        const uint8_t mver[4] = {'R', 'E', 'V', 'M'};
        uint32_t read = 0;
        std::memcpy(&read, mver, 4);
        Check(read == Tag("MVER"), "a reversed tag is the file's bytes REVM");
        const uint8_t md21[4] = {'M', 'D', '2', '1'};
        std::memcpy(&read, md21, 4);
        Check(read == Tag("MD21", TagOrder::AsRead), "a model tag is the file's bytes as read");
        char text[5];
        Check(std::strcmp(TagText(Tag("MCNK"), text), "MCNK") == 0, "a tag reads back as its text");

        std::vector<uint8_t> file;
        Put(file, "MVER", {18, 0, 0, 0});
        Put(file, "MCNK", std::vector<uint8_t>(12, 7));
        Put(file, "MH2O", {});
        int n = 0;
        uint32_t sizes = 0;
        for (const Chunk& c : wxl::formats::Chunks(file))
            ++n, sizes += c.Size();
        Check(n == 3 && sizes == 16, "every chunk walked, in order, with its size");
        Chunk found;
        const wxl::formats::Chunks walk(file);
        Check(walk.Find(Tag("MVER"), found) && *found.As<uint32_t>() == 18, "Find gives the chunk and As its record");
        Check(found.Array<uint16_t>().size() == 2 && found.Exact<uint16_t>(), "Array counts whole records");
        Check(!walk.Find(Tag("MDDF"), found), "an absent chunk is not found");
        Check(found.As<uint64_t>() == nullptr, "a record longer than the chunk is null");

        std::vector<uint8_t> cut = file;
        cut.resize(cut.size() - 1);
        cut[12 + 4] = 200;
        const wxl::formats::Chunks broken(cut);
        n = 0;
        for (const Chunk& c : broken)
            (void)c, ++n;
        Check(n == 1 && broken.Error() == ChunkError::TruncatedData && broken.ErrorAt() == 12,
              "a size past the end stops the walk at that header");
        const std::vector<uint8_t> tail = {1, 2, 3};
        const wxl::formats::Chunks headerless(tail);
        for (const Chunk& c : headerless)
            (void)c;
        Check(headerless.Error() == ChunkError::TruncatedHeader, "fewer than 8 bytes is a truncated header");

        std::vector<uint8_t> mcnk(0x80, 0);
        Put(mcnk, "MCVT", std::vector<uint8_t>(8, 1));
        std::vector<uint8_t> outer;
        Put(outer, "MCNK", mcnk);
        Chunk chunk;
        wxl::formats::Chunks(outer).Find(Tag("MCNK"), chunk);
        Chunk inner;
        Check(Inside(chunk, 0x80).Find(Tag("MCVT"), inner) && inner.Size() == 8, "sub-chunks after a fixed header");
    }

    void FileDataIds()
    {
        using namespace wxl::formats;
        const std::string csv = "53188;world/maps/azeroth/azeroth_32_48.adt\r\n12;Tileset/A_s.blp\nnot;a row\n"
                                "12;duplicate\n4294967296;too big\n7;World/b.m2";
        const auto bytes = BuildFdidIndex(csv, 99);
        FdidIndex index;
        Check(index.Open(bytes) && index.Count() == 3, "three rows indexed, bad lines left out");
        Check(index.Name(12) && std::strcmp(index.Name(12), "Tileset\\A_s.blp") == 0, "the first of a duplicate wins");
        Check(index.Name(53188) && std::strcmp(index.Name(53188), "world\\maps\\azeroth\\azeroth_32_48.adt") == 0,
              "'/' read as '\\'");
        Check(index.Name(8) == nullptr && index.SourceHash() == 99, "an unknown id is null; the source hash kept");
        auto cut = bytes;
        cut.pop_back();
        Check(!index.Open(cut), "a cut index is refused");
        char out[32];
        Check(std::strcmp(FallbackName(3745031, "blp", out), "fdid\\3745031.blp") == 0, "the fallback name");
        FdidIndex other;
        other.Open(BuildFdidIndex("8;eight\n12;other twelve\n", 1));
        index.Open(bytes);
        FdidResolver<4> packs;
        packs.Add(index);
        packs.Add(other);
        Check(std::strcmp(packs.Name(12), "Tileset\\A_s.blp") == 0 && std::strcmp(packs.Name(8), "eight") == 0,
              "packs asked in order");
        Check(Fnv1a64({}) == 0xCBF29CE484222325ULL, "FNV-1a 64 of nothing is its offset basis");
    }

    wxl::mem::Account g_roots("test.root");
    wxl::mem::Account g_tex("test.tex0");

    void Memory()
    {
        g_roots.Load(1000, 800);
        g_roots.Load(500, 400);
        g_roots.Free(800);
        g_tex.Load(10, 10);
        const auto t = g_roots.Read();
        Check(t.loads == 2 && t.fileBytes == 1500 && t.keptBytes == 1200, "loads and their bytes counted");
        Check(t.liveBytes == 400 && t.peakBytes == 1200 && t.freedBytes == 800, "live, peak and freed bytes");
        int accounts = 0;
        wxl::mem::Account::Visit([&](const wxl::mem::Account& a) { accounts += a.Kind()[0] == 't'; });
        Check(accounts == 2, "every account visited");
    }

    void Census()
    {
        using wxl::formats::Tag;
        wxl::corpus::Census census;
        census.Count("root", Tag("MCNK"), 10);
        census.Count("root", Tag("MCNK"), 10);
        census.Count("root", Tag("MHDR"), 64);
        census.EndFile();
        census.Count("root", Tag("MCNK"), 10);
        census.Handled("root", Tag("MCNK"), "RootChunk");
        FILE* sink = std::tmpfile();
        Check(census.Unhandled(sink) == 1, "a tag without a handler is counted");
        census.Handled("root", Tag("MHDR"), "Header");
        Check(census.Unhandled(sink) == 0, "every tag handled");
        wxl::corpus::Budget budget;
        budget.Add("a", 100, 90, 100);
        budget.Add("b", 100, 120, 100);
        Check(budget.Over(sink) == 1, "one asset over its budget");
        std::fclose(sink);
    }
}

int main()
{
    Chunks();
    FileDataIds();
    Memory();
    Census();
    std::printf("%d checks, %d failures\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
