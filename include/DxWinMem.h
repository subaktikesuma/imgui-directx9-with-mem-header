#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <string>
#include <vector>
#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <algorithm>

class DxWinMem {
private:
    HANDLE hProcess = nullptr;
    DWORD processId = 0;
    uintptr_t baseAddress = 0;
    std::string processName;

public:
    /**
     * @brief Constructs a DxWinMem instance and attaches to the target process.
     * @param procName The name of the target process (e.g., "App.exe")
     * @throws std::runtime_error if the process cannot be found or opened
     */
    explicit DxWinMem(const std::string& procName) : processName(procName) {
        if (!attach(procName)) {
            throw std::runtime_error("Failed to attach to process: " + procName);
        }
    }

    ~DxWinMem() {
        if (hProcess) {
            CloseHandle(hProcess);
            hProcess = nullptr;
        }
    }

    // Disable copy constructor and assignment
    DxWinMem(const DxWinMem&) = delete;
    DxWinMem& operator=(const DxWinMem&) = delete;

    // Enable move semantics
    DxWinMem(DxWinMem&& other) noexcept 
        : hProcess(other.hProcess), processId(other.processId), 
          baseAddress(other.baseAddress), processName(std::move(other.processName)) {
        other.hProcess = nullptr;
        other.processId = 0;
        other.baseAddress = 0;
    }

    DxWinMem& operator=(DxWinMem&& other) noexcept {
        if (this != &other) {
            if (hProcess) CloseHandle(hProcess);
            hProcess = other.hProcess;
            processId = other.processId;
            baseAddress = other.baseAddress;
            processName = std::move(other.processName);
            other.hProcess = nullptr;
            other.processId = 0;
            other.baseAddress = 0;
        }
        return *this;
    }

    /**
     * @brief Get the base address of the main module
     * @return The base address of the process's main module
     */
    uintptr_t getBaseAddr() const {
        return baseAddress;
    }

    /**
     * @brief Get the process ID
     * @return The process ID
     */
    DWORD getProcessId() const {
        return processId;
    }

    /**
     * @brief Get the process handle
     * @return The process handle
     */
    HANDLE getHandle() const {
        return hProcess;
    }

    /**
     * @brief Check if the process is still running
     * @return true if the process is running, false otherwise
     */
    bool isRunning() const {
        if (!hProcess) return false;
        DWORD exitCode;
        if (GetExitCodeProcess(hProcess, &exitCode)) {
            return exitCode == STILL_ACTIVE;
        }
        return false;
    }

