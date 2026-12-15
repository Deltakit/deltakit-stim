import collections

import deltakit_stim
import numpy as np


def test_phase_error_on_partner_of_leaked_qubit_does_not_flip_z_basis():
    # https://github.com/Deltakit/deltakit-stim/issues/60
    # A CZ is diagonal in the computational basis, so a leaked qubit that only
    # imprints a phase on its partner can't flip a partner that is in |0>.
    configured = deltakit_stim.Circuit("""
        LEAKAGE(1) 0
        CZ(0, 0, 0, 0, 0, 0, 0.3, 0, 0, 0.3) 0 1
        M 1
    """)
    assert not configured.compile_sampler(seed=1).sample(20_000).any()

    # By default the partner is fully depolarized.
    default = deltakit_stim.Circuit("""
        LEAKAGE(1) 0
        CZ 0 1
        M 1
    """)
    np.testing.assert_allclose(default.compile_sampler(seed=1).sample(20_000).mean(), 0.5, atol=0.03)


def test_single_gate_with_leaked_qubit_still_dephases_partner():
    # The gate still runs on the leaked qubit's Pauli frame, which LEAKAGE randomized. So a partner
    # that meets a leaked qubit once sees the gate's own Pauli half the time, whatever the channel.
    for pz in [0, 0.1, 0.5, 1]:
        circuit = deltakit_stim.Circuit(f"""
            LEAKAGE(1) 0
            H 1
            CZ(0, 0, 0, 0, 0, 0, {pz}, 0, 0, {pz}) 0 1
            H 1
            M 1
        """)
        np.testing.assert_allclose(circuit.compile_sampler(seed=1).sample(20_000).mean(), 0.5, atol=0.03)


def test_partner_channel_sets_relative_phase_of_partners_of_one_leaked_qubit():
    # Two partners of the same leaked qubit see the same random bit from the leaked qubit's frame,
    # so the parity of their phase flips is set by the configured channels alone.
    for p1, p2 in [(0, 0), (0.1, 0), (0.1, 0.3), (1, 0.25)]:
        circuit = deltakit_stim.Circuit(f"""
            RX 1 2
            LEAKAGE(1) 0
            CZ(0, 0, 0, 0, 0, 0, {p1}, 0, 0, 0) 0 1
            CZ(0, 0, 0, 0, 0, 0, {p2}, 0, 0, 0) 0 2
            MPP X1*X2
        """)
        expected = p1 * (1 - p2) + p2 * (1 - p1)
        np.testing.assert_allclose(circuit.compile_sampler(seed=1).sample(20_000).mean(), expected, atol=0.03)


def test_leaked_qubit_reads_at_random_after_acting_on_a_partner():
    # The partner's X basis measurement sees the leaked qubit's frame through the CZ. The leaked qubit's
    # own measurement, or its state after it relaxes, must not agree with it.
    for relax in ["", "RELAX(1) 0"]:
        circuit = deltakit_stim.Circuit(f"""
            R 0
            RX 1
            LEAKAGE(1) 0
            CZ(0, 0, 0, 0, 0, 0, 0, 0, 0, 0) 0 1
            {relax}
            M 0
            MX 1
        """)
        samples = circuit.compile_sampler(seed=1).sample(20_000)
        np.testing.assert_allclose((samples[:, 0] ^ samples[:, 1]).mean(), 0.5, atol=0.03)
        np.testing.assert_allclose(samples.mean(axis=0), [0.5, 0.5], atol=0.03)


def _cz_surface_code_operations() -> list[deltakit_stim.CircuitInstruction]:
    """A distance 3 rotated surface code memory circuit, with every CX written as H-CZ-H."""
    circuit = deltakit_stim.Circuit.generated("surface_code:rotated_memory_z", distance=3, rounds=4).flattened()
    result = deltakit_stim.Circuit()
    for inst in circuit:
        if inst.name == "CX":
            targets = [t.value for t in inst.targets_copy()]
            for c, t in zip(targets[0::2], targets[1::2]):
                result.append("H", [t])
                result.append("CZ", [c, t])
                result.append("H", [t])
        else:
            result.append(inst)
    return list(result)


