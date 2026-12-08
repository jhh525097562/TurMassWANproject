"""Validate report accounting, links, offline charts and browser filtering."""
import argparse
from collections import Counter
import csv
import json
from pathlib import Path
import re

from playwright.sync_api import sync_playwright

ap=argparse.ArgumentParser();ap.add_argument("report",type=Path)
ap.add_argument("--browser",type=Path,help="Override browser executable for offline visual validation")
args=ap.parse_args();root=args.report.resolve()
qa=root/"qa";qa.mkdir(exist_ok=True)
data=json.loads((root/"analysis.json").read_text(encoding="utf-8"))
for a in data:
    counts=Counter(r["status"] for r in a["rows"])
    assert all(a["total"][k]==counts[k] for k in ("PASS","WAKE_TIMEOUT","FALSE_WAKE","ERROR"))
    if a.get("source_path"):
        with (Path(a["source_path"])/"terminal_attempts.csv").open(encoding="utf-8-sig",newline="") as f:raw=list(csv.DictReader(f))
        valid=[r for r in raw if r["wireless_awake"] in ("True","False")]
        assert a["single_attempt"]=={"attempts":len(raw),"valid":len(valid),"awake":sum(r["wireless_awake"]=="True" for r in valid),"excluded":len(raw)-len(valid)}
    assert sum(a["total"][k] for k in ("PASS","WAKE_TIMEOUT","FALSE_WAKE","ERROR"))==12288
    assert len(a["rows"])==12288
with (root/"逐终端ID最终结果.csv").open(encoding="utf-8-sig",newline="") as f:assert len(list(csv.DictReader(f)))==36864
non_pass=sum(12288-a["total"]["PASS"] for a in data)
with (root/"非通过项.csv").open(encoding="utf-8-sig",newline="") as f:assert len(list(csv.DictReader(f)))==non_pass
md=(root/"综合唤醒测试报告.md").read_text(encoding="utf-8")
assert all((root/p).exists() for p in re.findall(r'!\[[^\]]*\]\(([^)]+)\)',md))
assert "单次唤醒成功率=" in md
assert "不展示单次或首次成功率" not in md
errors=[];external=[]
with sync_playwright() as p:
    browser=p.chromium.launch(headless=True,executable_path=str(args.browser) if args.browser else r"C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe")
    page=browser.new_page(viewport={"width":1440,"height":1000})
    page.on('pageerror',lambda e:errors.append(str(e)))
    page.on('request',lambda r:external.append(r.url) if r.url.startswith(('http:','https:')) else None)
    page.goto((root/"综合唤醒测试报告.html").as_uri(),wait_until='load')
    assert page.locator('figure img').count()==12
    assert page.evaluate('Array.from(document.images).every(i=>i.complete&&i.naturalWidth>0)')
    assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
    overview=page.locator('table').first.inner_text()
    for expected_text in ('单次唤醒成功率','单次误唤醒率',*[f"{a['single_attempt']['awake']}/{a['single_attempt']['valid']}" for a in data]):
        assert expected_text in overview
    page.screenshot(path=str(qa/'01_overview.png'))
    page.locator('figure').nth(1).scroll_into_view_if_needed()
    page.screenshot(path=str(qa/'02_heatmap.png'))
    page.locator('#explorer').scroll_into_view_if_needed()
    page.select_option('#type','false_wakeup');page.select_option('#status','FALSE_WAKE')
    false_count=next(a["total"]["FALSE_WAKE"] for a in data if a["type"]=="false_wakeup")
    assert f'匹配 {false_count} 条' in page.locator('#count').inner_text()
    assert page.locator('#detail tr').count()==min(64,false_count)
    page.screenshot(path=str(qa/'03_false_wakeup_details.png'))
    page.select_option('#type','group_wakeup');page.select_option('#status','ERROR')
    group_errors=next(a["total"]["ERROR"] for a in data if a["type"]=="group_wakeup")
    assert page.locator('#detail tr').count()==min(64,group_errors)
    page.select_option('#status','');page.select_option('#port','COM358');page.select_option('#mode','3')
    page.fill('#id','37');page.locator('#id').dispatch_event('change')
    assert page.locator('#detail tr').count()==1
    assert page.locator('#detail td').nth(2).inner_text()=='32'
    assert page.locator('#detail td').nth(3).inner_text()=='37'
    page.fill('#id','');page.locator('#id').dispatch_event('change')
    assert '匹配 256 条' in page.locator('#count').inner_text()
    page.click('#next');assert '第 2/4 页' in page.locator('#count').inner_text()
    page.set_viewport_size({"width":800,"height":900});page.locator('#explorer').scroll_into_view_if_needed()
    assert page.evaluate('document.documentElement.scrollWidth<=innerWidth')
    page.screenshot(path=str(qa/'04_mobile_details.png'))
    browser.close()
assert not errors,errors
assert not external,external
result={"success":True,"final_rows":36864,"non_pass_rows":non_pass,"embedded_charts":12,
        "page_errors":errors,"external_requests":external,"screenshots":4,
        "checks":"accounting, CSV, MD image links, offline HTML, filters, group TX/RX mapping, pagination, responsive layout"}
(qa/"verification.json").write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding="utf-8")
print(json.dumps(result,ensure_ascii=False))
