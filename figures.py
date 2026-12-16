"""Render the architecture and measured performance panels from the verified CSV tables."""
from html import escape
from summarize import DATA, ROOT, LABELS, csv_rows

OUT = ROOT / "docs" / "figures"
INK, SOFT, RULE = "#112a43", "#435975", "#d2dfe6"
GRAY, BLUE, TEAL, RUST = "#f2f6f9", "#295dad", "#00776e", "#a54c12"


class Figure:
    def __init__(self, height, tag, title, desc):
        self.body = [f'<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="{height}" viewBox="0 0 1200 {height}" role="img">',
                     f'<title>{escape(title)}</title><desc>{escape(desc)}</desc>',
                     '<style>text{font-family:"Noto Sans CJK SC","Microsoft YaHei","PingFang SC",sans-serif;'
                     'font-variant-numeric:tabular-nums} .code{font-family:"DejaVu Sans Mono",Consolas,monospace}</style>',
                     '<defs><marker id="arr" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="6" markerHeight="6" orient="auto-start-reverse">'
                     '<path d="M0,0 10,5 0,10z" fill="#57728a"/></marker></defs>']
        self.rect(0, 0, 1200, height, "#fff", 0)
        self.rect(0, 0, 10, height, TEAL, 0)
        self.text(39, 39, tag, 17, TEAL, 700)
        self.text(38, 87, title, 34, INK, 730)
        self.text(39, 123, desc, 18, SOFT)

    def text(self, x, y, label, size=19, color=INK, weight=500, anchor="start", mono=False):
        cls = ' class="code"' if mono else ''
        self.body.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" '
                         f'fill="{color}" text-anchor="{anchor}"{cls}>{escape(str(label))}</text>')

    def rect(self, x, y, width, height, color=GRAY, rad=10, stroke="none"):
        self.body.append(f'<rect x="{x}" y="{y}" width="{width}" height="{height}" rx="{rad}" fill="{color}" stroke="{stroke}"/>')

    def dot(self, x, y, r, color):
        self.body.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{color}"/>')

    def line(self, x1, y1, x2, y2, color=RULE, width=2, dashed=False, arrow=False):
        attr = ' stroke-dasharray="4 5"' if dashed else ''
        attr += ' marker-end="url(#arr)"' if arrow else ''
        self.body.append(f'<path d="M{x1},{y1} L{x2},{y2}" stroke="{color}" stroke-width="{width}" fill="none"{attr}/>')

    def save(self, name):
        (OUT / (name + ".svg")).write_text("\n".join(self.body + ["</svg>"]) + "\n", encoding="utf-8")


def architecture():
    f = Figure(790, "01    /    ARCHITECTURE", "一份模型库，多个独立仿真实例",
               "建议的产品架构。实验实现了 Controller 的专用接口、动态加载与多实例，完整制品缓存仍是设计项。")
    panels = [
        (40, 214, "模型与模板", ["FCSTM 源文件", "内置 C 模板 + 私有 ABI"]),
        (302, 250, "CMake 配置", ["指定编译器或系统自动探测", "最后候选为 pip Zig"]),
        (600, 226, "编译与链接", ["Ninja 执行构建", "校验架构及 ABI"]),
        (874, 287, "可复用的本地制品", ["模型库 .so / .dylib / .dll", "只读加载，按内容区分版本"]),
    ]
    for x, w, label, lines in panels:
        f.rect(x, 158, w, 132, "#e9f3f3")
        f.text(x + 16, 194, label, 22, TEAL, 700)
        for i, value in enumerate(lines):
            f.text(x + 16, 233 + i * 30, value, 17)
    for x in [254, 552, 826]:
        f.line(x + 5, 224, x + 42, 224, "#57728a", 3, arrow=True)
    f.line(1017, 291, 1017, 333, "#57728a", 3, arrow=True)
    f.rect(40, 338, 1121, 113, INK)
    f.text(65, 377, "CompiledSimulationFactory.prepare()", 25, "#fff", 650, mono=True)
    f.text(65, 420, "预装通用 CPython 绑定。模型库由工厂持有，每个实例单独分配状态，已绑定的方法持有实例。", 20, "#dbeef0")
    for x, w, name, labels, color, bg in [
        (40, 351, "cycle(...)", ["兼容原调用方式", "事件、输入、CycleResult 和状态查询"], BLUE, "#edf3fc"),
        (425, 350, "bind_step(...)", ["每拍需要 Python 决策", "固定列与事件槽，共享当前实例状态"], TEAL, "#e3f4ef"),
        (809, 352, "run_cases(...)", ["独立随机用例", "C 内重置并推进，按批返回摘要"], RUST, "#fdf1e7")]:
        mid = x + w / 2
        f.line(mid, 452, mid, 489, "#57728a", 3, arrow=True)
        f.rect(x, 495, w, 130, bg)
        f.text(x + 18, 531, name, 22, color, 700, mono=True)
        f.text(x + 18, 570, labels[0], 19, INK, 650)
        f.text(x + 18, 603, labels[1], 16, SOFT)
    f.line(984, 626, 984, 668, "#57728a", 3, True, True)
    f.rect(40, 672, 1121, 83, GRAY)
    f.text(59, 704, "独立回放", 19, BLUE, 700)
    f.text(185, 704, "原 SimulationRuntime 和编译实例遵循相同的单步契约。需要追踪或失败复核时显式回放。", 18)
    f.text(59, 736, "边界", 18, SOFT, 700)
    f.text(185, 736, "显式编译器选择失败、模型失败或不支持的能力会直接报错。模板语义由模板层维护。", 17, SOFT)
    f.save("architecture")


