# 跨平台实测 · 编译、逐拍交互和随机测试

[设计与可运行接口](design.md) · [原始样本](../data/raw/) · [样本校验和](../data/SHA256SUMS) · [汇总程序](../summarize.py) · [表格生成](../report_tables.py)

**结论。** 对固定 Controller 的长时间测试，可以用专用原生工厂。Python 每拍决策时用绑定方法。独立用例尽量在 C 内执行。普通 `cycle` 保留兼容能力，它仍有字典、事件和返回对象成本。第一次准备耗时随系统工具链和缓存差异很大，尤其需要在 Windows 的空 Zig 缓存上单独预算。

![默认工具链两轮累计吞吐](figures/throughput.svg)

## 怎么读这些数字

以[原提案的验收建议](https://github.com/HansBug/pyfcstm/issues/635#issuecomment-7761506858)为比较口径。每个比值单元格按「逐轮比值中位数 / 累计比值」排列，单位为 %。吞吐等于参照耗时除以候选耗时，越高越好。编译开销等于候选耗时除以参照耗时，越低越好。两个数字都达线才计入通过数。门槛用于设计讨论，不能视为产品保证。

| 集合 | 门槛 | 逐拍 / 专用绑定 | 连续批 / 纯 C | 随机批 / 纯 C |
| --- | ---: | ---: | ---: | ---: |
| 默认，第一轮 | ≥ 90% | 9/9 | 9/9 | 9/9 |
| 默认，第一轮 | ≥ 95% | 9/9 | 6/9 | 8/9 |
| 默认，第二轮 | ≥ 90% | 9/9 | 9/9 | 9/9 |
| 默认，第二轮 | ≥ 95% | 8/9 | 6/9 | 8/9 |
| 默认，两轮合并 | ≥ 90% | 9/9 | 9/9 | 9/9 |
| 默认，两轮合并 | ≥ 95% | 9/9 | 7/9 | 9/9 |
| 全工具链，第二轮 | ≥ 90% | 27/27 | 26/27 | 27/27 |
| 全工具链，第二轮 | ≥ 95% | 24/27 | 19/27 | 22/27 |

- [第一轮](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49745436393)和[第二轮](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49747500181)各有九个平台。第一轮 macOS 26 的强制 Zig 失败，因此总任务为红色。其 Apple Clang 默认路径和其他八个环境的默认数据均通过摘要检查。第二轮更新了 macOS 的 Zig，27 个组合都完成了正确性校验。所有执行和时钟测量只发生在 GitHub 托管 runner 和一台独立远端 Linux 机器上。
- 每个默认工具链每轮有 9 组，每个指定工具链有 7 组。每组使用相同种子，随机排列三类实验，各类内部按 ABBA 或 BAAB 顺序交替。两次同方法的耗时取均值。连续负载每次 1,048,576 拍，随机批每次 16,384 例 × 128 拍。逐组中位数和累计吞吐都从原始记录计算，未做异常值剔除。
- 组合的绝对 ns/拍取逐组耗时中位数。两个中位数相除不等于比值的中位数。原 Python 参考在单独的 8,192 拍前缀上测 5 次，使用相同反馈规则，关闭历史，预先准备输入映射。跨机器的绝对数值受托管环境影响，主要结论以同机配对为准。
- 模型是两个按顺序执行的并行区域 Safety 和 Motion。初始空拍和 Start 后运行。直接纯 C 程序使用未经观测插桩的内置模板。通用绑定、模型专用扩展和批量模型库含输入域、结束状态、事件与状态观测逻辑。代码见 [C 闭环](../workload.c)、[绑定层](../model/driver.c) 和 [Python 计时](../bench.py)。
- 普通反馈由前一拍 motor 与索引决定下一行，输入表有 4,096 行。逐拍绑定由 Python 选择完整输入元组并收到标量输出。C 批量一次进入动态库，C 内完成同样的反馈循环。直接纯 C 使用进程内单调时钟，不计进程启动。长反馈用输出和防止优化，同时核对 8,192 拍完整输出的 SHA-256。
- 随机批逐例初始化，独立派生 32 位种子，逐拍用 xorshift32 产生新输入和事件，下一拍请求与上一拍输出相关，滚动哈希覆盖所有 motor 输出。每个批次与独立 C 核对，另以 Python 跑 64 例 × 128 拍作为基准。实际应用的任意 Python 回调、全量日志、覆盖收集和失败缩减不在本计时内。

## 1 · 九种默认环境

| 宿主环境 | 工具链 | 逐拍 / 专用绑定 | 连续批 / 纯 C | 随机批 / 纯 C |
| --- | ---: | ---: | ---: | ---: |
| Ubuntu 22.04 x64 | GNU | 99.8 / 99.2 | 94.1 / 93.7 | 98.8 / 98.8 |
| Ubuntu 24.04 x64 | GNU | 99.5 / 98.7 | 98.0 / 98.3 | 99.2 / 99.1 |
| Ubuntu 24.04 ARM64 | GNU | 101.3 / 101.3 | 93.2 / 93.2 | 98.4 / 98.4 |
| macOS 15 ARM64 | AppleClang | 99.8 / 98.9 | 97.7 / 97.8 | 97.4 / 97.3 |
| macOS 15 Intel | AppleClang | 99.7 / 98.2 | 96.8 / 95.5 | 97.0 / 96.0 |
| macOS 26 ARM64 | AppleClang | 97.0 / 95.6 | 95.7 / 95.2 | 98.0 / 96.3 |
| Windows 2022 x64 | GNU | 102.1 / 103.5 | 97.5 / 97.6 | 99.3 / 99.1 |
| Windows 2025 x64 | GNU | 98.3 / 98.3 | 98.3 / 97.8 | 99.6 / 99.9 |
| Windows 11 ARM64 | Clang | 99.9 / 99.9 | 97.3 / 97.4 | 99.7 / 99.6 |

[两轮合并 CSV](../data/defaults.csv)依每个平台拼接 18 对样本。[分轮和可选编译器 CSV](../data/runtime.csv)保留各自的计时、极值、版本及原始文件路径。第二轮的绝对耗时如下。

| 环境和原始数据 | Python μs | 纯 C ns | 批处理 ns | 专用绑定 ns | 通用绑定 ns | 随机 C ns | 随机批 ns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu 22.04 x64](../data/raw/hosts/bench-ubuntu-22.04/auto.json) | 204.7 | 91.2 | 97.1 | 196.3 | 199.1 | 101.3 | 102.4 |
| [Ubuntu 24.04 x64](../data/raw/hosts/bench-ubuntu-24.04/auto.json) | 140.7 | 65.7 | 65.6 | 133.9 | 139.6 | 71.1 | 72.6 |
| [Ubuntu 24.04 ARM64](../data/raw/hosts/bench-ubuntu-24.04-arm/auto.json) | 158.6 | 110.8 | 118.9 | 245.9 | 243.3 | 118.0 | 120.4 |
| [macOS 15 ARM64](../data/raw/hosts/bench-macos-15/auto.json) | 157.6 | 113.9 | 122.0 | 230.4 | 231.5 | 119.2 | 127.0 |
| [macOS 15 Intel](../data/raw/hosts/bench-macos-15-intel/auto.json) | 479.6 | 156.5 | 155.2 | 525.3 | 523.8 | 163.4 | 169.7 |
| [macOS 26 ARM64](../data/raw/hosts/bench-macos-26/auto.json) | 166.0 | 140.9 | 149.9 | 275.0 | 274.8 | 146.4 | 151.9 |
| [Windows 2022 x64](../data/raw/hosts/bench-windows-2022/auto.json) | 250.7 | 118.8 | 121.7 | 285.9 | 271.3 | 129.1 | 130.1 |
| [Windows 2025 x64](../data/raw/hosts/bench-windows-2025/auto.json) | 257.5 | 122.7 | 123.9 | 278.0 | 286.2 | 130.9 | 132.0 |
| [Windows 11 ARM64](../data/raw/hosts/bench-windows-11-arm/auto.json) | — | 91.3 | 93.8 | 251.2 | 250.1 | 99.3 | 99.7 |

