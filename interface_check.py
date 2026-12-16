"""Public API and snapshot checks, with the original Python simulator as the oracle."""
import argparse
import inspect
import json
import tempfile
from pathlib import Path
from time import perf_counter_ns

from bench import EXPECTED, SEED, signals
from check import check as verify_library
from compiled_simulation import CompiledSimulationFactory, controller_model
from controller_adapter import CompiledSimulationRuntime
from pyfcstm.simulate import SimulationRuntime, SimulationRuntimeEventError
from rebuild import populate
from simulation_contract import PythonRuntime, SimulationRuntimeBase, SupportsBoundStep
from toolchain import HERE, binary, build, configure

RNG_MASK = (1 << 32) - 1
IDLE = {"fault": 0, "requested": 0}
NAMES = ("Controller.Start", "Controller.Stop")


def case_random(seed, index):
    state = (seed ^ (((index + 1) * 0x9E3779B9) & RNG_MASK)) or 0x243F6A88
    while True:
        state = (state ^ (state << 13)) & RNG_MASK
        state ^= state >> 17
        state = (state ^ (state << 5)) & RNG_MASK
        yield state


def inputs(model, r, previous):
    if model in ("events", "swapped"):
        x = (r >> 8) & 31
        return (int((r & 7) == 0), ((r >> 4) ^ previous) & 1, 1 if x == 0 else 0 if x < 4 else -1)
    raise ValueError(model)


class Reference:
    def __init__(self, model):
        self.model = model

    def create(self, **kwargs):
        return PythonRuntime(self.model, **kwargs)

    def new_trial(self, **kwargs):
        return self.create(history_size=0, **kwargs)


def view(rt: SimulationRuntimeBase):
    return (
        rt.state_machine,
        rt.current_state,
        rt.configuration,
        dict(rt.vars),
        dict(rt.control_variables),
        dict(rt.parameters),
        dict(rt.outputs),
        rt.last_inputs,
        rt.cycle_count,
        rt.is_ended,
        rt.is_error_state,
        rt.error_info,
        rt.input_source_error,
    )


def warm(factory):
    rt = factory.new_trial(input_source=dict(IDLE))
    rt.cycle()
    rt.cycle(["Controller.Start"])
    return rt


def branch(factory, rt):
    return factory.new_trial(
        input_source=dict(IDLE),
        initial_state=rt.configuration,
        initial_vars=dict(rt.vars),
        parameters=dict(rt.parameters),
    )


def ordinary(rt: SimulationRuntimeBase, row):
    fault, request, event = row
    events = None if event < 0 else [NAMES[event]]
    result = rt.cycle(events, inputs={"fault": fault, "requested": request})
    return result, rt.outputs["motor"]


def shape(cls):
    return [(arg.name, arg.kind, arg.default) for arg in inspect.signature(cls.cycle).parameters.values()]


