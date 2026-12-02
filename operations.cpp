#include "operations.h"

#include <pairing_1.h>

#include <atomic>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <stdexcept>

namespace {

using Clock = std::chrono::high_resolution_clock;

volatile std::uint64_t g_benchmark_sink = 0;

template <typename Operation, typename Checksum>
double measure_average(const std::size_t iterations,
                       Operation&& operation,
                       Checksum&& checksum) {
    const auto start = Clock::now();
    for (std::size_t i = 0; i < iterations; ++i) {
        operation();
        std::atomic_signal_fence(std::memory_order_seq_cst);
    }
    const auto stop = Clock::now();

    g_benchmark_sink ^= checksum();
    const double total_ms =
        std::chrono::duration<double, std::milli>(stop - start).count();
    return total_ms / static_cast<double>(iterations);
}

std::uint64_t checksum_big(const Big& value) {
    Big copy = value;
    const int low = copy % 2'147'483'647;
    return static_cast<std::uint64_t>(
        static_cast<std::uint32_t>(low));
}

std::uint64_t checksum_point(const ECn& point) {
    Big x;
    Big y;
    point.get(x, y);
    return checksum_big(x) ^ (checksum_big(y) << 1U);
}

std::uint64_t checksum_g1(const G1& point) {
    Big x;
    Big y;
    point.g.get(x, y);
    return checksum_big(x) ^ (checksum_big(y) << 1U);
}

std::uint64_t checksum_gt(const GT& value) {
    Big x;
    Big y;
    value.g.get(x, y);
    return checksum_big(x) ^ (checksum_big(y) << 1U);
}

}  // namespace

void benchmark_secp256k1(
    const std::size_t iterations,
    const ResultCallback& callback) {
    // G0: secp256k1, E/Fp: y^2 = x^3 + 7.
    Miracl precision(20, 0);
    miracl* mip = &precision;
    mip->IOBASE = 16;

    char p_hex[] =
        "FFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFFEFFFFFC2F";
    char gx_hex[] =
        "79BE667EF9DCBBAC55A06295CE870B07029BFCDB2DCE28D959F2815B16F81798";
    char gy_hex[] =
        "483ADA7726A3C4655DA4FBFC0E1108A8FD17B448A68554199C47D08FFB10D4B8";
    char k_hex[] =
        "43D27E91226A19B58C7704E361A85DF012C49B356E802AD75913EE689A410F2D";

    Big p(p_hex);
    Big a = 0;
    Big b = 7;
    Big gx(gx_hex);
    Big gy(gy_hex);
    Big k(k_hex);

    ecurve(a, b, p, MR_PROJECTIVE);
    ECn generator(gx, gy);
    if (generator.iszero()) {
        throw std::runtime_error("secp256k1 generator initialization failed");
    }

    Big q_scalar = 3;
    ECn q = q_scalar * generator;
    ECn scalar_result;
    ECn addition_result;

    // Validation calls are outside the timed region.
    scalar_result = k * generator;
    addition_result = generator;
    addition_result += q;
    if (scalar_result.iszero() || addition_result.iszero()) {
        throw std::runtime_error("secp256k1 invariant test failed");
    }

    std::cout << "[G0] T_sm0 scalar multiplication started ("
              << iterations << " iterations)..." << std::endl;
    const double scalar_ms = measure_average(
        iterations,
        [&] { scalar_result = k * generator; },
        [&] { return checksum_point(scalar_result); });
    callback(
        {"T_sm0",
         "Scalar multiplication",
         "G0 / secp256k1",
         iterations,
         scalar_ms,
         checksum_point(scalar_result)});

    std::cout << "[G0] T_pa0 point addition started ("
              << iterations << " iterations)..." << std::endl;
    const double addition_ms = measure_average(
        iterations,
        [&] {
            addition_result = generator;
            addition_result += q;
        },
        [&] { return checksum_point(addition_result); });
    callback(
        {"T_pa0",
         "Point addition",
         "G0 / secp256k1",
         iterations,
         addition_ms,
         checksum_point(addition_result)});
}

