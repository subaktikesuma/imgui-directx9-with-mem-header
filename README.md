# ImGui External Overlay with Memory Access

A Windows external overlay base with ImGui (DirectX 9) and memory read/write capabilities for game modding and hacking projects.

## Features

- **External Overlay** - Transparent, topmost window that renders on top of target applications
- **Click-Through** - DrawList elements are click-through, only ImGui menu is interactive
- **Window Tracking** - Overlay automatically follows target window position and size
- **Memory Access** - Read/write process memory with template-based functions
- **Pattern Scanning** - IDA-style pattern scanning with wildcard support (`??`)
- **DrawList Helpers** - Easy-to-use drawing functions for ESP, crosshairs, etc.

## Project Structure

```
PC-Mods/
├── build.bat              # Build script
├── CMakeLists.txt         # CMake configuration
├── include/
│   ├── DxWinMem.h         # Memory access library
│   └── Draw.h             # DrawList helper functions
├── lib/imgui/
│   ├── include/           # ImGui headers
│   └── src/               # ImGui source files
├── src/
│   └── main.cpp           # Main application
└── outputs/
    └── DxWinMemApp.exe    # Compiled executable
```

## Build

```batch
build.bat build    # Incremental build
build.bat clean    # Clean build files
```

**Requirements:**
- Visual Studio 2022 Build Tools
- CMake 3.15+
- Windows SDK (for DirectX 9)

## Usage

### Memory Access

```cpp
#include "DxWinMem.h"

auto Mem = DxWinMem("Game.exe");

// Get base address
uintptr_t base = Mem.getBaseAddr();

// Read memory
int health = Mem.read<int>(base + 0x1234);
float posX = Mem.read<float>(base + 0x5678);

// Write memory
Mem.write<int>(base + 0x1234, 999);
Mem.write<float>(base + 0x5678, 100.0f);

// Pattern scan
uintptr_t addr = Mem.searchPattern("48 8B 05 ?? ?? ?? ??");

// Get module base
uintptr_t ntdll = Mem.getModuleBase("ntdll.dll");
```

### DrawList Helpers

```cpp
#include "Draw.h"

// In your render function
Draw::Begin();

// Basic shapes
Draw::Line(x1, y1, x2, y2, IM_COL32(255, 0, 0, 255), 2.0f);
Draw::Rect(x, y, w, h, IM_COL32(0, 255, 0, 255));
Draw::Circle(x, y, radius, IM_COL32(0, 0, 255, 255));

// Text
Draw::Text(x, y, IM_COL32(255, 255, 255, 255), "Hello");
Draw::TextOutlined(x, y, IM_COL32(255, 255, 255, 255), "Outlined");

// ESP helpers
Draw::CornerBox(x, y, w, h, IM_COL32(255, 0, 0, 255));
Draw::HealthBar(x, y, w, h, currentHealth, maxHealth);
```

## Controls

| Key | Action |
|-----|--------|
| `INSERT` | Toggle menu visibility |
| `END` | Exit application |

## How It Works

1. **Overlay Window** - Creates a transparent `WS_EX_LAYERED` window with DWM composition
2. **Click-Through** - Dynamically toggles `WS_EX_TRANSPARENT` based on mouse position over ImGui windows
3. **Window Tracking** - Uses `EnumWindows` to find target process window and `SetWindowPos` to match size/position
4. **Memory Access** - Uses `ReadProcessMemory`/`WriteProcessMemory` with `PROCESS_ALL_ACCESS` handle

## License

This project is for educational purposes only. Use responsibly.
