#include "DxWinMem.h"
#include <iostream>
#include <iomanip>

int main() {
    try {
        // Attach to target process
        auto Mem = DxWinMem("App.exe");
        
        std::cout << "Successfully attached to process!" << std::endl;
        std::cout << "Process ID: " << Mem.getProcessId() << std::endl;
        std::cout << "Base Address: 0x" << std::hex << Mem.getBaseAddr() << std::endl;
        
        // Example: Get base address
        uintptr_t baseAddr = Mem.getBaseAddr();
        
        // Example: Read an integer
        int val = Mem.read<int>(baseAddr + 0xFFF);
        std::cout << "Value at base+0xFFF: " << std::dec << val << std::endl;
        
        // Example: Write a float
        bool success = Mem.write<float>(baseAddr + 0xAAA, 100.5f);
        std::cout << "Write success: " << (success ? "Yes" : "No") << std::endl;
        
        // Example: Pattern scan (IDA-style pattern)
        // "48 8B 05 ?? ?? ?? ??" - wildcards with ??
        uintptr_t patternAddr = Mem.searchPattern("48 8B 05 ?? ?? ?? ??");
        if (patternAddr) {
            std::cout << "Pattern found at: 0x" << std::hex << patternAddr << std::endl;
        } else {
            std::cout << "Pattern not found" << std::endl;
        }
        
        // Example: Find all occurrences of a pattern
        auto results = Mem.searchPatternAll("48 89 5C 24 ??");
        std::cout << "Found " << std::dec << results.size() << " matches" << std::endl;
        
        // Example: Get another module's base address
        uintptr_t ntdllBase = Mem.getModuleBase("ntdll.dll");
        std::cout << "ntdll.dll base: 0x" << std::hex << ntdllBase << std::endl;
        
        // Example: Read a string
        std::string str = Mem.readString(baseAddr + 0x1000, 64);
        std::cout << "String at base+0x1000: " << str << std::endl;
        
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