    /**
     * @brief Read memory from the target process
     * @tparam T The type of value to read
     * @param address The address to read from
     * @return The value read from memory
     */
    template<typename T>
    T read(uintptr_t address) const {
        T value{};
        SIZE_T bytesRead;
        if (!ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(address), &value, sizeof(T), &bytesRead)) {
            return T{};
        }
        return value;
    }

    /**
     * @brief Read a buffer from the target process
     * @param address The address to read from
     * @param buffer Pointer to the buffer to store the data
     * @param size The number of bytes to read
     * @return true if successful, false otherwise
     */
    bool readBuffer(uintptr_t address, void* buffer, size_t size) const {
        SIZE_T bytesRead;
        return ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(address), buffer, size, &bytesRead) && bytesRead == size;
    }

    /**
     * @brief Read a string from the target process
     * @param address The address to read from
     * @param maxLength Maximum length of the string to read
     * @return The string read from memory
     */
    std::string readString(uintptr_t address, size_t maxLength = 256) const {
        std::vector<char> buffer(maxLength + 1, 0);
        readBuffer(address, buffer.data(), maxLength);
        return std::string(buffer.data());
    }

    /**
     * @brief Read a wide string from the target process
     * @param address The address to read from
     * @param maxLength Maximum length of the string to read
     * @return The wide string read from memory
     */
    std::wstring readWString(uintptr_t address, size_t maxLength = 256) const {
        std::vector<wchar_t> buffer(maxLength + 1, 0);
        readBuffer(address, buffer.data(), maxLength * sizeof(wchar_t));
        return std::wstring(buffer.data());
    }

    /**
     * @brief Write memory to the target process
     * @tparam T The type of value to write
     * @param address The address to write to
     * @param value The value to write
     * @return true if successful, false otherwise
     */
    template<typename T>
    bool write(uintptr_t address, const T& value) const {
        SIZE_T bytesWritten;
        return WriteProcessMemory(hProcess, reinterpret_cast<LPVOID>(address), &value, sizeof(T), &bytesWritten) && bytesWritten == sizeof(T);
    }

    /**
     * @brief Write a buffer to the target process
     * @param address The address to write to
     * @param buffer Pointer to the data to write
     * @param size The number of bytes to write
     * @return true if successful, false otherwise
     */
    bool writeBuffer(uintptr_t address, const void* buffer, size_t size) const {
        SIZE_T bytesWritten;
        return WriteProcessMemory(hProcess, reinterpret_cast<LPVOID>(address), buffer, size, &bytesWritten) && bytesWritten == size;
    }

    /**
     * @brief Search for a pattern in process memory
     * @param pattern The byte pattern to search for (e.g., "48 8B 05 ?? ?? ?? ??")
     *        Use "?" or "??" for wildcard bytes
     * @param startAddress The starting address for the search (0 for process base)
     * @param searchSize The size of the memory region to search (0 for entire process)
     * @return The address where the pattern was found, or 0 if not found
     */
    uintptr_t searchPattern(const std::string& pattern, uintptr_t startAddress = 0, size_t searchSize = 0) const {
        std::vector<uint8_t> patternBytes;
        std::vector<bool> mask;
        
        if (!parsePattern(pattern, patternBytes, mask)) {
            return 0;
        }

        if (startAddress == 0) {
            startAddress = baseAddress;
        }

        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t currentAddress = startAddress;
        uintptr_t endAddress = searchSize > 0 ? startAddress + searchSize : UINTPTR_MAX;

        while (currentAddress < endAddress && VirtualQueryEx(hProcess, reinterpret_cast<LPCVOID>(currentAddress), &mbi, sizeof(mbi))) {
            if (mbi.State == MEM_COMMIT && 
                (mbi.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_READONLY | PAGE_READWRITE))) {
                
                size_t regionSize = mbi.RegionSize;
                if (currentAddress + regionSize > endAddress) {
                    regionSize = endAddress - currentAddress;
                }

                std::vector<uint8_t> buffer(regionSize);
                SIZE_T bytesRead;
                
                if (ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(currentAddress), buffer.data(), regionSize, &bytesRead)) {
                    uintptr_t found = findPatternInBuffer(buffer.data(), bytesRead, patternBytes, mask);
                    if (found != UINTPTR_MAX) {
                        return currentAddress + found;
                    }
                }
            }
            currentAddress = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        }

        return 0;
    }

    /**
     * @brief Search for all occurrences of a pattern in process memory
     * @param pattern The byte pattern to search for
     * @param startAddress The starting address for the search
     * @param searchSize The size of the memory region to search
     * @return A vector of addresses where the pattern was found
     */
    std::vector<uintptr_t> searchPatternAll(const std::string& pattern, uintptr_t startAddress = 0, size_t searchSize = 0) const {
        std::vector<uintptr_t> results;
        std::vector<uint8_t> patternBytes;
        std::vector<bool> mask;
        
        if (!parsePattern(pattern, patternBytes, mask)) {
            return results;
        }

        if (startAddress == 0) {
            startAddress = baseAddress;
        }

        MEMORY_BASIC_INFORMATION mbi;
        uintptr_t currentAddress = startAddress;
        uintptr_t endAddress = searchSize > 0 ? startAddress + searchSize : UINTPTR_MAX;

        while (currentAddress < endAddress && VirtualQueryEx(hProcess, reinterpret_cast<LPCVOID>(currentAddress), &mbi, sizeof(mbi))) {
            if (mbi.State == MEM_COMMIT && 
                (mbi.Protect & (PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_READONLY | PAGE_READWRITE))) {
                
                size_t regionSize = mbi.RegionSize;
                if (currentAddress + regionSize > endAddress) {
                    regionSize = endAddress - currentAddress;
                }

                std::vector<uint8_t> buffer(regionSize);
                SIZE_T bytesRead;
                
                if (ReadProcessMemory(hProcess, reinterpret_cast<LPCVOID>(currentAddress), buffer.data(), regionSize, &bytesRead)) {
                    findAllPatternsInBuffer(buffer.data(), bytesRead, patternBytes, mask, currentAddress, results);
                }
            }
            currentAddress = reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        }

        return results;
    }

    /**
     * @brief Get the address of a module loaded in the target process
     * @param moduleName The name of the module (e.g., "ntdll.dll")
     * @return The base address of the module, or 0 if not found
     */
    uintptr_t getModuleBase(const std::string& moduleName) const {
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
        if (hSnap == INVALID_HANDLE_VALUE) {
            return 0;
        }

        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);

        if (Module32First(hSnap, &modEntry)) {
            do {
                if (_stricmp(modEntry.szModule, moduleName.c_str()) == 0) {
                    CloseHandle(hSnap);
                    return reinterpret_cast<uintptr_t>(modEntry.modBaseAddr);
                }
            } while (Module32Next(hSnap, &modEntry));
        }

        CloseHandle(hSnap);
        return 0;
    }

    /**
     * @brief Get the size of a module loaded in the target process
     * @param moduleName The name of the module
     * @return The size of the module, or 0 if not found
     */
    size_t getModuleSize(const std::string& moduleName) const {
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
        if (hSnap == INVALID_HANDLE_VALUE) {
            return 0;
        }

        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);

        if (Module32First(hSnap, &modEntry)) {
            do {
                if (_stricmp(modEntry.szModule, moduleName.c_str()) == 0) {
                    CloseHandle(hSnap);
                    return modEntry.modBaseSize;
                }
            } while (Module32Next(hSnap, &modEntry));
        }

        CloseHandle(hSnap);
        return 0;
    }

