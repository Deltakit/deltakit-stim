// Copyright 2021 Google LLC
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "stim/simulators/frame_simulator.h"

#include "gtest/gtest.h"

#include "stim/circuit/circuit.test.h"
#include "stim/gen/gen_surface_code.h"
#include "stim/mem/simd_word.test.h"
#include "stim/util_bot/test_util.test.h"

#include <array>
#include <string>
#include <vector>
#include "stim/gates/gates.h"

using namespace stim;

// two-qubit gates that transport leakage from gate metadata.
static inline std::vector<std::string> leakage_transporting_gate_names() {
    std::vector<std::string> names;
    for (const auto &g : GATE_DATA.items) {
        if ((g.flags & GATE_TRANSPORTS_LEAKAGE) && (g.flags & GATE_TARGETS_PAIRS)) {
            names.emplace_back(g.name);
        }
    }
    return names;
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, configuration_with_leakage, {
    auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(0.01) 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t batch_size = 500;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, batch_size);
    ASSERT_EQ(frame_sim.leakage_table, simd_bit_table<W>(circuit_stats.num_qubits, batch_size));
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_table_is_cleared_at_the_start_of_each_run, {
    auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(0.1) 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 10);
    frame_sim.do_circuit(circuit);
    circuit = Circuit(R"CIRCUIT(
        CZ 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    frame_sim.reset_all();
    frame_sim.do_circuit(circuit);
    ASSERT_EQ(frame_sim.leakage_table, simd_bit_table<W>(circuit_stats.num_qubits, 10));
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_reset, {
    auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(1) 0 1 2 3 4 5 6 7 8 9 10 11
        RL 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t batch_size = 500;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, batch_size);
    ASSERT_EQ(frame_sim.leakage_table, simd_bit_table<W>(circuit_stats.num_qubits, batch_size));
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_state_manipulated_via_leakage_channel, {
    auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(0.01) 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t n = 10'000;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);
    frame_sim.do_circuit(circuit);

    // All qubits have been targetted by the leakage channel so the expectation is that each
    // qubit will have been leaked in 1% of the shots
    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        int num_hits = 0;
        for (size_t k = 0; k < n; ++k) {
            num_hits += frame_sim.leakage_table[q][k];
        }
        EXPECT_NEAR(n * 0.01, num_hits, n * 0.005);
    }

    // Test case where leakage only affects a subset of the qubits in the circuit. In this case
    // only qubits 0, 1 and 7 should have been leaked 1% of the time.
    circuit = Circuit(R"CIRCUIT(
        R 0 1 2 3 4 5 6 7 8 9 10 11
        LEAKAGE(0.01) 0 1 7
    )CIRCUIT");
    frame_sim.reset_all();
    frame_sim.do_circuit(circuit);
    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        int num_hits = 0;
        for (size_t k = 0; k < n; ++k) {
            num_hits += frame_sim.leakage_table[q][k];
        }
        if (q == 0 || q == 1 || q == 7) {
            EXPECT_NEAR(n * 0.01, num_hits, n * 0.005);
        } else {
            ASSERT_EQ(num_hits, 0);
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_is_accompanied_by_an_immediate_dep1_event, {
    auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(0.01) 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t n = 20'000;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);
    frame_sim.do_LEAKAGE(circuit.operations[0]);

    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        int num_x_flips = 0;
        int num_z_flips = 0;
        for (size_t k = 0; k < n; ++k) {
            num_x_flips += frame_sim.x_table[q][k];
            num_z_flips += frame_sim.z_table[q][k];
        }
        EXPECT_NEAR(n * 0.5 * 0.01, num_x_flips, n * 0.5 * 0.005);
        EXPECT_NEAR(n * 0.5 * 0.01, num_z_flips, n * 0.5 * 0.005);
    }

    circuit = Circuit(R"CIRCUIT(
        R 0 1 2 3 4 5 6 7 8 9 10 11
        LEAKAGE(0.01) 0 1 7
    )CIRCUIT");
    frame_sim.x_table.clear();
    frame_sim.z_table.clear();
    frame_sim.do_LEAKAGE(circuit.operations[1]);
    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        int num_x_flips = 0;
        int num_z_flips = 0;
        for (size_t k = 0; k < n; ++k) {
            num_x_flips += frame_sim.x_table[q][k];
            num_z_flips += frame_sim.z_table[q][k];
        }
        if (q == 0 || q == 1 || q == 7) {
            EXPECT_NEAR(n * 0.5 * 0.01, num_x_flips, n * 0.5 * 0.005);
            EXPECT_NEAR(n * 0.5 * 0.01, num_z_flips, n * 0.5 * 0.005);
        } else {
            ASSERT_EQ(num_x_flips, 0);
            ASSERT_EQ(num_z_flips, 0);
        }
    }
})

