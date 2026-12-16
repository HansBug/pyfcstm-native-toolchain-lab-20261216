"""Generate the readable measurement tables in docs from summarize.py output."""
from statistics import median
from summarize import csv_rows, DATA, ROOT, LABELS, read

runs = read(DATA / "runs.json")
runtime = csv_rows(DATA / "runtime.csv")
build = csv_rows(DATA / "build.csv")
api = csv_rows(DATA / "interface.csv")
pooled = csv_rows(DATA / "defaults.csv")
selection = csv_rows(DATA / "selection.csv")
cold = csv_rows(DATA / "cold.csv") if (DATA / "cold.csv").is_file() else []
wheels = csv_rows(DATA / "dependencies.csv")
tables = {}


def text_table(headers, rows):
    makeup = lambda cells: "| " + " | ".join(str(x) for x in cells) + " |"
    return "\n".join([makeup(headers), makeup(["---"] + ["---:"] * (len(headers)-1))]
                     + [makeup(row) for row in rows])


def number(x, digits=1):
    return f"{float(x):.{digits}f}" if x != "" else "—"


def ratio(row, key):
    return f"{number(row[key + '_median_pct'])} / {number(row[key + '_total_pct'])}"


def passes(row, key, threshold, lower=True):
    scores = [float(row[key + "_" + m + "_pct"]) for m in ("median", "total")]
    return min(scores) >= threshold if lower else max(scores) <= threshold


def tally(rows, key, limit=90, lower=True):
    return f"{sum(passes(row, key, limit, lower) for row in rows)}/{len(rows)}"


def rows_for(rows, group):
    return [row for row in rows if row["group"] == group]


def ordered(rows):
    return sorted(rows, key=lambda r: list(LABELS).index(r["system"]))


def label(row):
    return LABELS.get(row["system"], row["system"])


def link(row, name=None):
    return f"[{name or label(row)}](../{row['source']})"


def host_rows(group, default=False):
    return ordered([d for d in runtime if d["group"] == group and (not default or d["request"]=="auto")])


def runtime_tables():
    latest = host_rows("hosts", True)
    tables["pooled"] = text_table(["宿主环境", "工具链", "逐拍 / 专用绑定", "连续批 / 纯 C", "随机批 / 纯 C"],
        [[label(r),r["compiler"],ratio(r,"step"),ratio(r,"feedback"),ratio(r,"cases")] for r in pooled])
    tables["runtime"] = text_table(["环境和原始数据","Python μs","纯 C ns","批处理 ns","专用绑定 ns","通用绑定 ns","随机 C ns","随机批 ns"],
        [[link(r), number(float(r["py_ns"])/1000) if r["py_ns"] else "—"] +
         [number(r[x + "_ns"]) for x in ("pure","batch","binding","reusable","pure_cases","batch_cases")] for r in latest])
    tables["all"] = text_table(["平台","请求","CMake 识别","逐拍 / 绑定","连续批 / C","随机批 / C"],
        [[link(r),r["request"],r["compiler"]+" "+r["version"],ratio(r,"step"),ratio(r,"feedback"),ratio(r,"cases")] for r in host_rows("hosts")])
    rows = []
    for title, sample in [("默认，第一轮",host_rows("first", True)), ("默认，第二轮",latest),
                          ("默认，两轮合并",pooled),("全工具链，第二轮",host_rows("hosts"))]:
        for minimum in (90,95):
            rows.append([title, f"≥ {minimum}%"] + [tally(sample,k,minimum) for k in ("step","feedback","cases")])
    tables["gate"] = text_table(["集合","门槛","逐拍 / 专用绑定","连续批 / 纯 C","随机批 / 纯 C"],rows)
    tables["load"] = text_table(["宿主环境","模型 DLL 加载到首拍 ms","底层分配、绑定和首拍 μs"],
         [[link(d),number(d["load_ms"],3),number(d["instance_us"],2)] for d in latest])
    data = rows_for(runtime,"remote")[0]
    tables["remote"] = text_table(["工作量（每次）","参照 ns/拍","候选 ns/拍","累计相对吞吐"],
        [["1 亿拍，专用扩展 → 通用绑定",number(data["binding_ns"],2),number(data["reusable_ns"],2),number(data["step_total_pct"],2)+"%"],
         ["1 亿拍，纯 C → 批量反馈",number(data["pure_ns"],2),number(data["batch_ns"],2),number(data["feedback_total_pct"],2)+"%"],
         ["100 万例 × 128 拍，纯 C → 随机批",number(data["pure_cases_ns"],2),number(data["batch_cases_ns"],2),number(data["cases_total_pct"],2)+"%"]])
    tiers = rows_for(api,"api")+rows_for(api,"package")
    def actual(row):
        key=row["system"]
        if key.startswith("package-"):
            return "slim 3.12 " + ("ARM64" if key.endswith("-arm") else "x64")
        return LABELS[key[4:]] if key!="api-windows-11-arm" else "Win 11 ARM 上的 x64 Python"
    tables["api"] = text_table(["测试环境","原 cycle μs","编译 cycle μs","cycle 加速","绑定 ns","解析 ms","渲染 ms"],
        [[link(d,actual(d)),number(float(d["cycle_python_ns"])/1e3),number(float(d["cycle_compiled_ns"])/1e3),
          number(d["cycle_gain"])+"×",number(d["bound_ns"]),number(d["parse_ms"]),number(d["render_ms"])] for d in tiers])
    tables["repeat"] = text_table(["轮次","逐拍 / 专用绑定","连续批 / 纯 C","随机批 / 纯 C"],
        [[link(d,tag),ratio(d,"step"),ratio(d,"feedback"),ratio(d,"cases")]
         for group,tag in [("hosts","第二轮"),("repeat","固定条件复跑")]
         for d in rows_for(runtime,group) if d["system"]=="macos-15-intel" and d["request"]=="zig"])


