# 设计建议 · 让加速入口保证原生执行

[项目总览](../README.md) · [配对数据](measurements.md) · [原始样本](../data/raw/) · [pyfcstm 运行时提案](https://github.com/HansBug/pyfcstm/issues/635)

## 用户只需要选一次

建议保留现有 `SimulationRuntime(model, ...)`，另设 `CompiledSimulationFactory(model, *, compiler="auto")`。编译工厂只构建原生实例。构造工厂时选择一次实现，对每拍速度本来影响很小。删除 `backend` 最有价值的地方在于调用者能确定本次任务一定走原生库，安装缺项或编译失败会在测试开始前暴露。

![模型编译、独立执行和回放](figures/architecture.svg)

### 可以运行的接口实验

以下代码针对仓库内固定的 Controller。先按[运行说明](../README.md#运行实验)准备绑定。完整文件见 [example.py](../example.py)。

```python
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
report = factory.run_cases(seed=905041, cases=64, length=128)
assert rt.cycle_count == 4
```

`step` 的列顺序是 `fault, requested, event_slot`。本例 `-1` 表示无事件，`0` 和 `1` 对应绑定时登记的 Start 和 Stop。建议产品在绑定时返回或公开列描述，允许用名字固定输入顺序，避免把生成代码里的事件编号暴露给用户。无事件时可以直接绑定两个输入。`run_cases` 单独初始化状态，不消费 `rt` 的输入源。例子的摘要校验值应为 `8211238959441333656`。

| 调用 | 适合的任务 | 已验证的行为 |
|---|---|---|
| `SimulationRuntimeBase.cycle(events=None, *, trace=False, inputs=None, diagnostics=False)` | 原有脚本和诊断入口 | 原 `CycleResult`、事件消费、输入快照、变量与配置查询，包含所有权检查 |
| `factory.create(...)` | 从相同模型反复开局 | 不重新编译。常量输入、部分内建输入源、稳定配置和完整变量的热启动 |
| `rt.bind_step(...)` | Python 根据当前输出决定下一拍 | 固定参数布局后直接绑定 CPython 方法，与 `cycle` 使用同一状态缓冲区。常量输入下可用 |
| `factory.run_cases(...)` | 大量独立、规则固定的随机用例 | C 内逐例重置、生成输入和执行。实验返回用例参数和滚动摘要 |
| `SimulationRuntime(...)` | 详细回放、解释失败、原始 Python 功能 | 原实现保持可独立使用。测试通过 `PythonRuntime` 适配到相同 ABC |

[共用 ABC](../simulation_contract.py)包含状态机、变量、拍数、`configuration`、`current_state`、参数、控制变量、输出、最近输入、结束与错误状态。`SupportsBoundStep` 是可选能力。原 Python 类保持默认历史语义，实验的加速工厂默认关闭历史，显式请求无限历史会提前失败。产品应将共同契约移到轻量模块，让原类和编译类直接继承，避免要求第三方继承内部代理。

[工厂](../compiled_simulation.py)与[接口校验](../interface_check.py)还演示了三条边界。

1. 先验证请求，再推进状态。无效事件、精度或取值范围、未知字段、`trace`、`diagnostics` 等不能导致半拍执行。接口测试检查 10 类非法或未支持请求。
2. 在同一实例交替使用普通调用和绑定调用，逐拍与 Python 对照。对 256 个可达前缀分别热启动，确认派生会话与父会话隔离。
3. 在旧实例已执行 2,048 拍时编译并加载交换区域顺序的另一版模型。独立跑 64 个随机用例后，旧实例继续执行 2,048 拍，与原 Python 会话比较。

### 从实验到产品仍需补足

这份实验使用已生成的 Controller 及其反转区域顺序的版本，工厂只接受 `controller_model()`。测试从源码及 PyPI 的模板重新生成未经插桩的 C 文件，检查与基准一致。带事件观测的适配器是预生成实验夹具。任意 DSL 到完整 ABI 的在线生成尚未交付。实验采用本地受信任地址绑定、有限输入布局和临时工作目录，只在一次性环境使用。

- 生产绑定需由版本明确的私有 C 函数表、类型标识和尺寸检查保护。预发行 CPython wheel 持有模块与状态对象，禁止向业务代码公开原始地址。基准验证了按 CPython 版本编译的扩展，同一份 `abi3` wheel 覆盖全部版本仍待验证。
- 普通调用需要明确能力矩阵。事件多槽、动态输入、抽象动作处理器、完整历史、追踪与诊断超过本夹具能力。能力不足要在改变状态之前说明，调用者可以显式创建 Python 会话进行回放。
- `run_cases` 的产品接口应可指定输入策略、用例范围、停止条件和观测量。保存模型摘要、编译参数、主种子、用例序号、首个失败拍、输入前缀和覆盖摘要。按全局用例号派生种子，保证重分片后样本不变。当前跨平台程序验证了单进程滚动摘要与状态隔离，完整首错定位、缩减和多 worker 合并参考[先前试验](https://github.com/HansBug/pyfcstm/issues/635#issuecomment-7761506858)。
- 输入或事件 fuzz 复用一个工厂。若每个用例都改变 DSL，编译时间仍可能主导总耗时。对只改参数和初始状态的测试，保留同一模型库并创建新实例。按批进入 C，批次之间检查取消和异常，按用例分片，多实例间不共享可变内存。

## compiler 的范围与优先级

`compiler` 接受 Python 字符串、`PathLike`、可执行文件与必选参数的序列，或[结构化配置](../toolchain.py)。名字由调用环境解析，可执行文件只处理为绝对路径并保留最后一层符号链接。这样既能保留驱动依赖的程序名，也允许外置安装。以下为等价入口中的不同选择，使用时任选其一。

```python
from pathlib import Path
from toolchain import CompilerSpec
from compiled_simulation import CompiledSimulationFactory, controller_model

model = controller_model()
auto = CompiledSimulationFactory(model)
gcc = CompiledSimulationFactory(model, compiler="gcc-15")
clang = CompiledSimulationFactory(model, compiler=Path("/opt/LLVM 20/bin/clang"))
win = CompiledSimulationFactory(model, compiler=Path(r"C:\Program Files\LLVM\bin\clang.exe"))
zig = CompiledSimulationFactory(model, compiler=(Path("/opt/Zig SDK/zig"), "cc"))
sdk = CompiledSimulationFactory(model, compiler=CompilerSpec(
    toolchain_file=Path("/opt/vendor/sdk.cmake"),
    launcher=("/opt/bin/ccache",),
))
tuned = CompiledSimulationFactory(model, compiler=CompilerSpec(
    compiler="/opt/vendor/bin/gcc",
    compile_options=("-O2", "-fno-fast-math"),
    link_options=("-Wl,--as-needed",),
))
```

| 输入 | 工具链选择 | 失败时的边界 |
|---|---|---|
| 绝对或相对路径、普通名字 | `CMAKE_C_COMPILER`。`gcc`、`clang`、`cl` 等均为程序名 | 名字不存在、目标 ABI 不匹配、链接失败均报告原错误 |
| `(exe, arg1, ...)` | 传给 CMake 的编译器列表，例如 `zig cc` | 命令行按参数传递，不拆分带空格路径。原型拒绝分号、空参数、换行和含空格的固定参数。后者可改用工具链文件或包装程序 |
| `CompilerSpec(toolchain_file=...)` | CMake 在启用 C 前读取文件，处理 sysroot、SDK 和运行库 | 与独立编译器选择互斥。文件和 wrapper 都是受信任的构建输入 |
| `compiler="zig"` | 明确要求当前 Python 环境的 `ziglang` | 包缺失就失败。使用机器上另一个 Zig 时传 `(path, "cc")` |
| `compiler="system"` | 使用环境提供的工具链，禁止自动选 pip Zig | 没有合适工具链就提示设置环境 |
| `compiler="auto"` 或省略 | 尊重显式的 `CC` 和环境工具链文件，否则启动系统选择 | 仅在自动探测阶段用尽合适系统候选后，才允许 CMake 改选 pip Zig |

成熟接口有明确的对应关系。[CMake 的编译器变量](https://cmake.org/cmake/help/v3.31/variable/CMAKE_LANG_COMPILER.html)允许把编译器和必选参数一起配置，同一构建树不能随意切换编译器。[CC](https://cmake.org/cmake/help/v3.31/envvar/CC.html)参与首次配置。[CMake toolchain file](https://cmake.org/cmake/help/v3.31/variable/CMAKE_TOOLCHAIN_FILE.html)保存整套环境。[launcher](https://cmake.org/cmake/help/v3.31/prop_tgt/LANG_COMPILER_LAUNCHER.html)负责调用编译器，例如缓存或日志。传进程参数列表也与 [Meson 的 binaries 配置](https://mesonbuild.com/Machine-files.html#binaries)一致。

在 Linux 上还做了[通过完整工厂的路径试验](../external_sdk.py)。把 GCC 和 Clang 链接到含中文与空格、未加入 PATH 的目录，分别传绝对路径和相对路径。另一组同时传 CMake 工具链文件、launcher、编译选项与链接选项。最后一组把 Zig 的可执行文件和整棵 lib 目录复制到 `开发工具 2026/Zig SDK/`，再传入 `(path, "cc")`。四组都验证了 CMake 实际选中的文件、绑定后的输出和独立批次校验值。[结果](../data/raw/remote/external-sdk.json)还包括显式缺失路径的拒绝。自带 Zig 使用常规工程，不能按已知 pip Zig 的受限构建规则估算时间。

复杂配置还应该允许调用者为子进程传入受控的环境差量，处理 `INCLUDE`、`LIB`、`SDKROOT` 和独立 SDK 的搜索路径。实验已测进程环境和工具链文件，公开 `env` 字段仍是建议。启动构建的宿主程序决定这些选项，DSL 不能控制本机命令。对显式参数、`CC` 与环境工具链文件冲突，产品应在首次配置前给出来源和解决办法。不要修改进程级 `PATH`。

## CMake 如何管到底

[主工程](../CMakeLists.txt)使用 `project(... LANGUAGES NONE)` 暂缓 C 的启用。Python 提供 CMake、Ninja、可选的 pip Zig 路径和本解释器的目标信息。常规模式走 [CheckLanguage](https://cmake.org/cmake/help/v3.31/module/CheckLanguage.html)。Windows 走[隔离的 CMake 子工程](../host_probe/select.cmake)，让相同 Python 解释器的子进程验证探测 DLL 是否真的能加载。系统候选不可用才在主工程设置 `zig;cc`，再执行 `enable_language(C)`。Python 没有在 CMake 失败后绕过它自行编译。对照计时中的直接编译命令只用于测基线。

1. **系统选择。** Unix 使用 CMake 默认规则。Windows 先试默认编译器，再试探测到的 Clang。Windows ARM64 的实测中，默认 MinGW 生成 `PE 0x8664`，本机 Python 加载报 193。第二个 Clang 生成 `0xaa64` 并加载成功。指定同一个错误目标的 GCC 时保留失败。
2. **伴随工具。** Windows 外置 Clang 要能找到资源编译器。通过 [CMAKE_PROGRAM_PATH](https://cmake.org/cmake/help/v3.31/variable/CMAKE_PROGRAM_PATH.html) 把驱动目录纳入 CMake 的程序查找。仅提供 `cl.exe` 路径不能构造完整 Visual Studio 环境，仍要有 [Developer Command Prompt](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line?view=msvc-170) 或同等的头文件、库和 SDK 配置。
3. **平台身份。** macOS 的 `/usr/bin/gcc` 可由 Xcode 分发到 Apple Clang。重命名该入口会影响工具查找。实验使用 `xcrun --find clang` 找实际路径，另测了 Homebrew GCC 15。记录 CMake 识别的家族、版本、已选路径、目标和实际加载结果。
4. **最后候选。** 缺少系统编译器时使用已经安装的 pip Zig，启动过程不联网安装任何东西。CMake 或生成器本身缺失就报告构建依赖缺失。编译器已经选定后，模型源码错误、链接失败、ABI 校验失败均不另换编译器。
5. **目标与构建。** 标准路径生成 `add_library(... SHARED)`。只在固定单翻译单元、已支持的驱动和参数组合下考虑[单命令目标](../single.cmake)。CMake 生成规则，Ninja 消费该工程。启用前检查与标准目标的 ABI、编译标志、依赖跟踪和链接产物。复杂工具链使用标准目标。实验没有把这项优化设为生产默认。
6. **已知 Zig 的冷启动。** [附加目标](../zig_model.cmake)只服务固定的 pip Zig 和单个模型入口。CMake 在系统候选不可用或用户指定 pip Zig 后，已知道整条受控命令。可在 `LANGUAGES NONE` 下直接声明目标，不再额外执行一次 C 编译器识别。仍由 CMake 确定选择和依赖，Ninja 执行生成的规则。该实验只做模型构建，不负责 Python 绑定和任意 CMake 项目。

## 缓存、失败和生命周期

| 层次 | 保存内容与失效条件 | 实验覆盖 |
|---|---|---|
| 工具链配置 | CMake、生成器、编译器实际路径与文件身份、目标、SDK、launcher、工具链文件及其引用、编译与链接参数、相关环境。任一变化即分开建树 | 新建工程、复用工程和工具参数选择已测。完整指纹及长期失效策略待实现 |
| 二进制制品 | 规范化模型、模板及渲染参数、ABI、代码生成器、监测模式和工具链指纹。原子发布到用户私有目录，构建锁按键划分 | 复用配置并交替生成两份不同模型。计时覆盖已知文件加载到第一拍，不包含缓存索引或命中校验 |
| 实例 | 工厂按引用持有库，实例存储独立，绑定方法延长状态寿命。Windows 上为不同内容生成不同 DLL 路径 | 旧实例与新模型并存，验证旧实例继续执行。原型在一次性工作目录运行，未实现生产缓存清理 |

产品应区分配置、编译、链接、加载、ABI 和运行时错误，保留选中原因和失败诊断，避免把环境变量值或凭证写入公共日志。只复用可校验且归当前用户所有的制品。未知来源的编译输入、工具链文件和动态库不应进入受信任 Python 进程。构建并发、Ctrl-C 清理、多进程原子发布、损坏缓存和锁定 DLL 都需要单独测试。

## 怎么安装

默认包保持原有依赖。建议 `pyfcstm[native]` 增加通用绑定 wheel、CMake 和 Ninja，适合已有系统编译器的用户。`pyfcstm[compiled]` 再带 pip Zig 备用。两个名字仍是提案。当前实验用 `python prepare_bridge.py prebuilt --only-driver` 模拟构建需要预制的通用扩展。

- CMake 和 Ninja 的实验版本是 `3.31.10` 和 `1.11.1.4`。优先使用本解释器里可定位的工具，生产中也可允许提供已验证的系统工具。首次 `cycle` 不触发联网安装。
- Linux 与 Windows 实验用 [Zig 0.15.2](https://pypi.org/project/ziglang/0.15.2/)，当前 macOS 实验用 [0.17.1](https://pypi.org/project/ziglang/0.17.1/)，后者的 macOS wheel 从 13 起。[0.16.0](https://pypi.org/project/ziglang/0.16.0/) 有 macOS 12 起的 wheel，macOS 12 本身未实测。按已验证的平台设兼容范围，并保留不带 Zig 的安装方式。
- 需要立即开始测试的 CI 镜像可在制作阶段显式预热。Zig 工具缓存与模型制品缓存的键和失效条件要分开，不能把二进制任意搬到不同 CPU 或运行库的环境。
- 工具下载量约 27–48 MB 和 118–153 MB 两档，详见[逐平台统计](../data/dependencies.csv)与[离线安装实验](../.github/workflows/package.yml)。未含 pyfcstm、原依赖及预制绑定。

## 正确性归属和发布前检查

模板的数值语义继续在[定长数值议题](https://github.com/HansBug/pyfcstm/issues/254#issuecomment-7761269645)和[模板比较问题](https://github.com/HansBug/pyfcstm/issues/636)跟踪。运行时负责边界校验、参数与状态传递、错误传播、能力说明和差分测试。模型专用修正规则不进入绑定。

建议第一版先支持受限模型的 `cycle`、`bind_step`、独立 `run_cases` 与确定性回放，逐项启用已验证能力。发布前至少扩展到嵌套状态、浮点、大模型、并行区域、错误路径和热启动，补齐真实 wheel 的安装矩阵。Windows 7、较旧 macOS、Python 全版本、原生 Windows ARM64 全依赖、Alpine 完整安装与缺失 Apple SDK 的环境都不能从本轮结果推定。