Circuit generate_leakage_circuit_with_partial_reset(const std::string &reset_gate) {
    const std::string circuit = "LEAKAGE(0.1) 0 1 2 3 4 5 6 7 8 9 10 11\n" + reset_gate + " 4 5";
    return Circuit(circuit.c_str());
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, partial_reset_undoes_leakage_state, {
    for (const auto gate : { "MRX", "MRY", "MR", "RX", "RY", "R"}) {
        const auto circuit = generate_leakage_circuit_with_partial_reset(gate);
        const auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 10'000);
        frame_sim.do_circuit(circuit);
        for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
            if (q == 4 || q == 5) {
                ASSERT_FALSE(frame_sim.leakage_table[q].not_zero());
            } else {
                ASSERT_TRUE(frame_sim.leakage_table[q].not_zero());
            }
        }

    }
})

Circuit generate_leakage_circuit_with_complete_reset(const std::string &reset_gate) {
    const std::string circuit = "LEAKAGE(0.1) 0 1 2 3 4 5\n" + reset_gate + " 0 1 2 3 4 5";
    return Circuit(circuit.c_str());
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, complete_reset_undoes_leakage_state, {
    for (const auto gate : { "MRX", "MRY", "MR", "RX", "RY", "R"}) {
        const auto circuit = generate_leakage_circuit_with_complete_reset(gate);
        auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        const size_t n = 10'000;
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);
        frame_sim.do_circuit(circuit);
        for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
            // Qubits that have been reset should have their leakage state zero'd out
            ASSERT_FALSE(frame_sim.leakage_table[q].not_zero());
        }
    }
})

Circuit generate_leakage_circuit_with_two_qubit_gate(const std::string &two_qubit_gate) {
    const std::string circuit = "LEAKAGE(0.1) 0 1 2 3 4 5 6 7 8 9 10 11\n" + two_qubit_gate + " 0 1 2 3 4 5 6 7 8 9 10 11";
    return Circuit(circuit.c_str());
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leaked_qubits_depolarise_qubits_when_they_interact, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const auto circuit = generate_leakage_circuit_with_two_qubit_gate(gate);
        const auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        const size_t n = 10'000;
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);
        frame_sim.do_LEAKAGE(circuit.operations[0]);

        frame_sim.x_table.clear();
        frame_sim.z_table.clear();

        auto x_table = frame_sim.x_table;
        auto z_table = frame_sim.z_table;

        frame_sim.do_gate(circuit.operations[1]);

        for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
            size_t x_flips_given_gate = 0;
            size_t z_flips_given_gate = 0;
            for (size_t shot = 0; shot < n; ++shot) {
                x_flips_given_gate += x_table[q][shot] != frame_sim.x_table[q][shot];
                z_flips_given_gate += z_table[q][shot] != frame_sim.z_table[q][shot];
            }
            EXPECT_NEAR(n * 0.5 * 0.1, x_flips_given_gate, n * 0.5 * 0.05);
            EXPECT_NEAR(n * 0.5 * 0.1, z_flips_given_gate, n * 0.5 * 0.05);
        }
    }
})


TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, control_will_leak_target_if_leakage_spreading_is_certain_and_control_is_already_leaked, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const std::string circuit_str = std::string("LEAKAGE(1.0) 0\n") + gate + "(1.0, 0.0, 0.0, 0.0) 0 1\n";
        auto circuit = Circuit(circuit_str.c_str());
        auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 1);
        frame_sim.do_circuit(circuit);
        ASSERT_TRUE(frame_sim.leakage_table[1][0]);
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, target_will_leak_control_if_leakage_spreading_is_certain_and_target_is_already_leaked, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const std::string circuit_str = std::string("LEAKAGE(1.0) 1\n") + gate + "(0.0, 1.0, 0.0, 0.0) 0 1\n";
        auto circuit = Circuit(circuit_str.c_str());
        auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 1);
        frame_sim.do_circuit(circuit);
        ASSERT_TRUE(frame_sim.leakage_table[0][0]);
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_spreading_statistical_test, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const std::string circuit_str =
            std::string("LEAKAGE(0.03) 0 1 2 3 4 5 6 7 8 9 10 11\n") +
            gate + "(0.4, 0.4, 0.0, 0.0) 0 1 2 3 4 5 6 7 8 9 10 11\n";
        const auto circuit = Circuit(circuit_str.c_str());
        const auto circuit_stats = circuit.compute_stats();
        std::mt19937_64 rng(0);
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, std::move(rng));
        const size_t n = 10'000;
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);
        frame_sim.do_circuit(circuit);

        for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
            size_t num_leaked = 0;
            for (size_t shot = 0; shot < n; ++shot) {
                num_leaked += frame_sim.leakage_table[q][shot];
            }
            size_t expected_num_leaked = n * 0.03 + n * 0.03 * 0.4;
            EXPECT_NEAR(expected_num_leaked, num_leaked, expected_num_leaked * 0.2);
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, control_will_be_relaxed_and_target_leaked_if_leakage_mobility_is_certain_and_control_is_already_leaked, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const std::string circuit_str = std::string("LEAKAGE(1.0) 0\n") + gate + "(0.0, 0.0, 1.0, 0.0) 0 1\n";
        auto circuit = Circuit(circuit_str.c_str());
        auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 1);
        frame_sim.do_circuit(circuit);
        ASSERT_TRUE(frame_sim.leakage_table[1][0]);
        ASSERT_FALSE(frame_sim.leakage_table[0][0]);
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, target_will_be_relaxed_and_control_leaked_if_leakage_mobility_is_certain_and_target_is_already_leaked, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE(std::string("gate=") + gate);
        const std::string circuit_str = std::string("LEAKAGE(1.0) 1\n") + gate + "(0.0, 0.0, 0.0, 1.0) 0 1\n";
        auto circuit = Circuit(circuit_str.c_str());
        auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 1);
        frame_sim.do_circuit(circuit);
        ASSERT_TRUE(frame_sim.leakage_table[0][0]);
        ASSERT_FALSE(frame_sim.leakage_table[1][0]);
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, test_relaxation_channel, {
    const auto circuit = Circuit(R"CIRCUIT(
        LEAKAGE(0.6) 0 1 2 3 4 5 6 7 8 9 10 11
        RELAX(0.03) 0 1 2 3 4 5 6 7 8 9 10 11
    )CIRCUIT");
    const auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t n = 2560;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, n);

    frame_sim.do_LEAKAGE(circuit.operations[0]);
    size_t num_leaked_before_relaxation = 0;
    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        for (size_t shot = 0; shot < n; ++shot) {
            num_leaked_before_relaxation += frame_sim.leakage_table[q][shot];
        }
    }

    frame_sim.do_RELAX(circuit.operations[1]);
    size_t num_leaked_after_relaxation = 0;
    for (size_t q = 0; q < circuit_stats.num_qubits; ++q) {
        for (size_t shot = 0; shot < n; ++shot) {
            num_leaked_after_relaxation += frame_sim.leakage_table[q][shot];
        }
    }

    EXPECT_NEAR(num_leaked_before_relaxation * 0.97,
                num_leaked_after_relaxation,
                num_leaked_before_relaxation * 1.001);
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_heralding, {
    auto circuit = Circuit(R"CIRCUIT(
        HERALD_LEAKAGE_EVENT 1 3
        DETECTOR rec[-2]
        DETECTOR rec[-1]
        HERALD_LEAKAGE_EVENT(0.3) 1 3
        DETECTOR rec[-2]
        DETECTOR rec[-1]

        LEAKAGE(0.2) 1 3

        HERALD_LEAKAGE_EVENT 1 3
        DETECTOR rec[-2]
        DETECTOR rec[-1]
        HERALD_LEAKAGE_EVENT(0.3) 1 3
        DETECTOR rec[-2]
        DETECTOR rec[-1]
    )CIRCUIT");
    auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    const size_t batch_size = 50'000;
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, batch_size);
    frame_sim.do_circuit(circuit);

    for (size_t i = 0; i < 4; ++i) {
        ASSERT_EQ(frame_sim.det_record.storage[i].popcnt(), 0);
    }
    const size_t num_leaked = batch_size * 0.2;
    for (size_t i = 4; i < 6; ++i) {
        ASSERT_NEAR(frame_sim.det_record.storage[i].popcnt(), num_leaked, batch_size * 0.01);
    }
    const size_t noisy_num_leaked = num_leaked * 0.7;
    for (size_t i = 6; i < 8; ++i) {
        ASSERT_NEAR(frame_sim.det_record.storage[i].popcnt(), noisy_num_leaked, noisy_num_leaked * 0.05);
    }
})

