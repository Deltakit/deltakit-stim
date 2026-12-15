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

#include "stim/gates/gates.h"

using namespace stim;

static constexpr std::complex<float> i = std::complex<float>(0, 1);

void GateDataMap::add_gate_data_controlled(bool &failed) {
    add_gate(
        failed,
        Gate{
            .name = "XCX",
            .id = GateType::XCX,
            .best_candidate_inverse_id = GateType::XCX,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The X-controlled X gate.
First qubit is the control, second qubit is the target.

Applies an X gate to the target if the control is in the |-> state.

Negates the amplitude of the |->|-> state.

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.
)MARKDOWN",
            .unitary_data =
                {{0.5f, 0.5f, 0.5f, -0.5f},
                 {0.5f, 0.5f, -0.5f, 0.5f},
                 {0.5f, -0.5f, 0.5f, 0.5f},
                 {-0.5f, 0.5f, 0.5f, 0.5f}},
            .flow_data = {"+XI", "+ZX", "+IX", "+XZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
H 0
CNOT 0 1
H 0
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "XCY",
            .id = GateType::XCY,
            .best_candidate_inverse_id = GateType::XCY,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The X-controlled Y gate.
First qubit is the control, second qubit is the target.

Applies a Y gate to the target if the control is in the |-> state.

Negates the amplitude of the |->|-i> state.

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.
)MARKDOWN",
            .unitary_data =
                {{0.5f, 0.5f, -0.5f * i, 0.5f * i},
                 {0.5f, 0.5f, 0.5f * i, -0.5f * i},
                 {0.5f * i, -0.5f * i, 0.5f, 0.5f},
                 {-0.5f * i, 0.5f * i, 0.5f, 0.5f}},
            .flow_data = {"+XI", "+ZY", "+XX", "+XZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
H 0
S 1
S 1
S 1
CNOT 0 1
H 0
S 1
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "XCZ",
            .id = GateType::XCZ,
            .best_candidate_inverse_id = GateType::XCZ,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS | GATE_CAN_TARGET_BITS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The X-controlled Z gate.
Applies a Z gate to the target if the control is in the |-> state.
Equivalently: negates the amplitude of the |->|1> state.
Same as a CX gate, but with reversed qubit order.
The first qubit is the control, and the second qubit is the target.

To perform a classically controlled X, replace the Z target with a `rec`
target like rec[-2].

To perform an I or X gate as configured by sweep data, replace the
Z target with a `sweep` target like sweep[3].

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.

Example:

    # Bit flip qubit 5 controlled by qubit 2.
    XCZ 5 2

    # Perform CX 2 5 then CX 4 2.
    XCZ 5 2 2 4

    # Bit flip qubit 6 if the most recent measurement result was TRUE.
    XCZ 6 rec[-1]

    # Bit flip qubits 7 and 8 conditioned on sweep configuration data.
    XCZ 7 sweep[5] 8 sweep[5]
)MARKDOWN",
            .unitary_data = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 0}},
            .flow_data = {"+XI", "+ZZ", "+XX", "+IZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
CNOT 1 0
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "YCX",
            .id = GateType::YCX,
            .best_candidate_inverse_id = GateType::YCX,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Y-controlled X gate.
First qubit is the control, second qubit is the target.

Applies an X gate to the target if the control is in the |-i> state.

Negates the amplitude of the |-i>|-> state.

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.
)MARKDOWN",
            .unitary_data =
                {{0.5f, -i * 0.5f, 0.5f, i * 0.5f},
                 {i * 0.5f, 0.5f, -i * 0.5f, 0.5f},
                 {0.5f, i * 0.5f, 0.5f, -i * 0.5f},
                 {-i * 0.5f, 0.5f, i * 0.5f, 0.5f}},
            .flow_data = {"+XX", "+ZX", "+IX", "+YZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
S 0
S 0
S 0
H 1
CNOT 1 0
S 0
H 1
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "YCY",
            .id = GateType::YCY,
            .best_candidate_inverse_id = GateType::YCY,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Y-controlled Y gate.
First qubit is the control, second qubit is the target.

Applies a Y gate to the target if the control is in the |-i> state.

Negates the amplitude of the |-i>|-i> state.

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.
)MARKDOWN",
            .unitary_data =
                {{0.5f, -i * 0.5f, -i * 0.5f, 0.5f},
                 {i * 0.5f, 0.5f, -0.5f, -i * 0.5f},
                 {i * 0.5f, -0.5f, 0.5f, -i * 0.5f},
                 {0.5f, i * 0.5f, i * 0.5f, 0.5f}},
            .flow_data = {"+XY", "+ZY", "+YX", "+YZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
S 0
S 0
S 0
S 1
S 1
S 1
H 0
CNOT 0 1
H 0
S 0
S 1
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "YCZ",
            .id = GateType::YCZ,
            .best_candidate_inverse_id = GateType::YCZ,
            .arg_count = 0,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS | GATE_CAN_TARGET_BITS),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Y-controlled Z gate.
