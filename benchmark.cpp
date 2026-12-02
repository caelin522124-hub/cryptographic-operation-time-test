#include "benchmark.h"
#include "operations.h"

#include <Windows.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

std::string cpu_name() {
    HKEY key = nullptr;
    constexpr const char* path =
        "HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0";
    if (RegOpenKeyExA(HKEY_LOCAL_MACHINE, path, 0, KEY_READ, &key) !=
        ERROR_SUCCESS) {
        return "Unavailable";
    }
    std::array<char, 256> buffer{};
    DWORD size = static_cast<DWORD>(buffer.size());
    DWORD type = 0;
    const LONG status =
        RegQueryValueExA(key,
                         "ProcessorNameString",
                         nullptr,
                         &type,
                         reinterpret_cast<BYTE*>(buffer.data()),
                         &size);
    RegCloseKey(key);
    return status == ERROR_SUCCESS && type == REG_SZ
               ? trim(buffer.data())
               : "Unavailable";
}

std::string ram_size() {
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (!GlobalMemoryStatusEx(&status)) {
        return "Unavailable";
    }
    const double gib =
        static_cast<double>(status.ullTotalPhys) /
        (1024.0 * 1024.0 * 1024.0);
    std::ostringstream output;
    output << std::fixed << std::setprecision(2) << gib << " GiB";
    return output.str();
}

std::string os_version() {
    using RtlGetVersionFunction = LONG(WINAPI*)(PRTL_OSVERSIONINFOW);
    const HMODULE module = GetModuleHandleW(L"ntdll.dll");
    const auto function = module
                              ? reinterpret_cast<RtlGetVersionFunction>(
                                    GetProcAddress(module, "RtlGetVersion"))
                              : nullptr;
    if (!function) {
        return "Microsoft Windows (version unavailable), x64";
    }
    RTL_OSVERSIONINFOW version{};
    version.dwOSVersionInfoSize = sizeof(version);
    if (function(&version) != 0) {
        return "Microsoft Windows (version unavailable), x64";
    }
    const char* name =
        version.dwBuildNumber >= 22000 ? "Windows 11" : "Windows 10";
    std::ostringstream output;
    output << name << " (" << version.dwMajorVersion << '.'
           << version.dwMinorVersion << ", Build "
           << version.dwBuildNumber << "), x64";
    return output.str();
}

std::string compiler_version() {
#ifdef _MSC_VER
    std::ostringstream output;
    output << "Microsoft Visual C++ " << (_MSC_VER / 100) << '.'
           << std::setfill('0') << std::setw(2) << (_MSC_VER % 100)
           << " (MSVC v143, _MSC_FULL_VER=" << _MSC_FULL_VER << ')';
    return output.str();
#else
    return "Unknown compiler";
#endif
}

std::filesystem::path results_directory() {
#ifdef BENCHMARK_SOURCE_DIR
    return std::filesystem::u8path(BENCHMARK_SOURCE_DIR) / "results";
#else
    return std::filesystem::current_path() / "results";
#endif
}

void write_csv(const std::filesystem::path& path,
               const std::vector<OperationResult>& results,
               const bool complete) {
    std::ofstream output(path, std::ios::binary | std::ios::trunc);
    output.exceptions(std::ios::failbit | std::ios::badbit);
    output << "Notation,Operation,Group,Iterations,Average_Time_ms,Checksum,Status\n";
    output << std::fixed << std::setprecision(6);
    for (const auto& result : results) {
        output << result.notation << ','
               << result.operation << ','
               << result.group << ','
               << result.iterations << ','
               << result.average_ms << ','
               << "0x" << std::hex << result.checksum << std::dec << ','
               << (complete ? "complete" : "checkpoint") << '\n';
    }
    output.close();
}

void print_results(const std::vector<OperationResult>& results) {
    std::cout << '\n'
              << std::left << std::setw(9) << "Notation"
              << std::setw(31) << "Operation"
              << std::setw(18) << "Group"
              << std::right << std::setw(14) << "Average (ms)" << '\n';
    std::cout << std::string(72, '-') << '\n';
    std::cout << std::fixed << std::setprecision(6);
    for (const auto& result : results) {
        std::cout << std::left << std::setw(9) << result.notation
                  << std::setw(31) << result.operation
                  << std::setw(18) << result.group
                  << std::right << std::setw(14) << result.average_ms << '\n';
    }
}

}  // namespace

int run_benchmark(const std::size_t iterations, const bool save_results) {
#ifndef NDEBUG
    throw std::runtime_error("Run this experiment in Release configuration");
#endif
#ifndef _WIN64
    throw std::runtime_error("Run this experiment with the x64 platform");
#endif
    if (iterations == 0) {
        throw std::invalid_argument("iterations must be non-zero");
    }

    std::cout << "Cryptographic Operation Time Test\n"
              << "Classic MIRACL / Type-A SSP / secp256k1 / SHA-256\n"
              << "CPU: " << cpu_name() << '\n'
              << "RAM: " << ram_size() << '\n'
              << "OS: " << os_version() << '\n'
              << "Compiler: " << compiler_version() << '\n'
              << "Configuration: Release x64, single thread\n"
              << "Iterations per operation: " << iterations << "\n\n";

    std::filesystem::path checkpoint;
    if (save_results) {
        const auto directory = results_directory();
        std::filesystem::create_directories(directory);
        checkpoint = directory /
            ("result." + std::to_string(GetCurrentProcessId()) + ".partial.csv");
    }

    std::vector<OperationResult> results;
    const auto on_result = [&](const OperationResult& result) {
        results.push_back(result);
        if (save_results) {
            write_csv(checkpoint, results, false);
        }
    };
    benchmark_secp256k1(iterations, on_result);
    benchmark_type_a_pairing(iterations, on_result);
    print_results(results);

    if (save_results) {
        const auto result_path = checkpoint.parent_path() / "result.csv";
        write_csv(checkpoint, results, true);
        std::filesystem::rename(checkpoint, result_path);
        std::cout << "\nSaved to results/result.csv in the project directory.\n";
    }
    return 0;
}