/// The Pauli each qubit of a leakage transporting gate contributes to the gate's interaction,
/// as xz masks (X=1, Z=2, Y=3): {control axis, target axis}.
static std::pair<uint8_t, uint8_t> expected_leakage_axes_xz(const std::string &gate) {
    if (gate == "CX") {
        return {2, 1};
    }
    if (gate == "CY") {
        return {2, 3};
    }
    if (gate == "CZ") {
        return {2, 2};
    }
    if (gate == "SQRT_XX" || gate == "SQRT_XX_DAG") {
        return {1, 1};
    }
    throw std::invalid_argument("Unexpected leakage transporting gate: " + gate);
}

/// Counts in how many shots a qubit's X frame bit and Z frame bit are set.
template <size_t W>
static std::pair<size_t, size_t> count_frame_flips(const FrameSimulator<W> &sim, size_t q, size_t num_shots) {
    size_t x = 0;
    size_t z = 0;
    for (size_t shot = 0; shot < num_shots; shot++) {
        x += sim.x_table[q][shot];
        z += sim.z_table[q][shot];
    }
    return {x, z};
}

/// Runs `LEAKAGE(1) <leaked qubits>` then clears the frames then runs `gate(args) 0 1 2 3 ... 10 11`.
///
/// With the frames cleared, the gate's ideal action does nothing. What is left in the frames
/// afterwards is exactly what the gate did because of the leakage.
template <size_t W>
static FrameSimulator<W> frames_after_gate_on_leaked_qubits(
    const std::string &gate, const std::string &args, bool leak_controls, size_t num_shots) {
    const std::string leaked = leak_controls ? "0 2 4 6 8 10" : "1 3 5 7 9 11";
    const std::string circuit_str =
        "LEAKAGE(1) " + leaked + "\n" + gate + "(" + args + ") 0 1 2 3 4 5 6 7 8 9 10 11\n";
    const auto circuit = Circuit(circuit_str.c_str());
    const auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(
        circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, num_shots);
    frame_sim.do_LEAKAGE(circuit.operations[0]);
    frame_sim.x_table.clear();
    frame_sim.z_table.clear();
    frame_sim.do_gate(circuit.operations[1]);
    return frame_sim;
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, partner_of_leaked_qubit_gets_the_configured_pauli_channel, {
    const size_t n = 10'000;
    const double tolerance = n * 0.03;
    // Probability 0.3 of one Pauli on the partner in the direction being tested, and a certain but
    // different Pauli in the other direction, which must not be applied.
    const std::array<const char *, 3> tested{"0.3, 0, 0", "0, 0.3, 0", "0, 0, 0.3"};
    const std::array<const char *, 3> other{"0, 0, 1", "0, 0, 1", "1, 0, 0"};
    const std::array<uint8_t, 3> tested_xz{1, 3, 2};

    for (const auto &gate : leakage_transporting_gate_names()) {
        for (bool leak_controls : {true, false}) {
            for (size_t k = 0; k < 3; k++) {
                SCOPED_TRACE(
                    "gate=" + gate + " leak_controls=" + std::to_string(leak_controls) + " pauli=" + std::to_string(k));
                const std::string args = leak_controls ? std::string("0, 0, 0, 0, ") + tested[k] + ", " + other[k]
                                                       : std::string("0, 0, 0, 0, ") + other[k] + ", " + tested[k];
                const auto frame_sim = frames_after_gate_on_leaked_qubits<W>(gate, args, leak_controls, n);
                const auto axes = expected_leakage_axes_xz(gate);
                const uint8_t leaked_axis_xz = leak_controls ? axes.first : axes.second;

                for (size_t q = 0; q < 12; q++) {
                    const bool q_is_leaked = (q % 2 == 0) == leak_controls;
                    const auto [x_flips, z_flips] = count_frame_flips(frame_sim, q, n);
                    if (q_is_leaked) {
                        // Dephased along the axis it contributes to the gate, and nothing else.
                        if (leaked_axis_xz & 1) {
                            EXPECT_NEAR(n * 0.5, x_flips, tolerance);
                        } else {
                            EXPECT_EQ(x_flips, 0);
                        }
                        if (leaked_axis_xz & 2) {
                            EXPECT_NEAR(n * 0.5, z_flips, tolerance);
                        } else {
                            EXPECT_EQ(z_flips, 0);
                        }
                    } else {
                        // The configured Pauli with the configured probability, and nothing else.
                        if (tested_xz[k] & 1) {
                            EXPECT_NEAR(n * 0.3, x_flips, tolerance);
                        } else {
                            EXPECT_EQ(x_flips, 0);
                        }
                        if (tested_xz[k] & 2) {
                            EXPECT_NEAR(n * 0.3, z_flips, tolerance);
                        } else {
                            EXPECT_EQ(z_flips, 0);
                        }
                    }
                    // No leakage transport was requested.
                    EXPECT_EQ(frame_sim.leakage_table[q].popcnt(), q_is_leaked ? n : 0);
                }
            }
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, y_errors_on_the_partner_flip_both_frame_bits_together, {
    const size_t n = 10'000;
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE("gate=" + gate);
        const auto frame_sim =
            frames_after_gate_on_leaked_qubits<W>(gate, "0, 0, 0, 0, 0, 0.3, 0, 0, 0, 0", true, n);
        for (size_t q = 1; q < 12; q += 2) {
            ASSERT_EQ(frame_sim.x_table[q], frame_sim.z_table[q]);
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, partner_channel_of_quarters_matches_the_default_depolarization, {
    const size_t n = 10'000;
    const double tolerance = n * 0.03;
    for (const auto &gate : leakage_transporting_gate_names()) {
        for (bool leak_controls : {true, false}) {
            SCOPED_TRACE("gate=" + gate + " leak_controls=" + std::to_string(leak_controls));
            const auto frame_sim = frames_after_gate_on_leaked_qubits<W>(
                gate, "0, 0, 0, 0, 0.25, 0.25, 0.25, 0.25, 0.25, 0.25", leak_controls, n);
            for (size_t q = leak_controls ? 1 : 0; q < 12; q += 2) {
                const auto [x_flips, z_flips] = count_frame_flips(frame_sim, q, n);
                EXPECT_NEAR(n * 0.5, x_flips, tolerance);
                EXPECT_NEAR(n * 0.5, z_flips, tolerance);
                size_t y_flips = 0;
                for (size_t shot = 0; shot < n; shot++) {
                    y_flips += frame_sim.x_table[q][shot] && frame_sim.z_table[q][shot];
                }
                EXPECT_NEAR(n * 0.25, y_flips, tolerance);
            }
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, configured_partner_channel_does_nothing_without_leakage, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE("gate=" + gate);
        const std::string circuit_str = gate + "(0, 0, 0, 0, 0.2, 0.3, 0.5, 0.5, 0.3, 0.2) 0 1 2 3\n";
        const auto circuit = Circuit(circuit_str.c_str());
        const auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(
            circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_DETECTIONS_TO_MEMORY, 1000);
        frame_sim.x_table.clear();
        frame_sim.z_table.clear();
        frame_sim.do_gate(circuit.operations[0]);
        ASSERT_FALSE(frame_sim.x_table.data.not_zero());
        ASSERT_FALSE(frame_sim.z_table.data.not_zero());
        ASSERT_FALSE(frame_sim.leakage_table.data.not_zero());
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leakage_transport_still_works_with_a_configured_partner_channel, {
    for (const auto &gate : leakage_transporting_gate_names()) {
        SCOPED_TRACE("gate=" + gate);
        // Certain spreading from control to target.
        auto frame_sim = frames_after_gate_on_leaked_qubits<W>(gate, "1, 0, 0, 0, 0, 0, 0.3, 0, 0, 0.3", true, 100);
        for (size_t q = 0; q < 12; q++) {
            ASSERT_EQ(frame_sim.leakage_table[q].popcnt(), 100);
        }
        // Certain mobility from target to control.
        frame_sim = frames_after_gate_on_leaked_qubits<W>(gate, "0, 0, 0, 1, 0, 0, 0.3, 0, 0, 0.3", false, 100);
        for (size_t q = 0; q < 12; q++) {
            ASSERT_EQ(frame_sim.leakage_table[q].popcnt(), q % 2 == 0 ? 100 : 0);
        }
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, phase_error_on_partner_never_flips_a_z_basis_measurement, {
    // From https://github.com/Deltakit/deltakit-stim/issues/60: a CZ is diagonal in the computational
    // basis, so a leaked qubit that only imprints a phase can't flip a partner that is in |0>.
    const auto run = [](const char *circuit_str) -> size_t {
        const auto circuit = Circuit(circuit_str);
        const auto circuit_stats = circuit.compute_stats();
        FrameSimulator<W> frame_sim(
            circuit_stats, FrameSimulatorMode::STORE_MEASUREMENTS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
        frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_MEASUREMENTS_TO_MEMORY, 10'000);
        frame_sim.reset_all();
        frame_sim.do_circuit(circuit);
        return frame_sim.m_record.storage[0].popcnt();
    };
    ASSERT_EQ(
        run(R"CIRCUIT(
            R 0 1
            LEAKAGE(1) 0
            CZ(0, 0, 0, 0, 0, 0, 0.3, 0, 0, 0.3) 0 1
            M 1
        )CIRCUIT"),
        0);
    // The default behavior is to fully depolarize the partner.
    ASSERT_NEAR(
        run(R"CIRCUIT(
            R 0 1
            LEAKAGE(1) 0
            CZ 0 1
            M 1
        )CIRCUIT"),
        5000,
        300);
})

/// Samples a circuit and returns how often the xor of its last two measurements is set.
template <size_t W>
static size_t count_last_two_measurements_differing(const char *circuit_str, size_t num_shots) {
    const auto circuit = Circuit(circuit_str);
    const auto circuit_stats = circuit.compute_stats();
    FrameSimulator<W> frame_sim(
        circuit_stats, FrameSimulatorMode::STORE_MEASUREMENTS_TO_MEMORY, 0, INDEPENDENT_TEST_RNG());
    frame_sim.configure_for(circuit_stats, FrameSimulatorMode::STORE_MEASUREMENTS_TO_MEMORY, num_shots);
    frame_sim.reset_all();
    frame_sim.do_circuit(circuit);
    simd_bits<W> parity = frame_sim.m_record.storage[circuit_stats.num_measurements - 1];
    parity ^= frame_sim.m_record.storage[circuit_stats.num_measurements - 2];
    return parity.popcnt();
}

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, leaked_qubit_reads_at_random_after_acting_on_a_partner, {
    const size_t n = 10'000;
    // The partner's X basis measurement sees the frame of the leaked qubit through the CZ. The leaked
    // qubit's own measurement must not agree with it: it reads at random.
    ASSERT_NEAR(
        count_last_two_measurements_differing<W>(
            R"CIRCUIT(
                R 0
                RX 1
                LEAKAGE(1) 0
                CZ(0, 0, 0, 0, 0, 0, 0, 0, 0, 0) 0 1
                M 0
                MX 1
            )CIRCUIT",
            n),
        n * 0.5,
        n * 0.03);
    // Same for a qubit that returns to the computational subspace.
    ASSERT_NEAR(
        count_last_two_measurements_differing<W>(
            R"CIRCUIT(
                R 0
                RX 1
                LEAKAGE(1) 0
                CZ(0, 0, 0, 0, 0, 0, 0, 0, 0, 0) 0 1
                RELAX(1) 0
                M 0
                MX 1
            )CIRCUIT",
            n),
        n * 0.5,
        n * 0.03);
    // Measuring a still-leaked qubit twice gives the same result twice, as with the default form.
    for (const char *gate : {"CZ(0, 0, 0, 0, 0, 0, 0, 0, 0, 0)", "CZ"}) {
        const std::string circuit_str =
            std::string("R 0 1\nLEAKAGE(1) 0\n") + gate + " 0 1\nM 0\nM 0\n";
        ASSERT_EQ(count_last_two_measurements_differing<W>(circuit_str.c_str(), n), 0);
    }
})

TEST_EACH_WORD_SIZE_W(FrameSimulatorLeakage, qubits_leaked_by_transport_are_maximally_mixed_with_a_configured_partner_channel, {
    const size_t n = 10'000;
    // Spreading (first circuit) and mobility (second circuit) leak qubit 1, then RELAX returns it.
    // It comes back maximally mixed even though the partner channel put no error on it.
    for (const char *transport : {"1, 0, 0, 0", "0, 0, 1, 0"}) {
        const std::string circuit_str = std::string("R 0 1 2\nLEAKAGE(1) 0\nCZ(") + transport +
                                        ", 0, 0, 0, 0, 0, 0) 0 1\nRELAX(1) 1\nM 2 1\n";
        ASSERT_NEAR(count_last_two_measurements_differing<W>(circuit_str.c_str(), n), n * 0.5, n * 0.03);
    }
    // With mobility the control returns to the computational subspace, also maximally mixed.
    ASSERT_NEAR(
        count_last_two_measurements_differing<W>(
            R"CIRCUIT(
                R 0 2
                RX 1
                LEAKAGE(1) 0
                CZ(0, 0, 0, 0, 0, 0, 0, 0, 0, 0) 0 1
                CZ(0, 0, 1, 0, 0, 0, 0, 0, 0, 0) 0 2
                M 0
                MX 1
            )CIRCUIT",
            n),
        n * 0.5,
        n * 0.03);
})

