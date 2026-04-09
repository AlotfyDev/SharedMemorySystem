# SharedMemorySystem

A high-performance, object-driven Inter-Process Communication (IPC) library designed for low-latency applications such as financial trading.

## Features

- **Hierarchical Shared Memory Management**: CentralAdmin → FileMapper → Segmentor → SegmentsPackage
- **Cross-Language Support**: Python (ctypes) and C# (DllImport) bindings
- **Thin C ABI**: Stable C interface for maximum FFI compatibility
- **Persistence Options**: Memory-only or file-backed with crash recovery
- **Guarded Deletion**: Safe resource cleanup with ownership hierarchy

## Quick Start

### Build

```bash
mkdir build && cd build
cmake .. -DSHM_ENABLE_TESTING=ON -DSHM_BUILD_THIN_C_ABI=ON
cmake --build . --config Release
```

### C++ Usage

```cpp
#include "system_actor.hpp"
#include "central_admin.hpp"

int main() {
    ipc::physical_core::CentralAdmin admin;
    ipc::system_actor::system_actor actor(admin);

    auto [r1, mapper_id] = actor.administrative().create_mapper();
    actor.administrative().open_mapper(mapper_id);

    auto [r2, segmentor_id] = actor.managerial().create_segmentor(
        mapper_id, 0, 1024 * 1024); // 1MB

    auto [r3, segment_id] = actor.managerial().allocate_segment(
        mapper_id, segmentor_id, 4096); // 4KB

    // Use segment...

    return 0;
}
```

### Python Usage

```python
from python_ffi import SystemActorHandle, BackingMode

handle = SystemActorHandle.load("artifacts/bin/thin_c_abi.dll")
result, mapper_id = handle.administrative.create_mapper()
handle.administrative.open_mapper(mapper_id)

_, segmentor_id = handle.managerial.create_segmentor(mapper_id, 0, 1024*1024)
_, segment_id = handle.managerial.allocate_segment(mapper_id, segmentor_id, 4096)
```

## Architecture

```
CentralAdmin
    └── FileMapper (memory region)
            └── Segmentor (allocator)
                    └── SegmentsPackage (grouped segments)
                            └── Segment (memory block)
```

See [docs/03_Architecture/](docs/03_Architecture/) for C4 diagrams.

## Documentation

| Document | Description |
|----------|-------------|
| [Overview](docs/01_Overview.md) | System introduction and features |
| [User Catalog](docs/02_UserCatalog.md) | Complete usage guide |
| [Architecture](docs/03_Architecture/) | C4 diagrams and modeling |
| [Contracts](docs/04_Contracts/) | ABI, logging, and durability specs |

## Project Structure

```
src/
├── core/              # IPC Physical Core
├── domain/            # FileMapper, Segmentor, SegmentsPackage
├── orchestration/      # System Actor
└── interop/          # Thin C ABI

bindings/
├── python_ffi/       # Python ctypes bindings
└── csharp_ffi/       # C# DllImport bindings

docs/                  # Documentation
tests/                 # Test scenarios
```

## Requirements

- C++17 compiler (MSVC, GCC, Clang)
- CMake 3.20+
- Python 3.6+ (for bindings)
- .NET 6.0+ (for C# bindings)

## License

[MIT License](LICENSE)

## Contributing

Contributions welcome! Please read the [User Catalog](docs/02_UserCatalog.md) for API guidelines.
