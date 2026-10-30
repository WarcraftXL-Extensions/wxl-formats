// SPDX-License-Identifier: GPL-3.0-or-later
// wxl::mem accounts: per kind of asset, the bytes read, kept after load and freed, lock-free, never allocating.

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace wxl::mem
{
    /// What one account has seen: files loaded, their bytes, bytes still held, the most ever held at once.
    struct Totals
    {
        uint64_t loads;
        uint64_t frees;
        uint64_t fileBytes;
        uint64_t keptBytes;
        uint64_t freedBytes;
        uint64_t liveBytes;
        uint64_t peakBytes;
    };

    /// One kind of asset ("adt.root", "adt.tex0"...). Make it a static: it registers itself for Visit().
    /// Example: `static wxl::mem::Account g_root("adt.root"); g_root.Load(fileSize, keptSize);`
    class Account
    {
    public:
        explicit Account(const char* kind) : m_kind(kind)
        {
            Account* head = s_head.load(std::memory_order_relaxed);
            do
                m_next = head;
            while (!s_head.compare_exchange_weak(head, this, std::memory_order_release, std::memory_order_relaxed));
        }

        Account(const Account&) = delete;
        Account& operator=(const Account&) = delete;

        /// A file read: `fileBytes` on disk, `keptBytes` of it (and of what was made from it) held after load.
        void Load(uint64_t fileBytes, uint64_t keptBytes)
        {
            m_loads.fetch_add(1, std::memory_order_relaxed);
            m_file.fetch_add(fileBytes, std::memory_order_relaxed);
            m_kept.fetch_add(keptBytes, std::memory_order_relaxed);
            const uint64_t live = m_live.fetch_add(keptBytes, std::memory_order_relaxed) + keptBytes;
            uint64_t peak = m_peak.load(std::memory_order_relaxed);
            while (live > peak && !m_peak.compare_exchange_weak(peak, live, std::memory_order_relaxed))
            {
            }
        }

        /// Bytes given back early (load-only buffers) or when the asset goes.
        void Free(uint64_t bytes)
        {
            m_frees.fetch_add(1, std::memory_order_relaxed);
            m_freed.fetch_add(bytes, std::memory_order_relaxed);
            m_live.fetch_sub(bytes, std::memory_order_relaxed);
        }

        const char* Kind() const { return m_kind; }

        Totals Read() const
        {
            return {m_loads.load(), m_frees.load(), m_file.load(), m_kept.load(), m_freed.load(), m_live.load(),
                    m_peak.load()};
        }

        /// Calls fn(const Account&) for every account of this module, newest first.
        template <class Fn>
        static void Visit(Fn&& fn)
        {
            for (const Account* a = s_head.load(std::memory_order_acquire); a; a = a->m_next)
                fn(*a);
        }

    private:
        const char* m_kind;
        Account* m_next = nullptr;
        std::atomic<uint64_t> m_loads{0}, m_frees{0}, m_file{0}, m_kept{0}, m_freed{0}, m_live{0}, m_peak{0};
        static inline std::atomic<Account*> s_head{nullptr};
    };
}