Win 11 ARM64 这一行是原生 ARM64 Python 加载 C 代码，使用预先固定的 Python 摘要。该行没有原生 ARM64 的 `SimulationRuntime` 实时对照。完整接口另在同型号 Windows ARM runner 上用 x64 Python 验证，不混算两种架构。

### 真实 API 的代价

| 测试环境 | 原 cycle μs | 编译 cycle μs | cycle 加速 | 绑定 ns | 解析 ms | 渲染 ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [macOS 15 ARM64](../data/raw/api/api-macos-15/interface.json) | 127.8 | 8.7 | 14.6× | 192.2 | 4.2 | 121.4 |
| [macOS 15 Intel](../data/raw/api/api-macos-15-intel/interface.json) | 820.9 | 68.4 | 12.0× | 831.2 | 21.3 | 690.5 |
| [macOS 26 ARM64](../data/raw/api/api-macos-26/interface.json) | 123.8 | 8.9 | 13.9× | 197.0 | 4.1 | 118.9 |
| [Ubuntu 24.04 x64](../data/raw/api/api-ubuntu-24.04/interface.json) | 276.6 | 19.2 | 14.4× | 292.7 | 8.7 | 240.2 |
| [Ubuntu 24.04 ARM64](../data/raw/api/api-ubuntu-24.04-arm/interface.json) | 160.5 | 12.8 | 12.5× | 257.5 | 6.5 | 178.7 |
| [Win 11 ARM 上的 x64 Python](../data/raw/api/api-windows-11-arm/interface.json) | 552.1 | 49.6 | 11.1× | 1007.3 | 22.4 | 696.3 |
| [Windows 2022 x64](../data/raw/api/api-windows-2022/interface.json) | 138.6 | 8.2 | 16.8× | 178.3 | 4.6 | 120.2 |
| [Windows 2025 x64](../data/raw/api/api-windows-2025/interface.json) | 129.7 | 7.8 | 16.7× | 178.7 | 4.6 | 119.2 |
| [slim 3.12 x64](../data/raw/package/package-ubuntu-24.04/interface.json) | 231.9 | 15.8 | 14.7× | 253.1 | 7.6 | 181.8 |
| [slim 3.12 ARM64](../data/raw/package/package-ubuntu-24.04-arm/interface.json) | 147.5 | 12.5 | 11.8× | 250.1 | 6.5 | 153.8 |

[接口数据](../data/interface.csv)每个环境校验 4,096 拍，两种路径各 2,048 拍，另做 256 个热启动和 10 类拒绝检查。额外计时各跑 3 轮 × 8,192 拍，统一读取 motor。单步兼容调用包含 `CycleResult` 和变量读取，绑定只取出一个标量。两类宿主数据的 runner、计时窗口及绑定调用方式并不完全相同，各表只在本行内做性能比较。解析和渲染是两个区域顺序交替后的中位数，只包含 DSL 解析和生成 `machine.c/h`，不含完整产品的额外 ABI 生成。

### 独立远端长测

Ubuntu x64，Xeon Platinum 8581C，单进程固定一颗逻辑 CPU，CPython 3.10，GCC 13.3。每类 ABBA 中每种方法重复两次，两次使用同一种子作配对。100 万例代表单次独立用例数。这里不把重复计时次数当成新用例。

| 工作量（每次） | 参照 ns/拍 | 候选 ns/拍 | 累计相对吞吐 |
| --- | ---: | ---: | ---: |
| 1 亿拍，专用扩展 → 通用绑定 | 244.33 | 245.17 | 99.66% |
| 1 亿拍，纯 C → 批量反馈 | 103.59 | 105.65 | 98.05% |
| 100 万例 × 128 拍，纯 C → 随机批 | 128.20 | 130.02 | 98.60% |

[长测的每次计时和哈希](../data/raw/remote/sustained.json) · [接口对照](../data/raw/remote/interface.json)。已装好实验工具时，可在独立工作目录执行 `python bench.py sustained --paired --steps 100000000 --cases 1000000 --repeats 1`。

## 2 · 所有指定编译器

