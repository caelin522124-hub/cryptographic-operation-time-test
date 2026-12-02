#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

struct OperationResult {
    std::string notation;
    std::string operation;
    std::string group;
    std::size_t iterations;
    double average_ms;
    std::uint64_t checksum;
};

using ResultCallback = std::function<void(const OperationResult&)>;

void benchmark_secp256k1(
    std::size_t iterations,
    const ResultCallback& callback);

void benchmark_type_a_pairing(
    std::size_t iterations,
    const ResultCallback& callback);