def build_tables():
    normal = ordered(rows_for(build,"build"))
    fast = ordered(rows_for(build,"single"))
    table = []
    for title, sample, key in [("常规工程 / 直接编译动态库",normal,"retained"),
                                ("常规工程 / C 模板可执行程序",normal,"over_pure"),
                                ("复测常规目标 / 直接编译动态库",fast,"model"),
                                ("单命令目标，经 CMake 启动 / 直接编译动态库",fast,"single"),
                                ("单命令目标，经 Ninja 启动 / 直接编译动态库",fast,"generated")]:
        table.append([title,tally(sample,key,110,False),tally(sample,key,105,False)])
    tables["compile_gate"] = text_table(["候选耗时 / 参照耗时","≤ 110%","≤ 105%"],table)
    tables["build"] = text_table(["宿主","请求","首次配置+构建","新工程","复用工程","直接同库","模板可执行","复用/直接 %"],
        [[link(d),d["request"]]+[number(d[k+"_ms"],0) for k in ("first_total","fresh","retained","direct","pure")]+[ratio(d,"retained")] for d in normal])
    tables["single"] = text_table(["宿主","请求","直接同库 ms","常规 ms","CMake 单命令 ms","Ninja 单命令 ms","Ninja/直接 %"],
        [[link(d),d["request"]]+[number(d[k+"_ms"],0) for k in ("direct","model","single","generated")]+[ratio(d,"generated")] for d in fast])
    tables["cold"] = text_table(["宿主","Zig","直接纯 C 秒","直接同库秒","CMake 同库秒","CMake/直接同库 %"],
        [[link(d),d["zig"]]+[number(float(d[k+"_ms"])/1e3,2) for k in ("plain","shared","cmake")]+[ratio(d,"over_shared")] for d in ordered(cold)])
    extra = csv_rows(DATA / "quick.csv") if (DATA / "quick.csv").exists() else []
    tables["quick"] = text_table(["宿主","选择","直接同库 s","CMake 配置 ms","含配置总计 s","总计/直接 %"],
        [[link(d, "离线 slim x64" if d["system"]=="remote-slim" else label(d)),
          "自动兜底" if d["selection"]=="pip-zig-fallback" else "显式 Zig",
          number(float(d["direct_ms"])/1000,2),number(d["config_ms"],1),
          number(float(d["cmake_ms"])/1000,2),ratio(d,"over_direct")] for d in extra])
    starts = []
    for group,version in [("windows","0.15.2"),("newer","0.17.1")]:
        for key in ("windows-2025","windows-11-arm"):
            s={row["request"]:row for row in rows_for(selection,group) if row["system"]=="startup-"+key}
            if not s:
                continue
            def total(key):
                return number((float(s[key]["configure_ms"])+float(s[key]["build_ms"]))/1000,2)
            starts.append([link(s["zig-gnu-0"], LABELS[key]),version]+[total("zig-gnu-"+str(i)) for i in range(3)]+[total("llvm-0")])
    tables["starts"] = text_table(["普通终端","Zig","空缓存 s","新工程 2 s","新工程 3 s","同机首次 Clang s"],starts)


def platform_tables():
    docker_names={"docker-slim37":"3.7 slim Bullseye x64","docker-full312":"3.12 Bookworm x64",
                  "docker-slim312":"3.12 slim Bookworm x64","docker-slim312-arm":"3.12 slim Bookworm ARM64",
                  "docker-slim314":"3.14 slim Trixie x64","docker-alpine312":"3.12 Alpine x64",
                  "docker-alpine312-arm":"3.12 Alpine ARM64"}
    tables["images"]=text_table(["Python 镜像","选中","准备 s","纯 C ns","批量 ns","专用绑定 ns","通用绑定 ns"],
        [[link(r,docker_names[r["system"]]),"GCC" if r["decision"]=="system-auto" else "Zig",number(float(r["setup_ms"])/1000,2)] +
         [number(r[k+"_ns"]) for k in ("pure","batch","binding","reusable")] for r in rows_for(runtime,"images")])
    tables["wheels"]=text_table(["Wheel 平台","Zig","CMake MB","Ninja MB","Zig MB","基础 MB","完整 MB","解包 MiB"],
        [[r["platform"],r["version"]]+[number(r[k],2) for k in ("cmake_MB","ninja_MB","ziglang_MB","native_MB","compiled_MB","extracted_MiB")] for r in wheels])
    tables["sources"] = text_table(["原始数据","工作流与提交","状态"],
        [[f"[{name}](../data/raw/{name}/)",f"[{d['name']}]({d['html_url']}) · [{d['head_sha'][:8]}](https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216/tree/{d['head_sha']})",d["conclusion"]] for name,d in runs.items()])


runtime_tables()
build_tables()
platform_tables()

if __name__ == "__main__":
    content = (ROOT / "docs" / "measurements.md.in").read_text(encoding="utf-8")
    for name, table in tables.items():
        content = content.replace("{{" + name + "}}", table)
    if "{{" in content:
        raise ValueError("Unfilled measurement table")
    (ROOT / "docs" / "measurements.md").write_text(content, encoding="utf-8")