void benchmark_type_a_pairing(
    const std::size_t iterations,
    const ResultCallback& callback) {
    // Classic MIRACL Type-1 SSP:
    // AES-128, E/Fp: y^2 = x^3 - 3x, embedding degree k = 2,
    // 1536-bit base field, 256-bit prime-order subgroup, SHA-256.
    PFC pfc(128);
    miracl* mip = get_mip();
    mip->IOBASE = 16;

    char scalar_hex[] =
        "43D27E91226A19B58C7704E361A85DF012C49B356E802AD75913EE689A410F2D";
    char hash_input[] = "alice@example.com";
    char point_p_id[] = "benchmark-point-P";
    char point_q_id[] = "benchmark-point-Q";

    Big scalar(scalar_hex);
    scalar %= pfc.order();
    if (scalar == 0) {
        scalar = 1;
    }

    G1 p;
    G1 q;
    pfc.hash_and_map(p, point_p_id);
    pfc.hash_and_map(q, point_q_id);
    if (p == q) {
        throw std::runtime_error("Type-A G1 point setup failed");
    }

    G1 add_result = p + q;
    G1 scalar_result = pfc.mult(p, scalar);
    G1 hash_result;
    pfc.hash_and_map(hash_result, hash_input);
    GT pairing_a = pfc.pairing(p, q);
    GT pairing_b = pfc.pairing(q, p);
    GT pairing_result = pairing_a;
    GT multiply_result = pairing_a * pairing_b;
    Big inverse_result = inverse(scalar, pfc.order());

    if (!pfc.member(pairing_a) ||
        (scalar * inverse_result) % pfc.order() != 1) {
        throw std::runtime_error("Type-A pairing profile self-test failed");
    }

    std::cout << "[G1] T_pa1 point addition started ("
              << iterations << " iterations)..." << std::endl;
    const double add_ms = measure_average(
        iterations,
        [&] { add_result = p + q; },
        [&] { return checksum_g1(add_result); });
    callback(
        {"T_pa1",
         "Point addition",
         "G1 / Type-A SSP",
         iterations,
         add_ms,
         checksum_g1(add_result)});

    std::cout << "[GT] T_pm target-group multiplication started ("
              << iterations << " iterations)..." << std::endl;
    const double multiply_ms = measure_average(
        iterations,
        [&] { multiply_result = pairing_a * pairing_b; },
        [&] { return checksum_gt(multiply_result); });
    callback(
        {"T_pm",
         "Target-group multiplication",
         "GT",
         iterations,
         multiply_ms,
         checksum_gt(multiply_result)});

    std::cout << "[Zq] T_mi modular inverse started ("
              << iterations << " iterations)..." << std::endl;
    const double inverse_ms = measure_average(
        iterations,
        [&] { inverse_result = inverse(scalar, pfc.order()); },
        [&] { return checksum_big(inverse_result); });
    callback(
        {"T_mi",
         "Modular inverse",
         "Zq",
         iterations,
         inverse_ms,
         checksum_big(inverse_result)});

    std::cout << "[G1] T_sm1 scalar multiplication started ("
              << iterations << " iterations)..." << std::endl;
    const double scalar_ms = measure_average(
        iterations,
        [&] { scalar_result = pfc.mult(p, scalar); },
        [&] { return checksum_g1(scalar_result); });
    callback(
        {"T_sm1",
         "Scalar multiplication",
         "G1 / Type-A SSP",
         iterations,
         scalar_ms,
         checksum_g1(scalar_result)});

    std::cout << "[G1] T_hp SHA-256 hash-to-point started ("
              << iterations << " iterations)..." << std::endl;
    const double hash_ms = measure_average(
        iterations,
        [&] { pfc.hash_and_map(hash_result, hash_input); },
        [&] { return checksum_g1(hash_result); });
    callback(
        {"T_hp",
         "SHA-256 hash-to-point",
         "G1 / Type-A SSP",
         iterations,
         hash_ms,
         checksum_g1(hash_result)});

    std::cout << "[Pairing] T_bp Type-1 Tate pairing started ("
              << iterations << " iterations)..." << std::endl;
    const double pairing_ms = measure_average(
        iterations,
        [&] { pairing_result = pfc.pairing(p, q); },
        [&] { return checksum_gt(pairing_result); });
    callback(
        {"T_bp",
         "Bilinear pairing",
         "G1 x G1 -> GT",
         iterations,
         pairing_ms,
         checksum_gt(pairing_result)});
}