def throughput():
    rows = csv_rows(DATA / "defaults.csv")
    f = Figure(726, "02    /    RUNTIME", "默认工具链的相对吞吐",
               "两轮合计，每个平台 18 组配对。点为累计吞吐百分比，短线为逐组比值的中位数。虚线是参照速度的 100%。")
    metrics = [("step", "逐拍交互", "专用 CPython 绑定", BLUE),
               ("feedback", "连续反馈批处理", "独立纯 C", TEAL),
               ("cases", "随机用例批处理", "独立纯 C", RUST)]
    for i, row in enumerate(rows):
        if i % 2 == 0:
            f.rect(32, 223 + 48*i, 1130, 46, GRAY, 4)
        f.text(44, 253 + 48*i, LABELS[row["system"]], 18, INK, 600)
    for k, (metric, title, ref, color) in enumerate(metrics):
        left = 285 + k*303
        def x(value):
            return left + (value - 88) * 10
        f.text(left, 170, title, 22, color, 700)
        f.text(left, 201, "参照为" + ref, 16, SOFT)
        f.line(x(100), 220, x(100), 657, "#7a8fa1", 1.6, True)
        for i, row in enumerate(rows):
            y = 246 + i*48
            total = float(row[metric+"_total_pct"])
            median = float(row[metric+"_median_pct"])
            f.line(x(90), y, x(108), y, "#cfdae1", 3)
            f.line(x(90), y, x(total), y, color, 3)
            f.dot(x(total), y, 7.5, color)
            f.line(x(median), y-11, x(median), y+11, INK, 2.1)
            f.text(left+268, y+7, f"{total:.1f}%", 19, INK, 650, "end")
        for tick in (90,100,108):
            f.text(x(tick), 682, str(tick)+"%", 15, SOFT, 500, "middle")
    f.text(44, 705, "横轴聚焦 88%–108%。Windows 11 ARM64 使用原生 Python 测绑定层，该平台的完整接口另用 x64 Python 验证。", 15, SOFT)
    f.save("throughput")


def compilation():
    inputs = csv_rows(DATA / "build.csv")
    data = {x["system"]: x for x in inputs if x["group"]=="build" and x["request"]=="auto"}
    rows = [data[k] for k in LABELS if k in data]
    f = Figure(640, "03    /    COMPILE", "第一次准备和换模型的等待时间",
               "系统默认编译器，从预生成的 C 文件开始计时。首次包含探测、配置和构建，后两列为 5 轮换模型的中位数。")
    f.text(44, 178, "平台", 19, SOFT, 650)
    f.text(306, 178, "本任务首次准备", 19, INK, 700)
    f.text(721, 178, "复用 CMake 工程", 19, TEAL, 700)
    f.text(989, 178, "直接编译同库", 19, BLUE, 700)
    for i,row in enumerate(rows):
        y=221 + i*50
        if i%2==0:
            f.rect(32,y-26,1130,44,GRAY,4)
        f.text(43,y+4,LABELS[row["system"]],18,INK,600)
        for left,w,key,color,maxv in [(306,283,"first_total_ms",INK,20500),(721,147,"retained_ms",TEAL,1550),(989,95,"direct_ms",BLUE,1550)]:
            v=float(row[key])
            f.rect(left,y-13,w,17,"#dce6ed",4)
            f.rect(left,y-13,w*v/maxv,17,color,4)
            f.text(left+w+11,y+3,f"{v/1000:.2f} s",16,INK,600)
    f.text(43,588,"每列单独设刻度。Windows ARM64 的默认探测需要先排除 x64 编译器，第二次构建可直接使用已选中的 Clang。",17,SOFT)
    f.text(43,617,"首次准备为单次观测值。磁盘缓存查找、下载、解析、渲染、绑定准备和加载不计入这些耗时。",16,SOFT)
    f.save("compile")


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    architecture()
    throughput()
    compilation()