private:
    /**
     * @brief Attach to a process by name
     */
    bool attach(const std::string& procName) {
        processId = getProcessIdByName(procName);
        if (processId == 0) {
            return false;
        }

        hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
        if (!hProcess) {
            return false;
        }

        baseAddress = getModuleBaseAddress(processId, procName);
        return baseAddress != 0;
    }

    /**
     * @brief Get process ID by process name
     */
    static DWORD getProcessIdByName(const std::string& procName) {
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (hSnap == INVALID_HANDLE_VALUE) {
            return 0;
        }

        PROCESSENTRY32 procEntry;
        procEntry.dwSize = sizeof(procEntry);

        if (Process32First(hSnap, &procEntry)) {
            do {
                if (_stricmp(procEntry.szExeFile, procName.c_str()) == 0) {
                    CloseHandle(hSnap);
                    return procEntry.th32ProcessID;
                }
            } while (Process32Next(hSnap, &procEntry));
        }

        CloseHandle(hSnap);
        return 0;
    }

    /**
     * @brief Get the base address of the main module
     */
    static uintptr_t getModuleBaseAddress(DWORD procId, const std::string& modName) {
        HANDLE hSnap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, procId);
        if (hSnap == INVALID_HANDLE_VALUE) {
            return 0;
        }

        MODULEENTRY32 modEntry;
        modEntry.dwSize = sizeof(modEntry);

        if (Module32First(hSnap, &modEntry)) {
            do {
                if (_stricmp(modEntry.szModule, modName.c_str()) == 0) {
                    CloseHandle(hSnap);
                    return reinterpret_cast<uintptr_t>(modEntry.modBaseAddr);
                }
            } while (Module32Next(hSnap, &modEntry));
        }

        CloseHandle(hSnap);
        return 0;
    }

    /**
     * @brief Parse a pattern string into bytes and mask
     */
    static bool parsePattern(const std::string& pattern, std::vector<uint8_t>& bytes, std::vector<bool>& mask) {
        bytes.clear();
        mask.clear();

        std::istringstream iss(pattern);
        std::string token;

        while (iss >> token) {
            if (token == "?" || token == "??") {
                bytes.push_back(0);
                mask.push_back(false);
            } else {
                try {
                    bytes.push_back(static_cast<uint8_t>(std::stoul(token, nullptr, 16)));
                    mask.push_back(true);
                } catch (...) {
                    return false;
                }
            }
        }

        return !bytes.empty();
    }

    /**
     * @brief Find a pattern in a buffer
     */
    static uintptr_t findPatternInBuffer(const uint8_t* buffer, size_t bufferSize, 
                                          const std::vector<uint8_t>& pattern, 
                                          const std::vector<bool>& mask) {
        if (pattern.empty() || bufferSize < pattern.size()) {
            return UINTPTR_MAX;
        }

        for (size_t i = 0; i <= bufferSize - pattern.size(); ++i) {
            bool found = true;
            for (size_t j = 0; j < pattern.size(); ++j) {
                if (mask[j] && buffer[i + j] != pattern[j]) {
                    found = false;
                    break;
                }
            }
            if (found) {
                return i;
            }
        }

        return UINTPTR_MAX;
    }

    /**
     * @brief Find all occurrences of a pattern in a buffer
     */
    static void findAllPatternsInBuffer(const uint8_t* buffer, size_t bufferSize, 
                                         const std::vector<uint8_t>& pattern, 
                                         const std::vector<bool>& mask,
                                         uintptr_t baseAddr,
                                         std::vector<uintptr_t>& results) {
        if (pattern.empty() || bufferSize < pattern.size()) {
            return;
        }

        for (size_t i = 0; i <= bufferSize - pattern.size(); ++i) {
            bool found = true;
            for (size_t j = 0; j < pattern.size(); ++j) {
                if (mask[j] && buffer[i + j] != pattern[j]) {
                    found = false;
                    break;
                }
            }
            if (found) {
                results.push_back(baseAddr + i);
            }
        }
    }
};
