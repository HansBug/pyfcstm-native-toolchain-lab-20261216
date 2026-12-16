"""Executable interface experiment. The C adapter only accepts the published Controller fixture."""

from abc import ABC, abstractmethod
from typing import Any, Callable, FrozenSet, Mapping, Optional, Tuple, Union

from pyfcstm.model import Configuration, State, StateMachine
from pyfcstm.simulate import (
    CycleResult,
    SimulationRuntime,
)

Number = Union[int, float]
Values = Mapping[str, Number]


class SimulationRuntimeBase(ABC):
    """Common, observable single-cycle contract. Clients only read the state fields."""

    state_machine: StateMachine
    vars: Values
    cycle_count: int
    capabilities: FrozenSet[str]

    @abstractmethod
    def cycle(
        self,
        events: Any = None,
        *,
        trace: bool = False,
        inputs: Optional[Values] = None,
        diagnostics: bool = False,
    ) -> CycleResult:
        """Advance one logical cycle. Unsupported options are rejected before sampling."""

    @property
    @abstractmethod
    def configuration(self) -> Configuration:
        """Return the position with its configuration mode."""

    @property
    @abstractmethod
    def current_state(self) -> Union[State, Configuration]:
        """Return the leaf or the region configuration."""

    @property
    @abstractmethod
    def parameters(self) -> Values:
        """Return immutable construction-time parameters."""

    @property
    @abstractmethod
    def control_variables(self) -> Values:
        """Return detached control values."""

    @property
    @abstractmethod
    def outputs(self) -> Values:
        """Return detached output values."""

    @property
    @abstractmethod
    def last_inputs(self) -> Optional[Values]:
        """Return the last committed input sample, if any."""

    @property
    @abstractmethod
    def is_ended(self) -> bool:
        """Indicate normal termination."""

    @property
    @abstractmethod
    def is_error_state(self) -> bool:
        """Indicate a permanent runtime error."""

    @property
    @abstractmethod
    def error_info(self) -> Optional[Tuple[str, Exception]]:
        """Return the recorded action failure if present."""

    @property
    @abstractmethod
    def input_source_error(self):
        """Return a source advancement failure if present."""


class SupportsBoundStep(ABC):
    """Optional capability for callers who can supply a fixed input tuple."""

    @abstractmethod
    def bind_step(self, observe: str, *, event_choices: Tuple[str, ...] = ()) -> Callable:
        """Resolve output and event names once."""


class PythonRuntime(SimulationRuntime, SimulationRuntimeBase):
    """The inheritance experiment preserves the original constructor and implementation."""

    capabilities = frozenset(
        {
            "history",
            "trace",
            "diagnostics",
            "handlers",
            "multi_event",
            "short_events",
            "input_sources",
            "stable_start",
        }
    )
