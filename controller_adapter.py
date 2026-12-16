"""Adapt the restricted C fixture to the same abstract public surface."""

import ctypes as C
from types import MappingProxyType
from typing import Any, Optional
from pyfcstm.simulate import CycleResult, SimulationRuntime
from controller import ControllerRuntime
from simulation_contract import SimulationRuntimeBase, SupportsBoundStep, Values


class _Events:
    """Reuse the original resolution rules in this experiment. Extract one helper for a real implementation."""

    _normalize_events = SimulationRuntime._normalize_events
    _iter_event_inputs = SimulationRuntime._iter_event_inputs
    _is_single_event_input = staticmethod(SimulationRuntime._is_single_event_input)
    _has_event_path_member = staticmethod(SimulationRuntime._has_event_path_member)
    _parse_event = SimulationRuntime._parse_event
    _resolve_model_event = SimulationRuntime._resolve_model_event
    _resolve_event_path = SimulationRuntime._resolve_event_path
    _event_input_error = SimulationRuntime._event_input_error


class _ControllerBase(ControllerRuntime, _Events, SimulationRuntimeBase):
    """The fixture supports one canonical event kind per call and no handlers or history."""

    capabilities = frozenset({"stable_start", "short_events", "single_event_kind", "builtin_binary_inputs"})

    def cycle(
        self,
        events: Any = None,
        *,
        trace: bool = False,
        inputs: Optional[Values] = None,
        diagnostics: bool = False,
    ) -> CycleResult:
        if events is not None and not trace and not diagnostics:
            normalized, _ = self._normalize_events(events)
            events = tuple(event.path_name for event in normalized)
        return super().cycle(events, trace=trace, inputs=inputs, diagnostics=diagnostics)

    @property
    def history_size(self):
        return 0

    @property
    def history(self):
        return []

    @property
    def control_variables(self):
        values = self.vars
        return MappingProxyType({k: values[k] for k in self.state_machine.control_variables})

    @property
    def is_error_state(self):
        return self.sources.error is not None

    @property
    def error_info(self):
        return None

    @property
    def input_source_error(self):
        return self.sources.error


class PatternRuntime(_ControllerBase):
    """Keep source reads, validation and advancement on the original ordinary path."""

    def bind_step(self, observe, *, event_choices=()):
        raise NotImplementedError("A bound step would skip the configured input sources")


class CompiledSimulationRuntime(_ControllerBase, SupportsBoundStep):
    """Constancy of the external inputs permits binding the entire row."""

    capabilities = _ControllerBase.capabilities.union({"bound_step", "constant_binary"})

    def bind_step(self, observe, *, event_choices=()):
        step = super().bind_step(observe)
        if event_choices == tuple(self.factory.events):
            return step
        if event_choices:
            raise NotImplementedError("Only Controller.Start then Controller.Stop is bound here")

        if hasattr(self.factory.driver, "bind_pair"):
            return self.factory.driver.bind_pair(
                (self.factory, self.storage), self.factory.address, C.addressof(self.storage)
            )

        def no_event(row):
            if type(row) is not tuple or len(row) != 2:
                raise TypeError("Expected a complete Controller input pair")
            return step(row + (-1,))

        return no_event