| 平台 | 请求 | CMake 识别 | 逐拍 / 绑定 | 连续批 / C | 随机批 / C |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu 22.04 x64](../data/raw/hosts/bench-ubuntu-22.04/auto.json) | auto | GNU 11.4.0 | 99.5 / 97.3 | 93.6 / 93.2 | 98.8 / 99.0 |
| [Ubuntu 22.04 x64](../data/raw/hosts/bench-ubuntu-22.04/clang.json) | clang | Clang 14.0.0 | 103.1 / 102.1 | 95.7 / 95.8 | 97.9 / 98.3 |
| [Ubuntu 22.04 x64](../data/raw/hosts/bench-ubuntu-22.04/zig.json) | zig | Clang 20.1.2 | 98.6 / 98.4 | 96.8 / 98.0 | 96.9 / 96.8 |
| [Ubuntu 24.04 x64](../data/raw/hosts/bench-ubuntu-24.04/auto.json) | auto | GNU 13.3.0 | 96.2 / 95.0 | 97.3 / 98.1 | 97.8 / 98.6 |
| [Ubuntu 24.04 x64](../data/raw/hosts/bench-ubuntu-24.04/clang.json) | clang | Clang 18.1.3 | 96.9 / 96.2 | 97.1 / 97.8 | 98.5 / 98.9 |
| [Ubuntu 24.04 x64](../data/raw/hosts/bench-ubuntu-24.04/zig.json) | zig | Clang 20.1.2 | 94.2 / 92.3 | 94.2 / 94.2 | 94.4 / 94.4 |
| [Ubuntu 24.04 ARM64](../data/raw/hosts/bench-ubuntu-24.04-arm/auto.json) | auto | GNU 13.3.0 | 101.2 / 101.2 | 92.9 / 93.0 | 98.2 / 98.2 |
| [Ubuntu 24.04 ARM64](../data/raw/hosts/bench-ubuntu-24.04-arm/clang.json) | clang | Clang 18.1.3 | 99.2 / 99.2 | 100.8 / 100.9 | 102.1 / 102.2 |
| [Ubuntu 24.04 ARM64](../data/raw/hosts/bench-ubuntu-24.04-arm/zig.json) | zig | Clang 20.1.2 | 98.7 / 98.7 | 98.3 / 98.3 | 100.5 / 100.5 |
| [macOS 15 ARM64](../data/raw/hosts/bench-macos-15/auto.json) | auto | AppleClang 17.0.0.17000013 | 99.3 / 98.5 | 98.4 / 97.2 | 95.0 / 95.3 |
| [macOS 15 ARM64](../data/raw/hosts/bench-macos-15/homebrew.json) | homebrew | GNU 15.3.0 | 100.4 / 103.1 | 101.7 / 104.5 | 96.6 / 95.0 |
| [macOS 15 ARM64](../data/raw/hosts/bench-macos-15/zig.json) | zig | Clang 22.1.8 | 111.6 / 104.6 | 98.8 / 93.6 | 97.0 / 96.1 |
| [macOS 15 Intel](../data/raw/hosts/bench-macos-15-intel/auto.json) | auto | AppleClang 17.0.0.17000013 | 99.8 / 99.2 | 98.2 / 98.7 | 96.3 / 96.1 |
| [macOS 15 Intel](../data/raw/hosts/bench-macos-15-intel/homebrew.json) | homebrew | GNU 15.3.0 | 99.1 / 98.3 | 97.0 / 97.4 | 98.3 / 99.2 |
| [macOS 15 Intel](../data/raw/hosts/bench-macos-15-intel/zig.json) | zig | Clang 22.1.8 | 99.8 / 98.4 | 96.5 / 85.2 | 94.5 / 90.1 |
| [macOS 26 ARM64](../data/raw/hosts/bench-macos-26/auto.json) | auto | AppleClang 21.0.0.21000101 | 91.7 / 92.7 | 95.2 / 93.8 | 98.2 / 97.7 |
| [macOS 26 ARM64](../data/raw/hosts/bench-macos-26/homebrew.json) | homebrew | GNU 15.3.0 | 113.4 / 108.3 | 92.4 / 92.3 | 103.9 / 103.6 |
| [macOS 26 ARM64](../data/raw/hosts/bench-macos-26/zig.json) | zig | Clang 22.1.8 | 108.9 / 110.4 | 98.1 / 98.9 | 104.8 / 101.5 |
| [Windows 2022 x64](../data/raw/hosts/bench-windows-2022/auto.json) | auto | GNU 14.2.0 | 106.0 / 105.6 | 98.1 / 97.9 | 98.7 / 99.0 |
| [Windows 2022 x64](../data/raw/hosts/bench-windows-2022/msvc.json) | msvc | MSVC 19.44.35230.0 | 101.7 / 101.6 | 94.8 / 94.7 | 97.5 / 98.0 |
| [Windows 2022 x64](../data/raw/hosts/bench-windows-2022/zig.json) | zig | Clang 20.1.2 | 95.0 / 94.9 | 105.7 / 105.9 | 104.5 / 104.5 |
| [Windows 2025 x64](../data/raw/hosts/bench-windows-2025/auto.json) | auto | GNU 15.2.0 | 96.9 / 97.3 | 98.5 / 97.8 | 98.6 / 98.7 |
| [Windows 2025 x64](../data/raw/hosts/bench-windows-2025/msvc.json) | msvc | MSVC 19.52.37029.0 | 101.3 / 101.0 | 96.1 / 96.2 | 100.2 / 100.1 |
| [Windows 2025 x64](../data/raw/hosts/bench-windows-2025/zig.json) | zig | Clang 20.1.2 | 95.5 / 96.0 | 106.1 / 106.0 | 104.7 / 104.9 |
| [Windows 11 ARM64](../data/raw/hosts/bench-windows-11-arm/auto.json) | auto | Clang 22.1.8 | 100.1 / 100.1 | 97.4 / 97.5 | 99.2 / 99.5 |
| [Windows 11 ARM64](../data/raw/hosts/bench-windows-11-arm/msvc.json) | msvc | MSVC 19.52.37029.0 | 99.2 / 99.1 | 98.7 / 98.8 | 97.9 / 97.6 |
| [Windows 11 ARM64](../data/raw/hosts/bench-windows-11-arm/zig.json) | zig | Clang 20.1.2 | 97.5 / 101.2 | 98.2 / 99.3 | 98.8 / 92.3 |

