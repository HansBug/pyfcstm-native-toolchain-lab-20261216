"""Parse the public DSL and regenerate both raw C fixtures with a pinned pyfcstm checkout."""
import argparse
import json
from pathlib import Path
import tempfile
from time import perf_counter_ns

from pyfcstm.model import load_state_machine_from_text
from pyfcstm.render import StateMachineCodeRenderer

HERE = Path(__file__).resolve().parent


def render(upstream, repeats):
    folder = upstream / "templates" / "c"
    notes = []
    with tempfile.TemporaryDirectory(prefix="render ") as tmp:
        for i in range(repeats):
            swapped = bool(i % 2)
            text = (HERE / ("controller_swapped.fcstm" if swapped else "controller.fcstm")).read_text(encoding="utf-8")
            expected = HERE / ("plain_swapped" if swapped else "plain")
            start = perf_counter_ns()
            model = load_state_machine_from_text(text)
            parsed = perf_counter_ns()
            renderer = StateMachineCodeRenderer(str(folder))
            for name in ("machine.c", "machine.h"):
                renderer.render_one_file(model, str(Path(tmp) / name), str(folder / (name + ".j2")))
            generated = perf_counter_ns()
            for name in ("machine.c", "machine.h"):
                if (Path(tmp) / name).read_text(encoding="utf-8") != (expected / name).read_text(encoding="utf-8"):
                    raise AssertionError((name, swapped))
            notes.append(dict(swapped=swapped, parse_ms=(parsed-start)/1e6, render_ms=(generated-parsed)/1e6))
    return notes


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--upstream", type=Path, default=HERE / "upstream")
    parser.add_argument("--output", type=Path, default=HERE / "results")
    args = parser.parse_args()
    data = render(args.upstream.resolve(), 8)
    args.output.mkdir(exist_ok=True, parents=True)
    (args.output / "render.json").write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")
    print("Matched both generated machines across", len(data), "renders")
