from pathlib import Path
import os, re, shutil
import markdown
from playwright.sync_api import sync_playwright

lab=Path(__file__).resolve().parent
ROOT=lab/"docs"
from report_tables import tables
repo="https://github.com/HansBug/pyfcstm-native-toolchain-lab-20261216"
branch=repo+"/blob/main/"
pages=(ROOT/"summary.md.in").read_text().split("\n%%\n")
chapters=["结论","运行时接口","工具链选择","吞吐实测","状态与回放","复用工程","空缓存对照","安装与交付"]
out=['<!doctype html><html lang="zh-CN"><meta charset="utf-8"><title>pyfcstm · 现场编译仿真实验</title><style>'+(ROOT/'summary.css').read_text()+'</style><body>']
for i,src in enumerate(pages):
    src=re.sub(r"{{table:(\w+)}}",lambda m:tables[m[1]],src)
    content=markdown.markdown(src.strip(),extensions=['tables','fenced_code','sane_lists'])
    content=re.sub(r'href="(?!https?://)([^"]+)"',lambda m:'href="'+branch+m[1].removeprefix("../")+'"',content)
    def graphic(m):
        raw=(lab/"docs/figures"/(m[1]+'.svg')).read_text().strip()
        raw=raw.replace('id="arr"',f'id="marker-{i}"').replace('url(#arr)',f'url(#marker-{i})')
        return '<figure>'+raw+'</figure>'
    content=re.sub(r"<p>{{figure:(\w+)}}</p>",graphic,content)
    assert '{{' not in content
    out.append(f'<section class="page p{i+1}"><header><b>PYFCSTM　/　NATIVE SIMULATION</b><span>{chapters[i]}　·　2026-12-16</span></header><main>'+content+f'</main><footer><a href="{repo}">HansBug　/　pyfcstm-native-toolchain-lab</a><b>0{i+1}　/　08</b></footer></section>')
out.append('</body></html>')
(ROOT/"summary.html").write_text('\n'.join(out),encoding='utf-8')
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.environ.get('LAB_CHROME') or shutil.which('google-chrome'),headless=True,args=['--disable-background-networking','--no-default-browser-check','--no-first-run','--disable-sync'])
    try:
        page=browser.new_page(viewport={"width":1160,"height":1370},offline=True)
        page.goto((ROOT/'summary.html').as_uri())
        page.emulate_media(media="print")
        page.evaluate("document.fonts.ready")
        print("footer clearance / horizontal overflow")
        layout = page.evaluate("""() => [...document.querySelectorAll("section")].map(s=>{
          const body=s.querySelector("main"),r=body.getBoundingClientRect(),footer=s.querySelector("footer").getBoundingClientRect();
          return [s.className,Math.round(footer.top-r.bottom),body.scrollWidth-body.clientWidth,
              [...body.querySelectorAll("pre,table")].filter(x=>x.scrollWidth-x.clientWidth>1 || x.getBoundingClientRect().right>r.right+2).map(q=>q.tagName)]
        })""")
        print(layout)
        if any(row[1] < 5 or row[2] > 2 or row[3] for row in layout):
            raise ValueError("Check font metrics and page layout before exporting")
        page.pdf(path=str(lab/'docs/summary.pdf'),print_background=True,prefer_css_page_size=True,tagged=True,outline=True)
    finally:
        browser.close()