def _surface_code_with_leaked_qubit(*, leaked: int, pz: float, model: str) -> deltakit_stim.Circuit:
    """Leaks a qubit right after the first round of the surface code memory circuit.

    Args:
        leaked: The qubit to leak. It stays leaked until it is next reset.
        pz: Probability of the Z error a leaked qubit puts on its partner in a CZ.
        model: 'reference' removes the CZs that touch the leaked qubit and puts the Z error on the
            partner by hand, which is what a qubit that takes no part in its gates does.
            'configured' uses LEAKAGE and the partner channel of the CZ.
            'default' uses LEAKAGE and the default depolarization of the partner.
    """
    out = deltakit_stim.Circuit()
    rounds_seen = 0
    is_leaked = False
    for inst in _cz_surface_code_operations():
        targets = [t.value for t in inst.targets_copy()]
        if inst.name == "CZ":
            if model == "configured":
                out.append("CZ", targets, [0, 0, 0, 0, 0, 0, pz, 0, 0, pz])
            elif model == "reference" and is_leaked and leaked in targets:
                partner = targets[0] if targets[1] == leaked else targets[1]
                out.append("Z_ERROR", [partner], pz)
            else:
                out.append(inst)
            continue
        if model == "reference" and is_leaked and inst.name in ("M", "MR") and leaked in targets:
            # A leaked qubit reads at random.
            out.append("X_ERROR", [leaked], 0.5)
        out.append(inst)
        if inst.name == "MR":
            rounds_seen += 1
            if leaked in targets:
                is_leaked = False
            if rounds_seen == 1:
                is_leaked = True
                if model != "reference":
                    out.append("LEAKAGE", [leaked], 1)
    return out


def _detection_events(circuit: deltakit_stim.Circuit, shots: int) -> np.ndarray:
    noiseless = deltakit_stim.Circuit()
    for inst in _cz_surface_code_operations():
        noiseless.append(inst)
    measurements = circuit.compile_sampler(seed=5).sample(shots)
    converter = noiseless.compile_m2d_converter()
    return converter.convert(measurements=measurements, append_observables=False).astype(np.float64)


def test_leaked_qubit_with_partner_channel_acts_like_a_qubit_missing_from_its_gates():
    shots = 20_000
    counts = collections.Counter(
        t.value for inst in _cz_surface_code_operations() if inst.name == "CZ" for t in inst.targets_copy()
    )
    measure_qubits = {
        t.value for inst in _cz_surface_code_operations() if inst.name == "MR" for t in inst.targets_copy()
    }
    bulk_data_qubit = max((q for q in counts if q not in measure_qubits), key=lambda q: counts[q])
    bulk_measure_qubit = max(measure_qubits, key=lambda q: counts[q])

    for leaked in [bulk_data_qubit, bulk_measure_qubit]:
        for pz in [0.05, 0.9]:
            reference = _detection_events(
                _surface_code_with_leaked_qubit(leaked=leaked, pz=pz, model="reference"), shots
            )
            configured = _detection_events(
                _surface_code_with_leaked_qubit(leaked=leaked, pz=pz, model="configured"), shots
            )
            default = _detection_events(_surface_code_with_leaked_qubit(leaked=leaked, pz=pz, model="default"), shots)

            # Same detection event rates and same pairwise correlations as the reference.
            np.testing.assert_allclose(configured.mean(axis=0), reference.mean(axis=0), atol=0.03)
            np.testing.assert_allclose(
                configured.T @ configured / shots, reference.T @ reference / shots, atol=0.03
            )

            # The default depolarization of the partner is a different model: it has more detection events.
            assert default.mean(axis=0).sum() > reference.mean(axis=0).sum() + 1