第二轮 macOS 选择 Zig 只编译模型和原生基准，Python 扩展由 Apple Clang 构建。该行逐拍比值是与平台专用绑定的横向对照，包含两种编译器的差异。其他平台的同一行通常使用相同编译器，详见 CSV 中的 `bridge` 列。`GNU` 在 Windows 默认环境指 MinGW。仅看程序名字不足以把 macOS 的 `gcc` 归为 GNU GCC。

### Intel Mac 与 Zig 的独立复跑

| 轮次 | 逐拍 / 专用绑定 | 连续批 / 纯 C | 随机批 / 纯 C |
| --- | ---: | ---: | ---: |
| [第二轮](../data/raw/hosts/bench-macos-15-intel/zig.json) | 99.8 / 98.4 | 96.5 / 85.2 | 94.5 / 90.1 |
| [固定条件复跑](../data/raw/repeat/bench-macos-15-intel/zig.json) | 83.2 / 79.8 | 96.8 / 95.5 | 90.3 / 94.1 |

第二轮的连续批量在最后一组跌到 53.3%，这一组平均每拍纯 C 约 176 ns、动态库约 331 ns。保留全部样本，并在[新的同标签 runner](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49748940363)原样复跑。复跑不替换首次结果，不计入 27 组的通过数。该次 Zig 连续批回到 95.5%，但逐拍绑定累计降为 79.8%。同机 Apple Clang 默认三项都高于 95%，Homebrew GCC 的随机批逐组中位数只有 89.0%。因此保留 Intel Mac 上自选工具链的性能风险，不能从单次通过推断稳定达标。现有数据不足以将波动归因于特定编译器或机器负载。

## 3 · 编译耗时

![首次和复用构建](figures/compile.svg)

不同问题要使用不同的参照。直接调用编译器生成相同动态库能隔离构建管理开销。未经插桩的模板生成独立可执行程序，衡量用户熟悉的原生路径，但 DLL 与可执行程序的链接和导出成本不相同。两种口径同时列出。

| 候选耗时 / 参照耗时 | ≤ 110% | ≤ 105% |
| --- | ---: | ---: |
| 常规工程 / 直接编译动态库 | 12/21 | 11/21 |
| 常规工程 / C 模板可执行程序 | 18/21 | 15/21 |
| 复测常规目标 / 直接编译动态库 | 12/17 | 7/17 |
| 单命令目标，经 CMake 启动 / 直接编译动态库 | 13/17 | 8/17 |
| 单命令目标，经 Ninja 启动 / 直接编译动态库 | 17/17 | 14/17 |

每次交替更新正常区域顺序与反向顺序。两个模型分别产生 `17594366112865121284`、`11433889654924897029`，每次构建后复制到独立路径加载并验证，避免文件锁和重复加载旧产物。配置、编译及链接计时不含源码复制、下载、渲染、安装 Python 扩展和事后数值校验。

### 普通 CMake 工程与直接编译

下表均为 ms。[第一项构建对照](../rebuild.py)每组 5 轮，第一列的首次值是该任务首次准备的单次观测。新工程会重做配置，复用工程只执行 `cmake --build`，直接同库由同一编译器一步完成编译与链接。此轮 macOS Zig 为 0.15.2，SDK 为 macOS 15 系列。

| 宿主 | 请求 | 首次配置+构建 | 新工程 | 复用工程 | 直接同库 | 模板可执行 | 复用/直接 % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu 24.04 x64](../data/raw/build/build-ubuntu-24.04/auto.json) | auto | 2864 | 918 | 730 | 728 | 684 | 100.7 / 100.7 |
| [Ubuntu 24.04 x64](../data/raw/build/build-ubuntu-24.04/clang.json) | clang | 3581 | 684 | 554 | 544 | 534 | 101.3 / 101.5 |
| [Ubuntu 24.04 x64](../data/raw/build/build-ubuntu-24.04/zig.json) | zig | 3359 | 674 | 575 | 562 | 550 | 102.4 / 102.7 |
| [Ubuntu 24.04 ARM64](../data/raw/build/build-ubuntu-24.04-arm/auto.json) | auto | 1385 | 1264 | 986 | 979 | 919 | 100.9 / 101.9 |
| [Ubuntu 24.04 ARM64](../data/raw/build/build-ubuntu-24.04-arm/clang.json) | clang | 2881 | 893 | 738 | 715 | 721 | 103.1 / 103.2 |
| [Ubuntu 24.04 ARM64](../data/raw/build/build-ubuntu-24.04-arm/zig.json) | zig | 3957 | 930 | 797 | 776 | 763 | 102.9 / 102.7 |
| [macOS 15 ARM64](../data/raw/build/build-macos-15/auto.json) | auto | 3406 | 1753 | 974 | 786 | 829 | 111.3 / 108.7 |
| [macOS 15 ARM64](../data/raw/build/build-macos-15/homebrew.json) | homebrew | 4036 | 1920 | 1305 | 1156 | 1262 | 104.1 / 107.7 |
| [macOS 15 ARM64](../data/raw/build/build-macos-15/zig.json) | zig | 7292 | 1233 | 959 | 769 | 834 | 122.0 / 127.0 |
| [macOS 15 Intel](../data/raw/build/build-macos-15-intel/auto.json) | auto | 9848 | 2828 | 1209 | 1081 | 1194 | 112.0 / 114.9 |
| [macOS 15 Intel](../data/raw/build/build-macos-15-intel/homebrew.json) | homebrew | 8264 | 4069 | 2233 | 2182 | 2344 | 101.1 / 102.7 |
| [macOS 15 Intel](../data/raw/build/build-macos-15-intel/zig.json) | zig | 14891 | 2268 | 1657 | 1346 | 1377 | 99.7 / 102.0 |
| [Windows 2022 x64](../data/raw/build/build-windows-2022/auto.json) | auto | 7323 | 2797 | 1087 | 1043 | 1444 | 104.3 / 103.3 |
| [Windows 2022 x64](../data/raw/build/build-windows-2022/msvc.json) | msvc | 6574 | 987 | 452 | 373 | 531 | 121.6 / 120.5 |
| [Windows 2022 x64](../data/raw/build/build-windows-2022/zig.json) | zig | 38090 | 1568 | 759 | 702 | 988 | 110.1 / 110.0 |
| [Windows 2025 x64](../data/raw/build/build-windows-2025/auto.json) | auto | 8684 | 2658 | 1180 | 1137 | 1566 | 103.9 / 104.6 |
| [Windows 2025 x64](../data/raw/build/build-windows-2025/msvc.json) | msvc | 6414 | 1112 | 533 | 455 | 617 | 116.7 / 116.7 |
| [Windows 2025 x64](../data/raw/build/build-windows-2025/zig.json) | zig | 42980 | 1628 | 798 | 707 | 1046 | 114.1 / 112.7 |
| [Windows 11 ARM64](../data/raw/build/build-windows-11-arm/auto.json) | auto | 19396 | 4503 | 806 | 816 | 910 | 99.6 / 94.6 |
| [Windows 11 ARM64](../data/raw/build/build-windows-11-arm/msvc.json) | msvc | 6045 | 1576 | 641 | 468 | 776 | 134.4 / 135.6 |
| [Windows 11 ARM64](../data/raw/build/build-windows-11-arm/zig.json) | zig | 40806 | 2096 | 1006 | 871 | 1098 | 114.5 / 116.7 |

