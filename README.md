# pyfcstm 现场编译仿真 · 跨平台实验

[设计与接口](docs/design.md) · [性能对照](docs/measurements.md) · [速览 PDF](docs/summary.pdf) · [原始数据](data/raw/) · [工作流索引](data/runs.json) · [上游提案](https://github.com/HansBug/pyfcstm/issues/635)

**建议提供独立的 `CompiledSimulationFactory(model, compiler="auto")`。** 编译成功后保证原生执行，准备失败直接报告原因。现有 `SimulationRuntime` 继续独立用于解释执行和回放。二者共享 [`SimulationRuntimeBase`](simulation_contract.py)，调用方无需传 `backend`。

这是 HansBug 名下的临时公开研究仓库。实验限定为内置 C 模板生成的 Controller，含 Safety 和 Motion 两个有序区域。没有发布新的 pyfcstm 类或 extra。要支持任意模型，还需通用 ABI 生成、持久缓存、完整用例策略和发行测试。

## 实测结论

![九种宿主环境的配对吞吐](docs/figures/throughput.svg)

| 工作负载 | 参照 | 默认工具链，两轮合计的吞吐范围 |
|---|---|---:|
| Python 每拍决策，`bind_step` | 模型专用 CPython 扩展 | 95.6%–103.5% |
| C 内连续反馈 | 未插桩模板的纯 C 程序 | 93.2%–98.3% |
| 随机测试，每例 128 拍 | 同序列同检查的纯 C 程序 | 96.0%–99.9% |

- **长测。** 每次一亿拍，通用绑定 245.17 ns/拍，专用扩展 244.33 ns/拍。每次一百万例，随机批量 130.02 ns/拍，纯 C 128.20 ns/拍。[逐次计时与摘要](data/raw/remote/sustained.json)
- **易用性。** 普通 `cycle` 在八个完整接口环境中约有 11–17 倍加速，保留对象返回和状态查询。绑定方式使用完整输入元组和标量输出。[同一调用点对照](interface_check.py)
- **编译。** 复用工程并限定单个翻译单元，CMake 生成单命令、Ninja 启动，17/17 组同时满足相对直接编译同库的两项耗时 ≤ 110%。同轮普通动态库目标为 12/17。另测受限的 Zig 空缓存单命令，8 个宿主环境和 1 个离线容器都在相同动态库直接编译的 110% 内。Windows 首次用 Zig 仍可能需要几十秒。[冷启动与换模型](docs/measurements.md)
- **边界。** 全部指定编译器的表现有差异。Intel Mac 强制 Zig 的连续批次曾只有纯 C 的 85.2%，独立复跑的逐拍绑定为专用扩展的 79.8%。Windows 11 ARM 的原生绑定和 x64 Python 的完整接口分开测试。[完整数据与失败记录](docs/measurements.md)

## 运行实验

推荐 64 位 CPython 3.12、系统 C 工具链和独立虚拟环境。使用可信输入，在一次性目录运行。仓库只含源码与数据，预制 Python 扩展需要 Python 开发头文件。

```bash
python -m pip install pyfcstm==0.8.0 -r requirements.txt
python prepare_bridge.py prebuilt --only-driver
python example.py
python interface_check.py
```

第二步模拟发布者构建通用扩展。`example.py` 只现场编译模型库，输出应含 `8211238959441333656`。[离线验证](.github/workflows/package.yml)将这两步放进不同的容器，x64 和 ARM64 Debian slim 都能在没有系统编译器和网络的条件下完成客户端步骤。Alpine 只验证了原生层。

```python
from compiled_simulation import CompiledSimulationFactory, controller_model

factory = CompiledSimulationFactory(controller_model()).prepare()
rt = factory.create(input_source={"fault": 0, "requested": 0})
rt.cycle()
rt.cycle(["Controller.Start"])
step = rt.bind_step("motor", event_choices=("Controller.Start", "Controller.Stop"))
motor = step((0, 1, -1))
report = factory.run_cases(seed=905041, cases=64, length=128)
```

## 自定义编译器

| 场景 | 工厂参数 |
|---|---|
| 系统先选，最后考虑 pip Zig | 省略 `compiler` 或使用 `compiler="auto"` |
| 只允许系统工具链 | `compiler="system"` |
| 指定工具 | `compiler="gcc-15"`、`compiler="clang"`、`compiler="cl"` 或 `compiler="zig"` |
| 路径不在 PATH 或含空格 | `compiler=Path("/opt/LLVM 20/bin/clang")` |
| 必选子命令 | `compiler=(Path("/opt/tools/zig"), "cc")` |
| SDK 与编译缓存 | `compiler=CompilerSpec(toolchain_file=Path("sdk.cmake"), launcher=("ccache",))` |

`Path` 来自 `pathlib`，`CompilerSpec` 来自 [toolchain.py](toolchain.py)。MSVC 需要正确配置 SDK、头文件和库。macOS 要看 CMake 识别的实际编译器。[方案设计](docs/design.md)说明了参数冲突、缓存失效和 API 的兼容边界。

[外置 SDK 复现](external_sdk.py)在 Linux 上通过工厂验证中文、空格、相对路径、工具链文件和独立复制的 Zig。完成上述安装后，在已装 GCC 和 Clang 的 Linux 上运行 `python external_sdk.py`。[四组结果与错误路径](data/raw/remote/external-sdk.json)均可查阅。

![架构与生命周期](docs/figures/architecture.svg)

## 复核数据

```bash
python summarize.py
python figures.py
python report_tables.py
```

上述命令只用标准库，校验归档 SHA-256 并重建 CSV、图表和 Markdown。可选的 `python print_summary.py` 用 Python Markdown、Playwright、Chrome 和 Noto Sans CJK SC 导出速览。执行 `python bench.py auto --paired --repeats 9` 可重跑同平台对照。跨平台验证见[手动触发工作流](.github/workflows/)。基准使用受信任的本地地址绑定，实验目录保留已加载的库。请勿对外暴露地址接口或载入不可信二进制。

## 来源

- 原始控制器、内置模板和参考实现来自 [HansBug/pyfcstm 的固定版本](https://github.com/HansBug/pyfcstm/tree/6afd1c5ac78034d0c549a505e998a72f35d5db94)。
- 插桩模型、反转区域顺序夹具、CPython 微基准与适配器改编自[前次实验](https://gist.github.com/HansBug/ee6ff56142339ff3bf7af9bc5204268f)，使用 [LGPL](LICENSE)。
- [数值范围](https://github.com/HansBug/pyfcstm/issues/254#issuecomment-7761269645)与[模板比较语义](https://github.com/HansBug/pyfcstm/issues/636)由相关模板议题跟踪。
