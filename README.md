# wxl-formats

Readers of the files newer clients ship, shared by the WarcraftXL format extensions: a static library
built against the WarcraftXL SDK 1.2 (x86).

| Header | What |
|---|---|
| `wxl-formats/Chunks.hpp` | bounds-checked walk over tagged chunks (both tag orders), no allocation |
| `wxl-formats/FileDataIds.hpp` | FileDataID -> path: an index built once from a pack's listfile, read in place |
| `wxl-formats/Memory.hpp` | per-kind accounts of bytes read, kept and freed, for the module that owns them |
| `corpus/Corpus.hpp` | test harness: a folder of real files walked once, chunk tags counted per kind, budgets |

## Build and test

```sh
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<x86 toolchain> -DCMAKE_PREFIX_PATH=<sdk prefix>
cmake --build build && ctest --test-dir build
```

An extension links `wxl::formats` (`find_package(wxl-formats CONFIG)` after `cmake --install`).
