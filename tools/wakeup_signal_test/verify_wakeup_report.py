import json,re,csv
from pathlib import Path
from playwright.sync_api import sync_playwright
import argparse
parser=argparse.ArgumentParser(description='Verify generated wakeup report data and offline browser interactions')
parser.add_argument('report',type=Path)
root=parser.parse_args().report.resolve()
qa=root/'qa';qa.mkdir(exist_ok=True)
data=json.loads((root/'analysis.json').read_text(encoding='utf-8'))
assert sum(m['valid'] for m in data['modes'])==112083
assert sum(m['success'] for m in data['modes'])==104161
assert sum(r['errors'] for r in data['device_rows'])==9821
assert all(c['rate'] is None for c in data['cells'] if c['mode']==3)
assert len(data['cells'])==16*3*256
for port in data['ports']:
 c=next(c for c in data['cells'] if c['port']==port and c['mode']==2 and c['id']==188)
 assert c['items']==2
 assert all(x['items']==0 for x in data['cells'] if x['port']==port and x['mode']==2 and x['id']>=189)
md=(root/'唤醒测试报告.md').read_text(encoding='utf-8')
missing=[]
for link in re.findall(r'!?\[[^\]]*\]\(([^)]+)\)',md):
 if not (root/link).exists():missing.append(link)
assert not missing,missing
errors=[];requests=[]
with sync_playwright() as p:
 browser=p.chromium.launch(headless=True,executable_path=r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe')
 page=browser.new_page(viewport={'width':1440,'height':1000},device_scale_factor=1)
 page.on('pageerror',lambda error:errors.append(str(error)))
 page.on('request',lambda req:requests.append(req.url))
 page.goto((root/'唤醒测试报告.html').as_uri(),wait_until='load')
 assert page.locator('.cell').count()==256
 assert page.locator('#id-table tr').count()==256
 assert page.locator('#cards').inner_text().find('92.93%')>=0
 page.screenshot(path=str(qa/'01_overview.png'))
 page.locator('#explorer').scroll_into_view_if_needed()
 page.screenshot(path=str(qa/'02_explorer.png'))
 page.select_option('#port','COM399')
 page.select_option('#mode','2')
 page.get_by_role('button',name=re.compile(r'^COM399 模式2 ID188｜')).click()
 assert '完整独立重复 2/10' in page.locator('#detail').inner_text()
 page.select_option('#group','5')
 assert page.locator('#id-table tr').count()==32
 page.select_option('#metric','error_rate')
 page.select_option('#filter','errors')
 assert page.locator('#id-table tr').count()>0
 page.screenshot(path=str(qa/'03_errors_mode2.png'))
 page.select_option('#mode','3');page.select_option('#filter','all');page.select_option('#group','-1')
 assert page.locator('.cell.no-data').count()==256
 assert '未测' in page.locator('#detail').inner_text()
 page.screenshot(path=str(qa/'04_untested_mode3.png'))
 page.select_option('#mode','0')
 assert page.locator('.cell').count()==768
 assert page.locator('#id-table tr').count()==768
 # All embedded chart images loaded and no horizontal page overflow.
 assert page.evaluate('Array.from(document.images).every(i=>i.complete && i.naturalWidth>0)')
 assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth')
 page.set_viewport_size({'width':800,'height':900})
 page.screenshot(path=str(qa/'05_small_screen.png'))
 assert page.evaluate('document.documentElement.scrollWidth<=window.innerWidth')
 assert not errors,errors
 assert not any(url.startswith(('http:','https:')) for url in requests)
 browser.close()
report={'checks':'CSV/data aggregates; all MD links; 16 devices/3 modes/256 IDs; 188 partial; mode3 untested; controls/clicks; charts; offline; responsive','page_errors':errors,'external_requests':[],'screenshots':5,'success':True}
(qa/'verification.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(report,ensure_ascii=False))