Applies a Z gate to the target if the control is in the |-i> state.
Equivalently: negates the amplitude of the |-i>|1> state.
Same as a CY gate, but with reversed qubit order.
The first qubit is called the control, and the second qubit is the target.

To perform a classically controlled Y, replace the Z target with a `rec`
target like rec[-2].

To perform an I or Y gate as configured by sweep data, replace the
Z target with a `sweep` target like sweep[3].

Parens Arguments:

    This instruction takes no parens arguments.

Targets:

    Qubit pairs to operate on.

Example:

    # Apply Y to qubit 5 controlled by qubit 2.
    YCZ 5 2

    # Perform CY 2 5 then CY 4 2.
    YCZ 5 2 2 4

    # Apply Y to qubit 6 if the most recent measurement result was TRUE.
    YCZ 6 rec[-1]

    # Apply Y to qubits 7 and 8 conditioned on sweep configuration data.
    YCZ 7 sweep[5] 8 sweep[5]
)MARKDOWN",
            .unitary_data = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 0, -i}, {0, 0, i, 0}},
            .flow_data = {"+XZ", "+ZZ", "+YX", "+IZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
S 0
S 0
S 0
CNOT 1 0
S 0
)CIRCUIT",
        });

    add_gate(
        failed,
        Gate{
            .name = "CX",
            .id = GateType::CX,
            .best_candidate_inverse_id = GateType::CX,
            .arg_count = ARG_COUNT_SYGIL_ZERO_FOUR_OR_TEN,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS | GATE_CAN_TARGET_BITS | GATE_IS_NOISY | GATE_TRANSPORTS_LEAKAGE),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Z-controlled X gate.
Applies an X gate to the target if the control is in the |1> state.
Equivalently: negates the amplitude of the |1>|-> state.
The first qubit is called the control, and the second qubit is the target.

To perform a classically controlled X, replace the control with a `rec`
target like rec[-2].

To perform an I or X gate as configured by sweep data, replace the
control with a `sweep` target like sweep[3].

Parens Arguments:

    Zero, four or ten arguments. They only take effect in shots where one of the
    two qubits is leaked.

    Four arguments: the probabilities of leakage spreading from control to
    target, spreading from target to control, mobility from control to target,
    and mobility from target to control.

    Ten arguments: the four above, then the disjoint Pauli probabilities
    (px, py, pz) applied to the target when the control is leaked, then the
    disjoint Pauli probabilities (px, py, pz) applied to the control when the
    target is leaked.

    With zero or four arguments, a leaked qubit fully depolarizes its partner.

Targets:

    Qubit pairs to operate on.

Example:

    # Bit flip qubit 5 controlled by qubit 2.
    CX 2 5

    # Perform CX 2 5 then CX 4 2.
    CX 2 5 4 2

    # Perform CX 2 5 with:
    #  * 1% probability of spreading leakage from control to target. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 2% probability of spreading leakage from target to control. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 3% probability of leakage mobility from control to target. That is, if the
    #    target is unleaked and the control is leaked, leak the target and relax the
    #    control with 5% probability if the control is leaked.
    #  * 4% probability of leakage mobility from target to control. That is, if the
    #    target is leaked and the control is unleaked, leak the control and relax the
    #    target with 4% probability if the target is leaked.
    # Note: leakage spreading is applied before leakage mobility, meaning spreading will
    #   dominate if both probabilities are set very high
    # Note: transport from control to target is handled before transport from target to
    #   control. This last point means that mobility in direction control -> target could
    #   (but is unlikely to) be overridden by spreading in the direction of
    #   target -> control, meaning our control would be "re-leaked".
    # Note: leakage can be introduced into a circuit via the LEAKAGE channel.
    CX(0.01, 0.02, 0.03, 0.04) 2 5

    # Perform CX 2 5 with the same leakage transport, and with a configured error
    # on the partner of a leaked qubit instead of full depolarization. The six extra
    # arguments are two disjoint Pauli channels (px, py, pz):
    #  * (0.3, 0, 0): if qubit 2 (the control) is leaked, apply X to qubit 5 with
    #    30% probability.
    #  * (0, 0, 0.1): if qubit 5 (the target) is leaked, apply Z to qubit 2 with
    #    10% probability.
    # In this form the leaked qubit is also dephased along the Pauli axis it
    # contributes to the gate (Z for the control, X for the target). It then acts
    # on its partner as a classical random bit instead of coherently completing the
    # gate: stabilizers it belonged to behave as if measured without it.
    # Its own measurement result stays random, and independent of its partners.
    # Note: the gate itself still runs on the leaked qubit's Pauli frame, so a
    #   partner that meets a leaked qubit once still gets the gate's own Pauli
    #   (X on the target, Z on the control) half the time. The configured
    #   channel is applied on top of that.
    # Note: passing (0.25, 0.25, 0.25) for both channels gives the same distribution
    #   as the zero and four argument forms.
    CX(0.01, 0.02, 0.03, 0.04, 0.3, 0, 0, 0, 0, 0.1) 2 5

    # Bit flip qubit 6 if the most recent measurement result was TRUE.
    CX rec[-1] 6

    # Bit flip qubits 7 and 8 conditioned on sweep configuration data.
    CX sweep[5] 7 sweep[5] 8
)MARKDOWN",
            .unitary_data = {{1, 0, 0, 0}, {0, 0, 0, 1}, {0, 0, 1, 0}, {0, 1, 0, 0}},
            .flow_data = {"+XX", "+ZI", "+IX", "+ZZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
CNOT 0 1
)CIRCUIT",
        });

    add_gate_alias(failed, "ZCX", "CX");
    add_gate_alias(failed, "CNOT", "CX");

    add_gate(
        failed,
        Gate{
            .name = "CY",
            .id = GateType::CY,
            .best_candidate_inverse_id = GateType::CY,
            .arg_count = ARG_COUNT_SYGIL_ZERO_FOUR_OR_TEN,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS | GATE_CAN_TARGET_BITS | GATE_IS_NOISY | GATE_TRANSPORTS_LEAKAGE),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Z-controlled Y gate.
Applies a Y gate to the target if the control is in the |1> state.
Equivalently: negates the amplitude of the |1>|-i> state.
The first qubit is the control, and the second qubit is the target.

To perform a classically controlled Y, replace the control with a `rec`
target like rec[-2].

To perform an I or Y gate as configured by sweep data, replace the
control with a `sweep` target like sweep[3].

Parens Arguments:

    Zero, four or ten arguments. They only take effect in shots where one of the
    two qubits is leaked.

    Four arguments: the probabilities of leakage spreading from control to
    target, spreading from target to control, mobility from control to target,
    and mobility from target to control.

    Ten arguments: the four above, then the disjoint Pauli probabilities
    (px, py, pz) applied to the target when the control is leaked, then the
    disjoint Pauli probabilities (px, py, pz) applied to the control when the
    target is leaked.

    With zero or four arguments, a leaked qubit fully depolarizes its partner.

Targets:

    Qubit pairs to operate on.

Example:

    # Apply Y to qubit 5 controlled by qubit 2.
    CY 2 5

    # Perform CY 2 5 then CY 4 2.
    CY 2 5 4 2

    # Perform CY 2 5 with:
    #  * 1% probability of spreading leakage from control to target. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 2% probability of spreading leakage from target to control. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 3% probability of leakage mobility from control to target. That is, if the
    #    target is unleaked and the control is leaked, leak the target and relax the
    #    control with 5% probability if the control is leaked.
    #  * 4% probability of leakage mobility from target to control. That is, if the
    #    target is leaked and the control is unleaked, leak the control and relax the
    #    target with 4% probability if the target is leaked.
    # Note: leakage spreading is applied before leakage mobility, meaning spreading will
    #   dominate if both probabilities are set very high
    # Note: transport from control to target is handled before transport from target to
    #   control. This last point means that mobility in direction control -> target could
    #   (but is unlikely to) be overridden by spreading in the direction of
    #   target -> control, meaning our control would be "re-leaked".
    # Note: leakage can be introduced into a circuit via the LEAKAGE channel.
    CY(0.01, 0.02, 0.03, 0.04) 2 5

    # Perform CY 2 5 with the same leakage transport, and with a configured error
    # on the partner of a leaked qubit instead of full depolarization. The six extra
    # arguments are two disjoint Pauli channels (px, py, pz):
    #  * (0, 0.3, 0): if qubit 2 (the control) is leaked, apply Y to qubit 5 with
    #    30% probability.
    #  * (0, 0, 0.1): if qubit 5 (the target) is leaked, apply Z to qubit 2 with
    #    10% probability.
    # In this form the leaked qubit is also dephased along the Pauli axis it
    # contributes to the gate (Z for the control, Y for the target). It then acts
    # on its partner as a classical random bit instead of coherently completing the
    # gate: stabilizers it belonged to behave as if measured without it.
    # Its own measurement result stays random, and independent of its partners.
    # Note: the gate itself still runs on the leaked qubit's Pauli frame, so a
    #   partner that meets a leaked qubit once still gets the gate's own Pauli
    #   (Y on the target, Z on the control) half the time. The configured
    #   channel is applied on top of that.
    # Note: passing (0.25, 0.25, 0.25) for both channels gives the same distribution
    #   as the zero and four argument forms.
    CY(0.01, 0.02, 0.03, 0.04, 0, 0.3, 0, 0, 0, 0.1) 2 5

    # Apply Y to qubit 6 if the most recent measurement result was TRUE.
    CY rec[-1] 6

    # Apply Y to qubits 7 and 8 conditioned on sweep configuration data.
    CY sweep[5] 7 sweep[5] 8
)MARKDOWN",
            .unitary_data = {{1, 0, 0, 0}, {0, 0, 0, -i}, {0, 0, 1, 0}, {0, i, 0, 0}},
            .flow_data = {"+XY", "+ZI", "+ZX", "+ZZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
S 1
S 1
S 1
CNOT 0 1
S 1
)CIRCUIT",
        });

    add_gate_alias(failed, "ZCY", "CY");

    add_gate(
        failed,
        Gate{
            .name = "CZ",
            .id = GateType::CZ,
            .best_candidate_inverse_id = GateType::CZ,
            .arg_count = ARG_COUNT_SYGIL_ZERO_FOUR_OR_TEN,
            .flags = (GateFlags)(GATE_IS_UNITARY | GATE_TARGETS_PAIRS | GATE_CAN_TARGET_BITS | GATE_IS_NOISY | GATE_TRANSPORTS_LEAKAGE),
            .category = "C_Two Qubit Clifford Gates",
            .help = R"MARKDOWN(
The Z-controlled Z gate.
Applies a Z gate to the target if the control is in the |1> state.
Equivalently: negates the amplitude of the |1>|1> state.
The first qubit is called the control, and the second qubit is the target.

To perform a classically controlled Z, replace either qubit with a `rec`
target like rec[-2].

To perform an I or Z gate as configured by sweep data, replace either qubit
with a `sweep` target like sweep[3].

Parens Arguments:

    Zero, four or ten arguments. They only take effect in shots where one of the
    two qubits is leaked.

    Four arguments: the probabilities of leakage spreading from control to
    target, spreading from target to control, mobility from control to target,
    and mobility from target to control.

    Ten arguments: the four above, then the disjoint Pauli probabilities
    (px, py, pz) applied to the target when the control is leaked, then the
    disjoint Pauli probabilities (px, py, pz) applied to the control when the
    target is leaked.

    With zero or four arguments, a leaked qubit fully depolarizes its partner.

Targets:

    Qubit pairs to operate on.

Example:

    # Apply Z to qubit 5 controlled by qubit 2.
    CZ 2 5

    # Perform CZ 2 5 then CZ 4 2.
    CZ 2 5 4 2

    # Apply Z to qubit 6 if the most recent measurement result was TRUE.
    CZ rec[-1] 6

    # Perform CZ 2 5 with:
    #  * 1% probability of spreading leakage from control to target. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 2% probability of spreading leakage from target to control. That is, the gate
    #    will cause qubit 5 to leak with 1% probability if qubit 2 is leaked
    #  * 3% probability of leakage mobility from control to target. That is, if the
    #    target is unleaked and the control is leaked, leak the target and relax the
    #    control with 5% probability if the control is leaked.
    #  * 4% probability of leakage mobility from target to control. That is, if the
    #    target is leaked and the control is unleaked, leak the control and relax the
    #    target with 4% probability if the target is leaked.
    # Note: leakage spreading is applied before leakage mobility, meaning spreading will
    #   dominate if both probabilities are set very high
    # Note: transport from control to target is handled before transport from target to
    #   control. This last point means that mobility in direction control -> target could
    #   (but is unlikely to) be overridden by spreading in the direction of
    #   target -> control, meaning our control would be "re-leaked".
    # Note: leakage can be introduced into a circuit via the LEAKAGE channel.
    CZ(0.01, 0.02, 0.03, 0.04) 2 5

    # Perform CZ 2 5 with the same leakage transport, and with a configured error
    # on the partner of a leaked qubit instead of full depolarization. The six extra
    # arguments are two disjoint Pauli channels (px, py, pz):
    #  * (0, 0, 0.3): if qubit 2 (the control) is leaked, apply Z to qubit 5 with
    #    30% probability.
    #  * (0, 0, 0.1): if qubit 5 (the target) is leaked, apply Z to qubit 2 with
    #    10% probability.
    # In this form the leaked qubit is also dephased along the Pauli axis it
    # contributes to the gate (Z for the control, Z for the target). It then acts
    # on its partner as a classical random bit instead of coherently completing the
    # gate: stabilizers it belonged to behave as if measured without it.
    # Its own measurement result stays random, and independent of its partners.
    # Note: the gate itself still runs on the leaked qubit's Pauli frame, so a
    #   partner that meets a leaked qubit once still gets the gate's own Pauli
    #   (Z on the target, Z on the control) half the time. The configured
    #   channel is applied on top of that.
    # Note: passing (0.25, 0.25, 0.25) for both channels gives the same distribution
    #   as the zero and four argument forms.
    CZ(0.01, 0.02, 0.03, 0.04, 0, 0, 0.3, 0, 0, 0.1) 2 5

    # Apply Z to qubit 7 if the 3rd most recent measurement result was TRUE.
    CZ 7 rec[-3]

    # Apply Z to qubits 7 and 8 conditioned on sweep configuration data.
    CZ sweep[5] 7 8 sweep[5]
)MARKDOWN",
            .unitary_data = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, -1}},
            .flow_data = {"+XZ", "+ZI", "+ZX", "+IZ"},
            .h_s_cx_m_r_decomposition = R"CIRCUIT(
H 1
CNOT 0 1
H 1
)CIRCUIT",
        });

    add_gate_alias(failed, "ZCZ", "CZ");
}
