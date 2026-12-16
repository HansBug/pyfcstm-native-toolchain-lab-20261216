"""Controller-only proof of a dedicated native factory. This file is not a pyfcstm release."""
import ctypes as C
from functools import lru_cache
import hashlib
import json
from pathlib import Path
import tempfile
from typing import NamedTuple

from bench import extension
from controller import ControllerProgram
from controller_adapter import CompiledSimulationRuntime, PatternRuntime
from pyfcstm.model import load_state_machine_from_text
from pyfcstm.simulate import (
    ConstantIntInput, IntegratedSequenceInput, ReplayInputPattern, SequenceInput, UniformIntInput,
)
from simulation_contract import SimulationRuntimeBase
from toolchain import HERE, binary, build, configure, identity


@lru_cache(maxsize=1)
def controller_model():
    source = (HERE / "controller.fcstm").read_text(encoding="utf-8")
    if hashlib.sha256(source.encode()).hexdigest() != "1672f88c7ace6d444d00b0581c167a22781b294e6b7df615248b1e021d31a7aa":
        raise ValueError("This adapter is only valid for the checked-in Controller")
    return load_state_machine_from_text(source)


class CampaignSummary(NamedTuple):
    seed: int
    cases: int
    length: int
    digest: str


class CompiledSimulationFactory:
    """One model library, many independent runtime states. A single thread prepares the lab fixture."""

    def __init__(self, model, *, compiler="auto", bridge_dir=None):
        if model is not controller_model():
            raise NotImplementedError("This experiment only accepts controller_model()")
        self.model = model
        self.compiler = compiler
        self._bridge_dir = Path(bridge_dir or HERE / "prebuilt")
        self._program = None
        self.build_info = None

    def prepare(self):
        if self._program is not None:
            return self
        manifest = json.loads((self._bridge_dir / "manifest.json").read_text(encoding="utf-8"))
        root = Path(tempfile.mkdtemp(prefix="compiled simulation "))
        path = (self._bridge_dir / manifest["driver"]).resolve(strict=True)
        (root / "driver-path.txt").write_text(str(path), encoding="utf-8")
        driver = extension(root, "driver")
        tree = root / "build"
        configure_ms = configure(tree, self.compiler)
        build_ms = build(tree)
        program = ControllerProgram(self.model, driver, binary(tree))
        program.campaign = program.lookup("random_cases", C.c_uint64, C.c_uint32, C.c_uint32, C.c_uint32)
        self.build_info = dict(configure_ms=configure_ms, build_ms=build_ms, **identity(tree))
        self._program = program
        return self

    def create(self, abstract_error_mode="raise", history_size=0, initial_state=None,
               initial_vars=None, parameters=None, input_source=None) -> SimulationRuntimeBase:
        if type(history_size) is not int or history_size != 0:
            raise NotImplementedError("The native Controller prototype has no history buffer")
        if abstract_error_mode != "raise" or (parameters is not None and dict(parameters)):
            raise NotImplementedError("Controller has no handlers or parameters")
        if type(input_source) is dict and all(
            type(value) in (int, float) and value in (0, 1) for value in input_source.values()
        ):
            runtime = CompiledSimulationRuntime
        elif type(input_source) in (IntegratedSequenceInput, ReplayInputPattern) or (
            type(input_source) is dict and all(
                type(value) in (ConstantIntInput, UniformIntInput, SequenceInput)
                or (type(value) in (int, float) and value in (0, 1))
                for value in input_source.values()
            )
        ):
            runtime = PatternRuntime
        else:
            raise NotImplementedError("Supply both binary inputs or a supported built-in pattern")
        return runtime(self.prepare()._program, input_source, initial_state, initial_vars)

    def new_trial(self, **options) -> SimulationRuntimeBase:
        return self.create(history_size=0, **options)

    def run_cases(self, *, seed, cases, length):
        """Run this fixture's C feedback generator. Only a checksum is returned in the lab."""
        if any(type(n) is not int or n < 0 or n > 0xffffffff for n in (seed, cases, length)):
            raise ValueError("Expected unsigned 32-bit arguments")
        if not cases or not length:
            raise ValueError("Expected nonzero test dimensions")
        value = self.prepare()._program.campaign(seed, cases, length)
        if not value:
            raise RuntimeError("Native campaign failed")
        return CampaignSummary(seed, cases, length, str(value))
