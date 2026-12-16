"""State access for the trusted Controller microbenchmark only."""
import ctypes as C
from types import MappingProxyType

from check import Cell, Program
from pyfcstm.model import Configuration
from pyfcstm.render.c_kernel import event_paths
from pyfcstm.simulate import CycleResult, SimulationRuntime, SimulationRuntimeEventError
from pyfcstm.simulate.inputs import _InputSources

CInt, CText, Size, VoidPtr = C.c_int, C.c_char_p, C.c_size_t, C.c_void_p
LIMIT = 64


def load_dso(path):
    lib = C.CDLL(str(path))

    def lookup(name, result, *args):
        fn = getattr(lib, name)
        fn.argtypes, fn.restype = args, result
        return fn

    return lookup


class ControllerProgram:
    """The native instance, bound step and ordinary queries share one state buffer."""

    def __init__(self, model, driver, library):
        self.model = model
        self.names = tuple(model.persistent_variables)
        self.events = tuple(event_paths(model))
        self.positions = {}
        self.driver = driver
        self.lookup = load_dso(library)
        self.address = self.lookup("program_info", VoidPtr)()
        self.ops = Program.from_address(self.address)
        if self.ops.kinds != b"iii" or self.ops.columns != 3 or self.ops.floating:
            raise ValueError("Unexpected Controller layout")
        self.workspace = Cell * ((self.ops.size + 7) // 8)
        self.start = self.lookup("begin_instance", CInt, VoidPtr, CText, VoidPtr)
        self.read = self.lookup("inspect_state", Size, VoidPtr, VoidPtr, VoidPtr, Size)
        self.status = self.lookup("status", C.c_ulonglong, VoidPtr, VoidPtr, VoidPtr, VoidPtr)
        self.motor = self.lookup("motor_value", C.c_longlong, VoidPtr)


class ControllerRuntime:
    def __init__(self, factory, source, position, values):
        self.factory = factory
        self.state_machine = factory.model
        self.sources = _InputSources(self.state_machine.inputs, source)
        self.storage = factory.workspace()
        self.flags = (CInt * 3)()
        self.events = (CInt * LIMIT)()
        self.inputs = (Cell * 2)()
        text = initial = None
        if position is not None:
            if (
                not isinstance(position, Configuration)
                or position._model is not self.state_machine
                or position.mode != "stable"
            ):
                raise ValueError("A stable Configuration of this model is required")
            if (
                values is None
                or set(values) != set(factory.names)
                or any(type(v) is not int or v not in (0, 1) for v in values.values())
            ):
                raise ValueError("Complete binary persistent state required")
            text = str(position).encode()
            initial = (Cell * len(factory.names))(*(Cell(i=values[k]) for k in factory.names))
        elif values is not None:
            raise NotImplementedError("No cold overrides in this experiment")
        if not factory.start(self.storage, text, initial):
            raise ValueError("Invalid Controller start")
        self._hot = position is not None
        self._step = factory.driver.bind((factory, self.storage), factory.address, C.addressof(self.storage))

    def bind_step(self, observe):
        if observe != "motor":
            raise ValueError("Only motor is bound by this experiment")
        return self._step

    @property
    def cycle_count(self):
        return self.factory.status(self.storage, self.flags, self.inputs, self.events)

    @property
    def last_inputs(self):
        if not self.cycle_count:
            return None
        return MappingProxyType(dict(fault=self.inputs[0].i, requested=self.inputs[1].i))

    @property
    def is_ended(self):
        return bool(self.cycle_count and self.flags[1])

    @property
    def parameters(self):
        return MappingProxyType({})

    def _snapshot(self):
        values = (Cell * len(self.factory.names))()
        text = C.create_string_buffer(256)
        n = self.factory.read(self.storage, values, text, len(text))
        if not 0 < n < len(text):
            raise ValueError("Invalid configuration length")
        return text.value.decode(), {k: values[i].i for i, k in enumerate(self.factory.names)}

    @property
    def configuration(self):
        text = self._snapshot()[0]
        mode = "stable" if self._hot or self.cycle_count else "initialization"
        positions = self.factory.positions
        if (text, mode) not in positions:
            positions[text, mode] = Configuration.parse(self.state_machine, text, mode=mode)
        return positions[text, mode]

    current_state = configuration

    @property
    def vars(self):
        return self._snapshot()[1]

    @property
    def outputs(self):
        return MappingProxyType(dict(motor=self.factory.motor(self.storage)))

    def cycle(self, events=None, *, trace=False, inputs=None, diagnostics=False):
        if trace or diagnostics:
            raise NotImplementedError("Trace and diagnostics require the Python runtime")
        supplied = (events,) if isinstance(events, str) else tuple(events or ())
        if any(name not in self.factory.events for name in supplied):
            raise SimulationRuntimeEventError("Expected a canonical Controller event name")
        if len(set(supplied)) > 1:
            raise NotImplementedError("The benchmark has a single event slot")
        slot = self.factory.events.index(supplied[0]) if supplied else -1
        snapshot = self.sources.read(self.sources.overrides(inputs))
        self._step((snapshot["fault"], snapshot["requested"], slot))
        self.factory.status(self.storage, self.flags, self.inputs, self.events)
        consumed = tuple(self.factory.events[i] for i in self.events[: self.flags[2]])
        result = CycleResult(
            input_events=supplied,
            consumed_events=consumed,
            inputs=snapshot,
            unconsumed_events=SimulationRuntime._unconsumed_event_names(list(supplied), list(consumed)),
            delta=bool(self.flags[0]),
        )
        self.sources.advance()
        return result
