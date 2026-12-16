"""Run the public Controller fixture with no runtime selection and the default compiler."""
from compiled_simulation import CompiledSimulationFactory, controller_model
from simulation_contract import SimulationRuntimeBase


def start(rt: SimulationRuntimeBase):
    rt.cycle()
    rt.cycle(["Controller.Start"])


factory = CompiledSimulationFactory(controller_model()).prepare()
rt = factory.create(input_source={"fault": 0, "requested": 0})
start(rt)
step = rt.bind_step("motor", event_choices=("Controller.Start", "Controller.Stop"))
motor = step((0, 1, -1))
rt.cycle(inputs={"fault": 0, "requested": motor})
assert rt.cycle_count == 4
summary = factory.run_cases(seed=905041, cases=64, length=128)
assert summary.digest == "8211238959441333656"
assert rt.cycle_count == 4
print(factory.build_info)
print(summary)