### CMake 还能否进一步压缩重编译时间

[第二项构建对照](../single.py)每组 7 轮。让 CMake 声明一个[单次编译链接目标](../single.cmake)，分别由 `cmake --build` 和直接调用 CMake 生成的 Ninja 规则启动。控制组仍测常规动态库目标和直接编译同库，四条路径的顺序按轮打乱。每轮每条路径写入不同的导出标记，加载后检查 28 个标记，阻止跨目标借用编译结果。早期没有独立标记的试跑不参与统计。

| 宿主 | 请求 | 直接同库 ms | 常规 ms | CMake 单命令 ms | Ninja 单命令 ms | Ninja/直接 % |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu 24.04 x64](../data/raw/single/single-ubuntu-24.04/auto.json) | auto | 965 | 968 | 966 | 967 | 100.4 / 101.1 |
| [Ubuntu 24.04 x64](../data/raw/single/single-ubuntu-24.04/zig.json) | zig | 900 | 933 | 909 | 913 | 101.5 / 101.3 |
| [Ubuntu 24.04 ARM64](../data/raw/single/single-ubuntu-24.04-arm/auto.json) | auto | 951 | 964 | 956 | 950 | 99.7 / 100.3 |
| [Ubuntu 24.04 ARM64](../data/raw/single/single-ubuntu-24.04-arm/zig.json) | zig | 762 | 767 | 759 | 763 | 101.4 / 99.3 |
| [macOS 15 ARM64](../data/raw/single/single-macos-15/auto.json) | auto | 693 | 770 | 754 | 692 | 101.2 / 98.8 |
| [macOS 15 ARM64](../data/raw/single/single-macos-15/zig.json) | zig | 780 | 836 | 740 | 764 | 102.8 / 94.3 |
| [macOS 15 Intel](../data/raw/single/single-macos-15-intel/auto.json) | auto | 764 | 926 | 848 | 767 | 101.8 / 106.1 |
| [macOS 15 Intel](../data/raw/single/single-macos-15-intel/zig.json) | zig | 1352 | 1269 | 1139 | 1115 | 80.2 / 91.2 |
| [Windows 2022 x64](../data/raw/single/single-windows-2022/auto.json) | auto | 1368 | 1425 | 1407 | 1381 | 100.6 / 100.9 |
| [Windows 2022 x64](../data/raw/single/single-windows-2022/msvc.json) | msvc | 464 | 548 | 506 | 481 | 102.2 / 102.5 |
| [Windows 2022 x64](../data/raw/single/single-windows-2022/zig.json) | zig | 1014 | 1089 | 1037 | 1029 | 101.5 / 100.7 |
| [Windows 2025 x64](../data/raw/single/single-windows-2025/auto.json) | auto | 1460 | 1524 | 1503 | 1479 | 101.6 / 101.6 |
| [Windows 2025 x64](../data/raw/single/single-windows-2025/msvc.json) | msvc | 595 | 705 | 640 | 616 | 103.6 / 103.1 |
| [Windows 2025 x64](../data/raw/single/single-windows-2025/zig.json) | zig | 910 | 1000 | 957 | 932 | 102.8 / 102.1 |
| [Windows 11 ARM64](../data/raw/single/single-windows-11-arm/auto.json) | auto | 818 | 798 | 886 | 859 | 105.0 / 105.1 |
| [Windows 11 ARM64](../data/raw/single/single-windows-11-arm/msvc.json) | msvc | 476 | 634 | 550 | 519 | 109.1 / 108.9 |
| [Windows 11 ARM64](../data/raw/single/single-windows-11-arm/zig.json) | zig | 840 | 985 | 929 | 880 | 104.4 / 104.5 |

**建议只在条件明确时启用。** 这次 CMake 仍管理选择与生成，Ninja 直接执行它生成的规则。测试只覆盖固定 ABI、固定优化参数、单个翻译单元和已知编译器。自定义 toolchain、launcher、额外参数及复杂依赖走常规目标，不把未识别的选项静默丢掉。两轮构建的 runner 与编译器版本存在差异，判断此项优化只看同组的四列。

### 空 Zig 缓存

[冷启动对照](../cold.py)每个平台 3 轮，三条路径轮换首尾顺序。每次使用独立且为空的全局和本地 Zig 缓存。系统文件缓存与机器负载不可控。控制项分别直接生成未插桩的纯 C 可执行程序、直接生成等价模型库和由 CMake 配置并构建同库。[独立原始数据](../data/raw/cold/)