def check(other, count):
    assert inspect.isabstract(SimulationRuntimeBase)
    assert all(
        issubclass(c, SimulationRuntimeBase) and not inspect.isabstract(c)
        for c in (CompiledSimulationRuntime, PythonRuntime)
    )
    assert shape(CompiledSimulationRuntime) == shape(SimulationRuntime) == shape(SimulationRuntimeBase)
    python = Reference(other.model)
    base = warm(python)
    active = warm(other)
    assert isinstance(base, SimulationRuntime)
    assert not isinstance(base, SupportsBoundStep) and isinstance(active, SupportsBoundStep)
    assert view(base) == view(active)
    original = view(active)
    a, b = branch(python, base), branch(other, active)
    step = b.bind_step("motor", event_choices=NAMES)
    no_event = b.bind_step("motor")
    x = case_random(SEED, 37)
    y = 0
    ordinary_count = 0
    for i in range(count):
        row = inputs("events", next(x), y)
        record, y = ordinary(a, row)
        if i % 2:
            result, value = ordinary(b, row)
            ordinary_count += 1
            assert record == result and dict(record.inputs) == dict(result.inputs)
        elif row[2] == -1 and i % 4 == 0:
            value = no_event(row[:2])
        else:
            value = step(row)
        assert value == y and view(a) == view(b)
    assert view(active) == view(base) == original
    before = view(b)
    rejected = []

    def reject(label, expected, call):
        try:
            call()
        except expected as exc:
            # Each invocation supplies exactly one expected boundary failure class.
            assert view(b) == before
            rejected.append((label, type(exc).__name__))
        else:
            raise AssertionError(label)

    reject("trace", NotImplementedError, lambda: b.cycle(trace=True))
    reject("diagnostics", NotImplementedError, lambda: b.cycle(diagnostics=True))
    reject("bad_event", SimulationRuntimeEventError, lambda: b.cycle(["No.Such.Event"]))
    reject("two_kinds", NotImplementedError, lambda: b.cycle(NAMES))
    reject("boolean", TypeError, lambda: step((True, 1, -1)))
    reject("bad_binary", ValueError, lambda: step((2, 1, -1)))
    reject("too_wide", OverflowError, lambda: step((1 << 80, 0, -1)))
    reject("missing_field", TypeError, lambda: step((1, 0)))
    reject("unlimited_history", NotImplementedError, lambda: other.create(input_source=dict(IDLE), history_size=None))
    assert other.create(input_source=dict(IDLE)).history_size == 0
    assert python.create(input_source=dict(IDLE)).history_size is None
    gaps = []
    for event, kind in [
        ("/Stop", "root_path"),
        ("...Stop", "relative_path"),
        (other.model.root_state.events["Stop"], "owned_event"),
    ]:
        stop_at = warm(python)
        accept = stop_at.cycle(event)
        assert accept.consumed_events == ("Controller.Stop",)
        fixed = warm(other)
        assert fixed.cycle(event) == accept and view(fixed) == view(stop_at)
        gaps.append(kind)
    assert len(gaps) == 3
    for events in (["/Stop", "Controller.Stop", "...Stop"], ["Controller.Stop"] * 3):
        l, r = warm(python), warm(other)
        assert l.cycle(events) == r.cycle(events) and view(l) == view(r)
    foreign = other.model.root_state.events["Stop"]
    from pyfcstm.model import load_state_machine_from_text

    text = (HERE / "controller.fcstm").read_text(encoding="utf-8")
    different = load_state_machine_from_text(text).root_state.events["Stop"]
    assert different is not foreign
    reject("same_name_foreign_event", SimulationRuntimeEventError, lambda: b.cycle(different))
    saved = warm(python)
    prefixes = []
    for i in range(256):
        v = next(x)
        row = inputs("events", v, saved.outputs["motor"])
        ordinary(saved, row)
        py_child, c_child = branch(python, saved), branch(other, saved)
        assert view(py_child) == view(c_child)
        step_row = (i % 2, (i // 2) % 2, -1)
        assert ordinary(py_child, step_row) == ordinary(c_child, step_row)
        assert view(py_child) == view(c_child)
        prefixes.append(str(saved.configuration))
    return dict(
        steps=count,
        ordinary=ordinary_count,
        bound=count - ordinary_count,
        hot_starts=len(prefixes),
        positions=sorted(set(prefixes)),
        unsupported_or_invalid=rejected,
        event_forms_checked=gaps,
        parent_unchanged=True,
        common_methods=sorted(SimulationRuntimeBase.__abstractmethods__),
    )

def active_snapshot(factory, python):
    """Keep a bound method live while another program is linked and loaded."""
    instance = warm(factory)
    original = warm(python)
    step = instance.bind_step("motor", event_choices=NAMES)
    table = signals(SEED)
    for i in range(2048):
        row = table[i]
        assert step(row) == ordinary(original, row)[1]
    prior = view(instance)
    assert prior == view(original)
    work = Path(tempfile.mkdtemp(prefix="alternate controller "))
    populate(work / "sources", "swapped", first=True)
    configure(work / "build", factory.compiler, source=work / "sources")
    build(work / "build")
    assert verify_library(str(binary(work / "build")), True) == EXPECTED["swapped"]
    summary = factory.run_cases(seed=SEED, cases=64, length=128)
    assert summary.digest == EXPECTED["random_digest"]
    assert view(instance) == prior
    for i in range(2048, 4096):
        row = table[i]
        assert step(row) == ordinary(original, row)[1]
    assert view(instance) == view(original)
    return dict(steps_before=2048, steps_after=2048, cases=summary._asdict())


def performance(factory, python):
    table = signals(SEED)
    events = [[NAMES[e]] if e >= 0 else None for _, _, e in table]
    samples = [dict(fault=f, requested=q) for f, q, _ in table]
    data = {"cycle_python": [], "cycle_compiled": [], "bound": []}
    for i in range(3):
        for name, creator in [("cycle_python", python), ("cycle_compiled", factory), ("bound", factory)]:
            rt = warm(creator)
            total = value = 0
            if name == "bound":
                step = rt.bind_step("motor", event_choices=NAMES)
                begin = perf_counter_ns()
                for tick in range(8192):
                    value = step(table[(tick ^ value) & 4095])
                    total += value
            else:
                begin = perf_counter_ns()
                for tick in range(8192):
                    index = (tick ^ value) & 4095
                    rt.cycle(events[index], inputs=samples[index])
                    value = rt.vars["motor"]
                    total += value
            data[name].append((perf_counter_ns() - begin) / 8192)
            assert total == EXPECTED["total"] and rt.cycle_count == 8194
    return data


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=HERE / "results")
    parser.add_argument("--bridge-dir", type=Path, default=HERE / "prebuilt")
    parser.add_argument("--compiler", default="auto")
    args = parser.parse_args()
    model = controller_model()
    factory = CompiledSimulationFactory(model, compiler=args.compiler, bridge_dir=args.bridge_dir).prepare()
    before = factory.build_info
    result = check(factory, 4096)
    reference = Reference(model)
    result["continuity"] = active_snapshot(factory, reference)
    result["times_ns"] = performance(factory, reference)
    assert factory.prepare() is factory and factory.build_info is before
    result["build"] = before
    args.output.mkdir(exist_ok=True, parents=True)
    (args.output / "interface.json").write_text(json.dumps(result, indent=2) + "\n", encoding="utf-8")
    print(result)