| 宿主 | Zig | 直接纯 C 秒 | 直接同库秒 | CMake 同库秒 | CMake/直接同库 % |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Ubuntu 24.04 x64](../data/raw/cold/cold-ubuntu-24.04/cold.json) | 0.15.2 | 3.66 | 3.73 | 4.31 | 116.6 / 112.3 |
| [Ubuntu 24.04 ARM64](../data/raw/cold/cold-ubuntu-24.04-arm/cold.json) | 0.15.2 | 2.00 | 2.01 | 2.59 | 129.9 / 129.6 |
| [macOS 15 ARM64](../data/raw/cold/cold-macos-15/cold.json) | 0.17.1 | 4.23 | 4.60 | 5.76 | 124.8 / 124.8 |
| [macOS 15 Intel](../data/raw/cold/cold-macos-15-intel/cold.json) | 0.17.1 | 4.66 | 5.02 | 6.40 | 139.1 / 132.9 |
| [macOS 26 ARM64](../data/raw/cold/cold-macos-26/cold.json) | 0.17.1 | 5.75 | 5.09 | 6.44 | 113.3 / 120.1 |
| [Windows 2022 x64](../data/raw/cold/cold-windows-2022/cold.json) | 0.15.2 | 57.03 | 54.86 | 57.42 | 104.7 / 104.6 |
| [Windows 2025 x64](../data/raw/cold/cold-windows-2025/cold.json) | 0.15.2 | 41.75 | 38.68 | 40.82 | 105.5 / 104.7 |
| [Windows 11 ARM64](../data/raw/cold/cold-windows-11-arm/cold.json) | 0.15.2 | 39.35 | 38.84 | 41.27 | 106.2 / 108.6 |

普通目标在三种 Windows 环境相对直接同库的两项开销都低于 10%。耗时绝对值依然很高，约 41–57 秒。其余五种环境的相对开销超出了该线。Windows 2025 上直接生成未插桩纯 C 程序本身就要约 41.75 秒。

### 受控的 Zig 首次构建优化

[额外试验](../quick.py)只在 CMake 明确选中了随包 Zig 后启用[固定命令规则](../zig_model.cmake)。保持 `project(... LANGUAGES NONE)`，CMake 已经知道打包的编译器、源文件、目标和完整选项，生成 Ninja 规则即可。不再单独用 `enable_language(C)` 探测一遍这个已知驱动。每项四轮，直接驱动和 CMake 交替先后次序，八次使用独立的空 Zig 缓存。

| 宿主 | 选择 | 直接同库 s | CMake 配置 ms | 含配置总计 s | 总计/直接 % |
| --- | ---: | ---: | ---: | ---: | ---: |
| [macOS 15 ARM64](../data/raw/quick/quick-macos-15/quick.json) | 显式 Zig | 5.15 | 75.9 | 5.04 | 91.5 / 92.7 |
| [macOS 15 Intel](../data/raw/quick/quick-macos-15-intel/quick.json) | 显式 Zig | 9.71 | 138.6 | 8.78 | 107.6 / 98.0 |
| [macOS 26 ARM64](../data/raw/quick/quick-macos-26/quick.json) | 显式 Zig | 5.43 | 116.0 | 5.86 | 102.1 / 102.8 |
| [Ubuntu 24.04 x64](../data/raw/quick/quick-ubuntu-24.04/quick.json) | 显式 Zig | 2.98 | 12.4 | 3.00 | 98.0 / 97.8 |
| [Ubuntu 24.04 ARM64](../data/raw/quick/quick-ubuntu-24.04-arm/quick.json) | 显式 Zig | 2.81 | 12.9 | 2.85 | 101.8 / 102.3 |
| [Windows 11 ARM64](../data/raw/quick/quick-windows-11-arm/quick.json) | 显式 Zig | 35.19 | 165.8 | 37.65 | 107.7 / 106.5 |
| [Windows 2022 x64](../data/raw/quick/quick-windows-2022/quick.json) | 显式 Zig | 24.71 | 40.4 | 24.41 | 100.2 / 100.1 |
| [Windows 2025 x64](../data/raw/quick/quick-windows-2025/quick.json) | 显式 Zig | 29.98 | 57.4 | 29.22 | 98.9 / 97.6 |
| [离线 slim x64](../data/raw/remote/quick.json) | 自动兜底 | 3.82 | 116.6 | 3.90 | 102.0 / 101.1 |

八个宿主环境及离线容器共 9 项，两项开销均不超过直接编译同库的 110%。同一组的 Windows 模型准备仍需约 24–38 秒。它与常规目标试验使用不同 runner，不能把两张表里的绝对秒数相减当成优化收益。

GitHub 上强制选择 Zig，以便在系统已有编译器时也能测空缓存。独立远端的 `python:3.12-slim` 容器断网且没有系统编译器，用 `auto` 验证真正的最后候选。已预装的 Python 工具在带空格路径中。该路径只是一项受限构建对照，未覆盖复杂 SDK、launcher、跨架构或自定义标志。正式实现需核对编译配方及 ABI，条件不满足时在生成规则前选择标准目标。

[普通 Windows 终端](../windows_startup.py)的另一项试验保留 Zig 缓存但每次重建工程。两个版本使用不同 runner，不能把差异全部归因于版本。

| 普通终端 | Zig | 空缓存 s | 新工程 2 s | 新工程 3 s | 同机首次 Clang s |
| --- | ---: | ---: | ---: | ---: | ---: |
| [Windows 2025 x64](../data/raw/windows/startup-windows-2025/startup.json) | 0.15.2 | 48.17 | 1.95 | 1.96 | 11.67 |
| [Windows 11 ARM64](../data/raw/windows/startup-windows-11-arm/startup.json) | 0.15.2 | 43.03 | 2.02 | 2.10 | 8.52 |
| [Windows 2025 x64](../data/raw/newer/startup-windows-2025/startup.json) | 0.17.1 | 72.57 | 2.10 | 2.04 | 9.67 |
| [Windows 11 ARM64](../data/raw/newer/startup-windows-11-arm/startup.json) | 0.17.1 | 78.87 | 2.35 | 3.15 | 11.83 |

显式指定 `-target ...-windows-msvc` 的额外尝试不计入成功的 GNU 目标。旧版 Zig 在本次 CMake 链接命令下拒绝了 `/MANIFEST:EMBED`。不建议把这个选项作为 Windows 的默认加速手段。

### 已知制品的加载耗时

| 宿主环境 | 模型 DLL 加载到首拍 ms | 底层分配、绑定和首拍 μs |
| --- | ---: | ---: |
| [Ubuntu 22.04 x64](../data/raw/hosts/bench-ubuntu-22.04/auto.json) | 0.101 | 2.98 |
| [Ubuntu 24.04 x64](../data/raw/hosts/bench-ubuntu-24.04/auto.json) | 0.088 | 2.09 |
| [Ubuntu 24.04 ARM64](../data/raw/hosts/bench-ubuntu-24.04-arm/auto.json) | 0.124 | 2.89 |
| [macOS 15 ARM64](../data/raw/hosts/bench-macos-15/auto.json) | 0.964 | 2.24 |
| [macOS 15 Intel](../data/raw/hosts/bench-macos-15-intel/auto.json) | 1.479 | 7.94 |
| [macOS 26 ARM64](../data/raw/hosts/bench-macos-26/auto.json) | 1.514 | 2.49 |
| [Windows 2022 x64](../data/raw/hosts/bench-windows-2022/auto.json) | 4.022 | 3.72 |
| [Windows 2025 x64](../data/raw/hosts/bench-windows-2025/auto.json) | 6.175 | 3.52 |
| [Windows 11 ARM64](../data/raw/hosts/bench-windows-11-arm/auto.json) | 4.795 | 2.89 |

从已知模型文件副本 `CDLL` 加载到绑定并执行第一拍，每项 9 次。已加载场景对 1,024 次底层状态分配、复位、绑定和首拍取平均，再取 9 组中位数。没有计算生产缓存索引、指纹校验、磁盘复制或完整高级工厂开销。它能说明复用的价值，不能当作完整缓存命中延迟。

## 4 · 环境、安装和失败边界

### 断网容器

| Python 镜像 | 选中 | 准备 s | 纯 C ns | 批量 ns | 专用绑定 ns | 通用绑定 ns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [3.12 Alpine x64](../data/raw/images/docker-alpine312/auto.json) | Zig | 3.24 | 77.9 | 80.0 | 185.5 | 189.9 |
| [3.12 Alpine ARM64](../data/raw/images/docker-alpine312-arm/auto.json) | Zig | 3.99 | 104.0 | 105.8 | 240.9 | 243.0 |
| [3.12 Bookworm x64](../data/raw/images/docker-full312/auto.json) | GCC | 1.22 | 105.7 | 112.8 | 230.8 | 233.0 |
| [3.12 slim Bookworm x64](../data/raw/images/docker-slim312/auto.json) | Zig | 3.65 | 86.2 | 85.9 | 187.8 | 192.2 |
| [3.12 slim Bookworm ARM64](../data/raw/images/docker-slim312-arm/auto.json) | Zig | 2.53 | 82.0 | 81.6 | 161.9 | 163.9 |
| [3.14 slim Trixie x64](../data/raw/images/docker-slim314/auto.json) | Zig | 3.31 | 79.3 | 78.7 | 159.7 | 166.5 |
| [3.7 slim Bullseye x64](../data/raw/images/docker-slim37/auto.json) | Zig | 3.37 | 77.9 | 79.4 | 210.0 | 209.5 |

[七个镜像的原始数据](../data/raw/images/)和[镜像试验脚本](../.github/workflows/containers.yml)可交叉核对。镜像名和架构见各目录的 `image.txt`。测试阶段根文件系统只读、网络禁用，未映射端口。每项为 7 轮 × 1,048,576 拍，一轮内随机排列各调用方式，不与宿主的 ABBA 数据混合。3.7 slim 的头文件依赖 `crypt.h`，用完整 Bullseye 镜像预制 CPython 模块，再将其只读挂载进 slim。

**额外的端到端安装验证。** [两种架构的 Debian slim](../data/raw/package/)从 PyPI `pyfcstm==0.8.0` 和已下载的 wheelhouse 离线安装。发布者侧只预制通用 CPython 模块。客户端从包内提取 C 模板，重新渲染两个模型并比较文件，验证缺编译器的报错，再离线装 Zig，完成自动选择、编译、加载和完整接口检查。x64 和 ARM64 的准备耗时约为 4.35、3.99 秒。这只验证发布组合，尚无正式 `pyfcstm[compiled]` extra 或绑定 wheel。

Alpine 覆盖原生层，未证明全量 Python 包可通过 pip 安装。[Z3 4.15.4.0 发行物](https://pypi.org/project/z3-solver/4.15.4.0/#files)未提供 Windows ARM64 和 musllinux 对应 wheel。Windows ARM64 额外通过了 [x64 Python 兼容运行](../data/raw/windows/emulated-x64/)。保留默认系统选择，用户有可用 GCC、Clang 或 MSVC 时无需再装 Zig。

### 选择器与负例

- [选择器矩阵](../data/selection.csv)覆盖七个宿主标签、十个普通或开发者终端环境，110 条原生构建请求中 108 条成功。两条拒绝都来自 ARM64 Windows 显式选到 x64 GCC。另逐环境执行 6 次无效选项检查和 1 次模型编译错误检查。
- [Windows ARM64 的 PE 记录](../data/raw/selection/probe-windows-11-arm/default.json)展示了如何在选定系统编译器前识别不匹配架构。三种 Windows 普通终端还在受限 PATH 下自动选用 Zig 成功。runner 仍装有系统 SDK。
- Xcode 的分发程序不能随意改名。外部路径用实际 Clang 和带空格目录测试。GNU 路径另测 Homebrew GCC 15。Windows 移除 LLVM 的搜索路径后，CMake 还需要找到资源编译器，增加同目录 `CMAKE_PROGRAM_PATH` 后通过。
- 旧版 Zig 在 [macOS 15 ARM64](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49743495892/job/153237508238) 和 [Intel](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49743495892) runner 链接 CPython `-bundle` 时崩溃，在 [macOS 26 SDK](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49745436393/job/153243828068) 上还遇到 `_bzero` 等未定义符号。[更新版本的对照](../data/raw/apple/)用 Apple Clang 预制 Python 模块，分别使用 `0.16.0` 和 `0.17.1` 编译模型。两版都通过三种 macOS 配置，运行速度仍以各自实测为准。

### 从 Python 工厂指定外置编译器

[独立的 Linux x64 验证](../external_sdk.py)在含中文和空格的临时目录测试了 4 种配置。绝对路径 GCC 和相对路径 Clang 使用符号链接。工具链文件搭配 launcher、编译与链接选项，验证调用标记。Zig 使用独立复制的二进制及 lib 目录，固定参数为 `cc`。新位置均未加入 PATH。每组先确认实际选中的文件，再混用 `cycle` 和 `bind_step`，运行 64 例 × 128 拍。四次摘要均为 `8211238959441333656`。另传不存在的文件，收到 `FileNotFoundError`，未启用已安装的 Zig。[逐项记录](../data/raw/remote/external-sdk.json)包含各自一次构建的耗时，仅用于功能复现，不计入上述 110 次选择或性能达标数量。

### 安装体积

| Wheel 平台 | Zig | CMake MB | Ninja MB | Zig MB | 基础 MB | 完整 MB | 解包 MiB |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| linux-glibc-x86_64 | 0.15.2 | 27.81 | 0.42 | 93.51 | 28.23 | 121.74 | 395.11 |
| linux-glibc-arm64 | 0.15.2 | 27.17 | 0.16 | 90.54 | 27.32 | 117.86 | 376.92 |
| linux-musl-x86_64 | 0.15.2 | 29.50 | 0.38 | 93.51 | 29.88 | 123.39 | 399.14 |
| linux-musl-arm64 | 0.15.2 | 27.85 | 0.37 | 90.54 | 28.22 | 118.76 | 380.36 |
| windows-x86_64 | 0.15.2 | 36.63 | 0.30 | 94.05 | 36.93 | 130.98 | 414.31 |
| windows-arm64 | 0.15.2 | 35.46 | 0.27 | 89.69 | 35.73 | 125.42 | 393.77 |
| macOS-x86_64 | 0.17.1 | 48.00 | 0.28 | 104.49 | 48.28 | 152.77 | 490.37 |
| macOS-arm64 | 0.17.1 | 48.00 | 0.28 | 100.39 | 48.28 | 148.67 | 480.38 |

按 [CMake](https://pypi.org/project/cmake/3.31.10/)、[Ninja](https://pypi.org/project/ninja/1.11.1.4/) 和 [Zig](https://pypi.org/project/ziglang/0.17.1/) 的[逐文件哈希及大小](../tool-wheels.csv)计算。基础含 CMake 和 Ninja，完整再加 Zig。MB 按 10⁶ 字节，解包 MiB 按 2²⁰ 字节。未计 pyfcstm 本身、原依赖、可选绑定 wheel、文件系统占用和编译缓存。Python 3.7 还需[元数据兼容包](../metadata-py37.txt)。

## 5 · 审计和复现

| 原始数据 | 工作流与提交 | 状态 |
| --- | ---: | ---: |
| [selection](../data/raw/selection/) | [Native toolchain experiments](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49745433900) · [35994b0e](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/35994b0e50d9ac0ab84a7406f645d4d91ba4d487) | success |
| [first](../data/raw/first/) | [Native runtime and binding timings](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49745436393) · [35994b0e](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/35994b0e50d9ac0ab84a7406f645d4d91ba4d487) | failure |
| [hosts](../data/raw/hosts/) | [Native runtime and binding timings](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49747500181) · [fed58b57](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/fed58b5704f679d55277f8487d14028641c57fc0) | success |
| [build](../data/raw/build/) | [Model build timings](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49745433647) · [35994b0e](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/35994b0e50d9ac0ab84a7406f645d4d91ba4d487) | success |
| [single](../data/raw/single/) | [One-command CMake target comparison](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49747575101) · [fed58b57](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/fed58b5704f679d55277f8487d14028641c57fc0) | success |
| [api](../data/raw/api/) | [Common runtime API and native-only factory](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49746318074) · [34e06990](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/34e0699085cc23e165fb9f8cff175313da5b9639) | success |
| [apple](../data/raw/apple/) | [macOS Zig and SDK validation](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49746318588) · [34e06990](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/34e0699085cc23e165fb9f8cff175313da5b9639) | success |
| [images](../data/raw/images/) | [Offline image benchmarks](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49744694054) · [097570fb](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/097570fbb5ce66d935712c1b715158ea0e1c9bc9) | success |
| [windows](../data/raw/windows/) | [Windows deployment probes](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49744693173) · [097570fb](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/097570fbb5ce66d935712c1b715158ea0e1c9bc9) | success |
| [newer](../data/raw/newer/) | [Windows Zig startup with a newer wheel](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49747496842) · [fed58b57](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/fed58b5704f679d55277f8487d14028641c57fc0) | success |
| [package](../data/raw/package/) | [End-to-end PyPI and offline slim environment](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49747496806) · [fed58b57](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/fed58b5704f679d55277f8487d14028641c57fc0) | success |
| [cold](../data/raw/cold/) | [Cold Zig caches and equivalent controls](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49748456743) · [e39193b5](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/e39193b50c1bfb327e5dbe59b7ac205c45a29de4) | success |
| [repeat](../data/raw/repeat/) | [Native runtime and binding timings](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49748940363) · [e39193b5](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/e39193b50c1bfb327e5dbe59b7ac205c45a29de4) | success |
| [quick](../data/raw/quick/) | [Cold single-command Zig model with CMake selection](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/actions/runs/49750388784) · [815aa712](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/815aa712057b604ebb3fbdf1c844444666be8777) | success |

这些工作流均为手工触发。Actions 产物可能按保留期失效，表中链接指向保存在仓库中的原始数据。[汇总索引](../data/runs.json)记录提交与工作流地址。另有 [SSH 长测](../data/raw/remote/)。

在仓库根执行 `python summarize.py` 校验原始文件的 SHA-256、配对哈希、程序差异和构建标记，重建 CSV。运行 `python figures.py` 与 `python report_tables.py` 重建图和本文。实验代码仅用于自有、可信的测试输入。所有数据均为指定 Controller 的实测，不外推到任意模型、旧版 Windows、无 SDK macOS、任意宿主 ABI 或生产环境。
