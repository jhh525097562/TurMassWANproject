"""Generate the three-campaign report using final, up-to-three-attempt verdicts only."""
import argparse
import base64
from collections import Counter, defaultdict
import csv
from datetime import datetime, timezone, timedelta
import hashlib
import html
import json
from pathlib import Path
import re
import shutil

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.colors import ListedColormap
import numpy as np

from multi_terminal import summarize_attempts, receiver_config, expected_wakeup

plt.rcParams.update({"font.sans-serif":["Microsoft YaHei","SimHei","DejaVu Sans"],
                     "axes.unicode_minus":False,"savefig.dpi":160,"font.size":10})
NAMES={"matching":"同配置唤醒","false_wakeup":"误唤醒","group_wakeup":"组内全唤醒"}
COLORS={"PASS":"#17816b","WAKE_TIMEOUT":"#e4a63e","FALSE_WAKE":"#c4454c","ERROR":"#747d91"}
ANTENNAS={"four":"四天线","single":"固定单天线","random4":"随机四天线"}
SWITCH = re.compile(
    r"SWITCH s0=(\d+) prev_mask=0x([\dA-Fa-f]+) active_mask=0x([\dA-Fa-f]+) "
    r"count=(\d+) ret=(-?\d+) handler_us=(\d+)"
)

def pct(n,d):return f"{n/d*100:.2f}%" if d else "—"

def write_csv(path, rows):
    with path.open("w",encoding="utf-8-sig",newline="") as f:
        w=csv.DictWriter(f,list(rows[0]));w.writeheader();w.writerows(rows)

def stats(rows):
    c=Counter(r["status"] for r in rows)
    return {"items":len(rows),**{s:c[s] for s in COLORS},
            "passed_with_errors":sum(r["status"]=="PASS" and r["error_attempts"]>0 for r in rows),
            "items_with_errors":sum(r["error_attempts"]>0 for r in rows)}

def analyze(source):
    config=json.loads((source/"config.json").read_text(encoding="utf-8-sig"))
    summary=json.loads((source/"summary.json").read_text(encoding="utf-8-sig"))
    cases=[json.loads(l) for l in (source/"results.jsonl").read_text(encoding="utf-8").splitlines()]
    ports=json.loads((source/"terminal_inventory.json").read_text())
    kind=config["test_type"]; keys=set(); rows=[]; errors=Counter(); messages=Counter(); events=[]
    single={"attempts":0,"valid":0,"awake":0,"excluded":0}
    for c in cases:
        assert c["case"] not in keys;keys.add(c["case"])
        assert len(c["terminals"])==len(ports)==16
        assert 1<=len(c["attempts"])<=3
        if kind=="false_wakeup":assert len(c["attempts"])==3
        _,target=receiver_config(config,c)
        for t in c["terminals"]:
            hist=[r for a in c["attempts"] for r in a["terminals"] if r["port"]==t["port"]]
            rebuilt=summarize_attempts(hist,kind=="false_wakeup")
            assert rebuilt["status"]==t["status"],(c["case"],t["port"])
            assert len(hist)==len(c["attempts"])==t["attempt_count"]
            assert all(r["receiver_id"]==target["id"] and r["receiver_mode"]==c["mode"] and
                       r["receiver_frequency_hz"]==config["frequency_hz"] for r in hist)
            assert bool(kind!="false_wakeup")==expected_wakeup(c["id"],target["id"])
            for a,r in zip(c["attempts"],hist):
                single["attempts"]+=1
                if isinstance(r.get("wireless_awake"),bool):
                    single["valid"]+=1
                    single["awake"]+=int(r["wireless_awake"])
                else:
                    single["excluded"]+=1
                if r["status"]=="ERROR":errors[r.get("error_phase","unknown")]+=1;messages[r.get("error","")]+=1
                if kind=="false_wakeup" and r.get("wireless_awake"):
                    start=r["deadline"]-(config["timer_wakeup_ms"]-config["timer_guard_ms"])/1000
                    events.append({"case":c["case"],"port":t["port"],"mode":c["mode"],"tx_id":c["id"],
                                   "rx_id":t["receiver_id"],"attempt":a["attempt"],
                                   "response_after_tx_s":r["query_latency_s"],"sleep_start":start})
            rows.append({"type":kind,"case":c["case"],"port":t["port"],"mode":c["mode"],
                         "tx_id":c["id"],"rx_id":t["receiver_id"],"status":t["status"],
                         "attempt_count":len(hist),"error_attempts":rebuilt["error_attempts"],
                         "error_phases":";".join(rebuilt["error_phases"]),
                         "passed_with_errors":rebuilt["passed_with_errors"]})
    assert len(cases)==summary["planned"]==summary["recorded"]==768 and not summary["stopped"]
    assert len(rows)==12288 and len(set((r["port"],r["mode"],r["rx_id"] if kind=="group_wakeup" else r["tx_id"]) for r in rows))==12288
    assert Counter(c["status"] for c in cases)==Counter({s:n for s,n in summary["counts"].items() if n})
    with (source/"terminal_results.csv").open(encoding="utf-8-sig",newline="") as f:
        exported=list(csv.DictReader(f))
    assert {(r["case"],r["port"],r["status"]) for r in exported}=={(r["case"],r["port"],r["status"]) for r in rows}
    metadata={};stops=[];journal_counts=Counter(); first=None;last=None;configured={};case_windows=[]
    switch_masks = Counter()
    switch_count = switch_issues = switch_max_us = 0
    switch_examples = []
    for path in source.glob("journal_*.jsonl"):
        with path.open(encoding="utf-8") as f:
            for line in f:
                r=json.loads(line);k=r["kind"];journal_counts[k]+=1
                if first is None:first=r["utc"]
                last=r["utc"]
                if k in ("binary_uploaded","calibration_copied","ssh_start","ssh_exit"):metadata[k]=r
                if k=="tx_configured":configured[r["case"],r["attempt"]]=r["time_ms"]/1000
                if k=="tx_stopped":stops.append(r["elapsed_us"]/1e6)
                if k=="ssh_output" and "SWITCH s0=" in r["text"]:
                    for match in SWITCH.finditer(r["text"]):
                        slot, previous, active, count, ret, elapsed = match.groups()
                        mask = int(active, 16)
                        switch_masks[f"0x{mask:02X}"] += 1
                        switch_count += 1
                        switch_issues += int(
                            int(slot) % 16 != 0 or int(previous, 16) == mask
                            or int(count) != 4 or bin(mask).count("1") != 4 or int(ret) != 0
                        )
                        switch_max_us = max(switch_max_us, int(elapsed))
                        if len(switch_examples) < 3:
                            switch_examples.append(match.group())
                if k=="terminal_observation" and "deadline" in r:
                    start=configured.get((r["case"],r["attempt"]))
                    if start is not None:case_windows.append(r["deadline"]-start)
    assert sum(len(c["attempts"]) for c in cases)==journal_counts["attempt_result"]
    assert journal_counts["terminal_attempt_result"]==sum(len(c["attempts"])*16 for c in cases)
    hashes={name:hashlib.sha256((source/name).read_bytes()).hexdigest() for name in
            ("config.json","summary.json","results.jsonl","terminal_results.csv","terminal_attempts.csv")}
    return {"source":source.name,"source_path":str(source),"type":kind,"config":config,"ports":ports,"total":stats(rows),
            "rows":rows,"single_attempt":single,"case_counts":summary["counts"],"error_phases":dict(errors),"error_messages":dict(messages),
            "false_events":events,"first":first,"last":last,"metadata":metadata,"hashes":hashes,
            "tx_elapsed_s":[min(stops),max(stops)],"radio_window_s":[min(case_windows),max(case_windows)],
            "antenna_switches":{"count":switch_count,"issues":switch_issues,"masks":dict(switch_masks),
                                "max_handler_us":switch_max_us,"examples":switch_examples},
            "shared_attempts":sum(len(c["attempts"]) for c in cases),
            "same_attempt_all_pass_cases":sum(c["same_attempt_all_pass"] for c in cases)}

class Document:
    def __init__(self):self.md=[];self.ht=[]
    def heading(self,text,level=2):self.md.append("#"*level+" "+text);self.ht.append(f"<h{level}>{html.escape(text)}</h{level}>")
    def paragraph(self,text):self.md.append(text);self.ht.append("<p>"+html.escape(text)+"</p>")
    def table(self,heads,rows):
        self.md.append("|"+"|".join(heads)+"|\n|"+"|".join("---" for _ in heads)+"|\n"+"\n".join("|"+"|".join(map(str,r))+"|" for r in rows))
        self.ht.append('<div class="scroll"><table><thead><tr>'+''.join('<th>'+html.escape(h)+'</th>' for h in heads)+"</tr></thead><tbody>"+''.join('<tr>'+''.join('<td>'+html.escape(str(v))+'</td>' for v in r)+'</tr>' for r in rows)+"</tbody></table></div>")
    def image(self,path,title):
        self.md.append(f"![{title}]({path})")
        data=base64.b64encode((self.output/path).read_bytes()).decode()
        self.ht.append(f'<figure><img alt="{html.escape(title)}" src="data:image/png;base64,{data}"><figcaption>{html.escape(title)}</figcaption></figure>')

def main():
    ap=argparse.ArgumentParser();ap.add_argument("sources",nargs=3,type=Path);ap.add_argument("--output",required=True,type=Path)
    ap.add_argument("--antenna",choices=ANTENNAS,default="four")
    ap.add_argument("--report-date",default="2026-12-03")
    args=ap.parse_args();out=args.output.resolve();out.mkdir(parents=True,exist_ok=True);(out/"images").mkdir(exist_ok=True)
    data=sorted([analyze(p.resolve()) for p in args.sources],key=lambda d:list(NAMES).index(d["type"]))
    assert {d["type"] for d in data}==set(NAMES)
    assert all(d["ports"]==data[0]["ports"] for d in data)
    mixed_audit=None
    parents={p.resolve().parent for p in args.sources}
    if len(parents)==1:
        parent=next(iter(parents))
        if (parent/"config.json").exists() and json.loads((parent/"config.json").read_text(encoding="utf-8"))["test_type"]=="mixed":
            mixed=json.loads((parent/"summary.json").read_text(encoding="utf-8"))
            assert mixed["planned"]==mixed["recorded"]==2304 and not mixed["stopped"]
            assert all(mixed["stages"][a["type"]]["completed"] and
                       mixed["stages"][a["type"]]["summary"]["counts"]==a["case_counts"] for a in data)
            mixed_audit={"source":str(parent),"planned":2304,"recorded":2304,"stopped":False,
                         "stage_order":list(mixed["stages"]),
                         "root_summary_sha256":hashlib.sha256((parent/"summary.json").read_bytes()).hexdigest()}
    d=Document();d.output=out
    antenna_title=ANTENNAS[args.antenna]
    d.heading(antenna_title+"BCN发送：16终端唤醒综合测试报告",1)
    d.paragraph(f"报告日期：{args.report_date}。合并同配置唤醒、误唤醒与组内全唤醒三个完整阶段；以每个终端最多三次尝试的最终汇总为主，总体表补充全部有效尝试的单次唤醒成功率及单次误唤醒率。")
    d.heading("1. 主要结果与结论")
    overview=[]
    for a in data:
        t=a["total"];bad="FALSE_WAKE" if a["type"]=="false_wakeup" else "WAKE_TIMEOUT"
        s=a["single_attempt"]
        rate=f"{pct(s['awake'],s['valid'])}（{s['awake']}/{s['valid']}）"
        overview.append([NAMES[a["type"]],t["items"],t["PASS"],t[bad],t["ERROR"],pct(t["PASS"],t["items"]),pct(t["FALSE_WAKE"],t["items"]) if a["type"]=="false_wakeup" else "—",
                         rate if a["type"]!="false_wakeup" else "—",rate if a["type"]=="false_wakeup" else "—"])
    d.table(["测试类型","终端项总数","最终通过","未唤醒/误唤醒","最终异常","三次汇总通过率","三次内误唤醒项比例","单次唤醒成功率","单次误唤醒率"],overview)
    d.paragraph("同配置与组唤醒的分母均为12288个终端项（16台×3模式×256个ID），异常项保留在分母中；两种测试分别评价，不合并成一个跨类型成功率。误唤醒通过表示三次观测均未检测到误唤醒；有缺失观测则保留ERROR，不计为通过。")
    d.paragraph("单次唤醒成功率=全部有效尝试中确认唤醒次数/有效尝试次数，包含重试，不是首次尝试通过率；单次误唤醒率=全部有效尝试中提前响应次数/有效尝试次数。未获得有效观测的配置/休眠等流程异常排除在这两个单次指标的分母之外。三次汇总指标仍保留异常项，两类指标分母不同，不能直接作独立重复概率比较；软件时序、重试选择及实际发送窗口会影响单次指标。")
    d.paragraph("单次指标排除的无效尝试："+"；".join(f"{NAMES[a['type']]} {a['single_attempt']['excluded']}次（总尝试{a['single_attempt']['attempts']}次）" for a in data)+"。")
    false=next(a for a in data if a["type"]=="false_wakeup")
    false_cases=len({r["case"] for r in false["rows"] if r["status"]=="FALSE_WAKE"})
    d.paragraph(f"误唤醒共{false['total']['FALSE_WAKE']}个终端项出现过提前响应，涉及{false_cases}个网关模式/ID项，需按明细复测。各模式的正向通过率和未唤醒/异常分布分别在后文列出，不将未完成有效观测的异常解释为空口接收失败。")
    d.heading("2. 测试环境、条件及数据来源")
    d.table(["项目","说明"],[["网关位置","未来科技城A19栋楼顶"],["终端位置","F1栋12楼小会议室"],["网关固件/天线",f"按测试方说明：{antenna_title}发送BCN；不依据日志推断辐射功率或相位"],["终端","16台，使用吸盘天线，以COM端口标识"],["唤醒频率/模式","492.3 MHz；唤醒模式1、2、3"],["网关启动参数","Test8710RFTxTone 6 492300000 46；6是启动速率参数，46是TX增益配置码"],["请求发射/接收时长","3000 ms / 500 ms（三阶段一致）"],["定时周期/保护区","5000 ms / 200 ms；定时恢复不记为无线唤醒"],["恢复裕量/稳定确认","1000 ms / 500 ms；最小无线窗口2000 ms"],["独立重复与尝试","独立重复1次；正向测试最多3次，误唤醒固定3次"],["未记录条件","建筑间距离、视距/遮挡细节、天线型号/增益、实测发射功率、RSSI、天气与固件版本号未提供"]])
    if args.antenna=="single":
        d.paragraph("固定单天线为本批测试方明确提供的固件条件。现场位置及吸盘天线条件沿用此前确认的同一环境；本批文件没有单独的摆位照片或现场变更记录。具体发射天线的物理端口编号未提供，不依据当前已修改的Driver源码倒推本批历史固件行为。")
    if args.antenna=="random4":
        d.paragraph("位置和吸盘天线条件引用此前报告的场地记录。本批现场摆位、距离及各路射频功率缺少独立记录。软件日志显示初始掩码为0x55，对应物理天线1、3、5、7。随后每16次S0中断重新选择四根天线，供下一个BCN发送。")
    beijing=timezone(timedelta(hours=8))
    d.table(["批次","类型","起止时间（北京时间）","共享尝试数","完整性"],[[a["source"],NAMES[a["type"]],datetime.fromisoformat(a["first"]).astimezone(beijing).strftime("%m-%d %H:%M:%S")+" ～ "+datetime.fromisoformat(a["last"]).astimezone(beijing).strftime("%m-%d %H:%M:%S"),a["shared_attempts"],"768/768，正常结束"] for a in data])
    d.paragraph("源目录："+"；".join(a["source_path"] for a in data)+"。")
    d.table(["阶段","本地所选程序"],[[NAMES[a["type"]],a["config"]["local_bin"]] for a in data])
    d.paragraph("上传后统一使用远端文件名Test8710RFTxTone；该名称不能用于区分固件内容，上传SHA256见文末。本报告按原始数据进行只读分析，未连接设备、未重新发射。")
    d.paragraph("端口集合："+", ".join(data[0]["ports"])+"。同一端口跨批次视作同一测试设备；没有设备唯一序列号证据，物理身份对应由测试方保证。")
    d.heading("3. 测试方案与统计口径")
    d.paragraph("流程：自动识别串口候选→逐端确认AT可用→并行配置WORKMODE/WAKEUPCFG→确认休眠与两次无查询响应→网关共享发射、逐端并行查询→在定时保护边界前出现新的+FREQ及AT_OK才认定提前唤醒→停发→等待定时恢复及稳定确认→必要时重试。网关进程跨ID复用，通过u输入新配置。")
    d.paragraph("终端指令：AT+WORKMODE=21；AT+WAKEUPCFG=8,5000;9,<接收ID>,500,492300000,<模式>；AT+FREQ?；AT+ENTERSLEEP。各终端独立记录休眠起点，查询必须在其休眠起点+4800 ms之前完成。")
    d.table(["类型","配置关系","三次最终判定"],[["同配置唤醒","网关与所有终端同ID、同模式、同频率；ID0～255","某端至少一次有效PASS则该终端项通过；无PASS且有ERROR则异常；全无PASS且无ERROR则未唤醒"],["误唤醒","同频同模式；接收ID=(发送ID+1)%256，组首广播命中时自动跳到下一组","任一次提前响应则FALSE_WAKE；否则有ERROR则异常；三次均有效且无提前响应才通过"],["组内全唤醒","网关固定组首0/32/…/224，所有终端逐项遍历该组32个接收ID","每个接收ID最多三次，采用与同配置相同的正向判据"]])
    d.paragraph("组首ID可唤醒本组32个ID；误唤醒配置示例TX0→RX33、TX1→RX2、TX31→RX32、TX32→RX65、TX255→RX0，均避开预期唤醒关系。误唤醒只覆盖这种ID偏移组合，没有覆盖所有不匹配ID对或异频/异模式隔离。")
    d.paragraph("正向通过率=最终PASS终端项数/全部终端项数；三次内误唤醒项比例=最终FALSE_WAKE终端项数/全部终端项数；异常占比另列，未剔除。单个终端每个模式每个ID只形成一个最终样本，ID格内结果为0/1，不能解释为经过大量独立重复估计的概率。")
    d.paragraph("网关整项通过要求16端各自三次内通过，不要求在同一次发射中全部成功；组内全唤醒也是所有终端同步切换到同一个待测ID逐项遍历，不等同于32种不同接收ID终端同时休眠的一次广播验证。")
    device_csv=[];id_csv=[];all_rows=[]
    for idx,a in enumerate(data,4):
        kind=a["type"];name=NAMES[kind];rows=a["rows"];t=a["total"];bad="FALSE_WAKE" if kind=="false_wakeup" else "WAKE_TIMEOUT"
        d.heading(f"{idx}. {name}结果")
        d.paragraph(f"最终通过{t['PASS']}/{t['items']}（{pct(t['PASS'],t['items'])}），{('误唤醒' if kind=='false_wakeup' else '未唤醒')}{t[bad]}项，异常{t['ERROR']}项；其中通过但曾有流程异常{t['passed_with_errors']}项。")
        affected=Counter(r["port"] for r in rows if r["status"]!="PASS")
        d.paragraph("非通过结果较多的设备："+"、".join(f"{port} {count}项" for port,count in affected.most_common(4))+"（合计未唤醒/误唤醒及最终异常，详见下表）。")
        mode_rows=[]
        for m in (1,2,3):
            s=stats([r for r in rows if r["mode"]==m]);mode_rows.append([m,s["items"],s["PASS"],s[bad],s["ERROR"],pct(s["PASS"],s["items"]),pct(s["FALSE_WAKE"],s["items"]) if kind=="false_wakeup" else "—"])
        d.table(["模式","终端项","通过","未唤醒/误唤醒","异常","三次汇总通过率","三次内误唤醒项比例"],mode_rows)
        fig,ax=plt.subplots(figsize=(10,3.4));bottom=np.zeros(3)
        for status,color in COLORS.items():
            values=np.array([sum(r["mode"]==m and r["status"]==status for r in rows) for m in (1,2,3)])
            ax.bar([1,2,3],values,bottom=bottom,label=status,color=color);bottom+=values
        ax.set(xticks=[1,2,3],xticklabels=["模式1","模式2","模式3"],ylabel="最终终端项数",title=name+"：三次汇总状态（每模式4096项）")
        ax.legend(loc="upper left",bbox_to_anchor=(1,1));fig.tight_layout();fig.savefig(out/"images"/f"{kind}_modes.png");plt.close(fig)
        d.image(f"images/{kind}_modes.png",name+"模式汇总")
        heads=["设备"]+[f"模式{m}通过率" for m in (1,2,3)]+["总体通过率","未唤醒/误唤醒","异常","通过曾异常"]
        table=[]
        for port in a["ports"]:
            group=[r for r in rows if r["port"]==port];s=stats(group);rates=[]
            for m in (1,2,3):
                sub=stats([r for r in group if r["mode"]==m]);rates.append(pct(sub["PASS"],sub["items"]))
                device_csv.append({"类型":name,"设备":port,"模式":m,**sub,"三次汇总通过率":pct(sub["PASS"],sub["items"]),"三次内误唤醒项比例":pct(sub["FALSE_WAKE"],sub["items"]) if kind=="false_wakeup" else ""})
            table.append([port,*rates,pct(s["PASS"],s["items"]),s[bad],s["ERROR"],s["passed_with_errors"]])
        d.table(heads,table)
        lookup={(r["port"],r["mode"],r["rx_id"] if kind=="group_wakeup" else r["tx_id"]):r for r in rows}
        for m in (1,2,3):
            fig,ax=plt.subplots(figsize=(17,4.9))
            matrix=np.array([[list(COLORS).index(lookup[port,m,wid]["status"]) for wid in range(256)] for port in a["ports"]])
            image=ax.imshow(matrix,aspect="auto",interpolation="nearest",cmap=ListedColormap(list(COLORS.values())),vmin=-.5,vmax=3.5)
            ax.set(yticks=range(16),yticklabels=a["ports"],xticks=list(range(0,256,16)),xlabel="接收ID" if kind=="group_wakeup" else "网关发送ID",title=f"{name} 模式{m}：设备×ID三次最终结果")
            for x in np.arange(31.5,255,32):ax.axvline(x,color="white",linewidth=1)
            fig.colorbar(image,ax=ax,ticks=range(4),pad=.01).ax.set_yticklabels(list(COLORS))
            fig.tight_layout();fig.savefig(out/"images"/f"{kind}_m{m}_ids.png");plt.close(fig)
            d.image(f"images/{kind}_m{m}_ids.png",f"{name}模式{m}逐设备逐ID结果；绿通过、黄未唤醒、红误唤醒、灰异常")
        d.paragraph("完整逐设备/模式/ID结果可在HTML末尾筛选器查看，并保存在逐终端ID最终结果.csv。下表汇总所有非全通过ID，分母每ID为16台；组唤醒ID列指接收ID。")
        flagged=[]
        for m in (1,2,3):
            for wid in range(256):
                sub=[lookup[port,m,wid] for port in a["ports"]];s=stats(sub)
                id_csv.append({"类型":name,"模式":m,"ID":wid,**s,"三次汇总通过率":pct(s["PASS"],16)})
                if s["PASS"]!=16:
                    flagged.append([m,wid,s["PASS"],s[bad],s["ERROR"],pct(s["PASS"],16),",".join(f"{r['port']}:{r['status']}" for r in sub if r["status"]!="PASS")])
        d.table(["模式","ID","通过","未唤醒/误唤醒","异常","通过率","非通过设备"],flagged)
        d.heading(name+"：各组汇总",3)
        d.table(["组/ID范围","模式1通过率","模式2通过率","模式3通过率","未唤醒/误唤醒","异常"],[[f"{g+1} / {g*32}～{g*32+31}",*[pct(sum(r["status"]=="PASS" for r in rows if r["mode"]==m and r["tx_id"]//32==g),512) for m in (1,2,3)],sum(r["status"]==bad for r in rows if r["tx_id"]//32==g),sum(r["status"]=="ERROR" for r in rows if r["tx_id"]//32==g)] for g in range(8)])
        all_rows+=rows
    d.heading("7. 异常、时序与证据边界")
    if args.antenna=="random4":
        d.table(["阶段","可解析的切换记录","不同选中掩码","切换记录异常","最长处理时间（µs）"],
                [[NAMES[a["type"]], s["count"],len(s["masks"]),s["issues"],s["max_handler_us"]]
                 for a in data for s in [a["antenna_switches"]]])
        d.paragraph("切换日志逐条检查S0序号为16的倍数、相邻掩码不同、选中四根且返回码为0。掩码和处理时间是驱动记录，空口发射功率与覆盖仍需仪器测量。")
        for a in data:
            samples = a["antenna_switches"]["examples"][:2]
            if samples:
                d.paragraph(NAMES[a["type"]]+"的前两条切换记录为 "+"。".join(samples)+"。")
    d.table(["类型","休眠阶段异常次数","配置阶段异常次数","窗口不足异常次数","最终异常终端项","通过但曾异常终端项","网关整项通过"],[[NAMES[a["type"]],a["error_phases"].get("enter_sleep",0),a["error_phases"].get("awake_configuration",0),a["error_phases"].get("radio_margin",0),a["total"]["ERROR"],a["total"]["passed_with_errors"],f"{a['case_counts']['PASS']}/768"] for a in data])
    d.paragraph("异常尝试次数用于诊断，未获得有效观测的尝试不计入总体表的单次指标分母。配置应答超时、休眠确认失败和无线窗口不足不能当作已完成有效空口观测的未唤醒。已有成功的正向终端项仍计通过，且保留异常标志；没有成功且含异常的项保留无法判定，不能归因于RF。")
    d.paragraph("radio_margin表示剩余有效无线窗口低于最小2000 ms要求，该次不具备完整判定条件，按ERROR保留；其根因可能涉及主机/串口/SSH控制延迟，需要逐事件时序定位。不能仅按总次数认定终端RF接收失败或软件唯一故障点。")
    for a in data:
        d.heading(NAMES[a["type"]]+"异常原因记录",3)
        d.table(["原始异常信息","次数"],[[k,v] for k,v in a["error_messages"].items()])
    d.table(["类型","Driver停发elapsed范围(s)","配置成功时剩余保护窗口范围(s)","发射进程退出码"],[[NAMES[a["type"]],"～".join(f"{v:.3f}" for v in a["tx_elapsed_s"]),"～".join(f"{v:.3f}" for v in a["radio_window_s"]),a["metadata"].get("ssh_exit",{}).get("code","详见原日志")] for a in data])
    d.paragraph("上述时长来自程序日志，不是射频仪器测量。即使请求3000 ms，保护截止可能使个别发射提前停止，不能将全部尝试描述为严格等长空口暴露。误唤醒依据保护区前的新AT响应判定，缺少固件唤醒原因字段，尚不能排除终端自主提前恢复等原因；应保留事件并复测，不能直接归为物理误唤醒根因。")
    false=next(a for a in data if a["type"]=="false_wakeup")
    d.paragraph(f"误唤醒共有{len(false['false_events'])}条提前响应证据，归并为{false['total']['FALSE_WAKE']}个终端最终项；同一最终项重复发生仍只算一项。详细事件见误唤醒事件证据.csv；总体表的单次误唤醒率按提前响应事件数/全部有效尝试数计算，三次内误唤醒项比例按去重终端最终项计算。")
    d.heading("8. 结论与后续验证")
    matching=next(a for a in data if a["type"]=="matching")
    group=next(a for a in data if a["type"]=="group_wakeup")
    d.paragraph(f"本环境下，{antenna_title}同配置三次汇总通过率{pct(matching['total']['PASS'],12288)}，组内全唤醒{pct(group['total']['PASS'],12288)}；误唤醒三次内发生项比例{pct(false['total']['FALSE_WAKE'],12288)}。没有出现误唤醒的模式也只说明该批有限样本未观测到，不能外推为概率严格为零。")
    d.table(["类型","主要非通过分布（模式：未唤醒/误唤醒，异常）"],[[NAMES[a["type"]],"；".join(f"模式{m}：{sum(r['status'] in ('WAKE_TIMEOUT','FALSE_WAKE') for r in a['rows'] if r['mode']==m)}，{sum(r['status']=='ERROR' for r in a['rows'] if r['mode']==m)}" for m in (1,2,3))] for a in data])
    for a in (matching,group):
        counts=Counter(r["port"] for r in a["rows"] if r["status"]!="PASS")
        if counts:
            port,count=counts.most_common(1)[0]
            device=[r for r in a["rows"] if r["port"]==port]
            d.paragraph(f"{NAMES[a['type']]}最需关注{port}：768个最终项中{count}项未通过，设备总体通过率{pct(sum(r['status']=='PASS' for r in device),768)}；"+
                        "、".join(f"模式{m}通过{sum(r['status']=='PASS' for r in device if r['mode']==m)}/256" for m in (1,2,3))+"。这是设备/模式分布证据，不能仅据此认定某器件损坏或软件唯一根因。建议对该设备做天线/摆位互换、单机对照及相同组合复测。")
    d.paragraph("建议优先复测三类明细中的非通过组合；先确认AT配置/休眠应答稳定，再将无法判定与空口未唤醒分开。误唤醒增加无RF对照、独立重复和固件唤醒原因输出；固定天线摆位、记录网关/终端固件版本及各路实测功率。当前结果只适用于这两个建筑位置及本批配置，不能外推到其他距离或环境。")
    d.heading("9. 完整性、文件与复现")
    if mixed_audit:
        d.paragraph("混合任务根目录已核对：计划2304项、记录2304项，三阶段均completed=true，stopped=false；各阶段根汇总与独立子目录结果一致。阶段exit_code=1表示有非通过项，不代表运行中断。根汇总校验证据保存为mixed_audit.json。")
    d.paragraph("三批各768个唯一用例、12288条终端最终项，模式1～3与全部256个待测ID均覆盖；端口集合一致。逐端最终状态已由嵌套尝试重算，并与CSV及summary交叉核对；原始结果未修改。单次指标由原始有效尝试重新统计，仅补充在总体表，其他设备/模式/ID图表维持三次最终汇总口径；完整原始尝试保留在源目录。")
    d.table(["批次","程序SHA256","校准SHA256"],[[a["source"],a["metadata"]["binary_uploaded"]["sha256"],a["metadata"]["calibration_copied"]["sha256"]] for a in data])
    d.paragraph("交付文件：综合唤醒测试报告.md / .html；设备模式汇总.csv；模式ID汇总.csv；逐终端ID最终结果.csv；非通过项.csv；误唤醒事件证据.csv；analysis.json（含原文件SHA256与统计）。HTML图表及交互数据内嵌，可单文件离线打开；Markdown图表位于images目录。")
    d.paragraph(f"复现：在仓库根目录执行 python tools/wakeup_signal_test/generate_combined_wakeup_report.py <三个源目录> --antenna {args.antenna} --report-date {args.report_date} --output <输出目录>。输出目录reproduce中保留本次生成器及汇总辅助模块快照。")
    write_csv(out/"设备模式汇总.csv",device_csv);write_csv(out/"模式ID汇总.csv",id_csv)
    write_csv(out/"逐终端ID最终结果.csv",all_rows);write_csv(out/"非通过项.csv",[r for r in all_rows if r["status"]!="PASS"])
    write_csv(out/"误唤醒事件证据.csv",false["false_events"])
    (out/"analysis.json").write_text(json.dumps(data,ensure_ascii=False,indent=2),encoding="utf-8")
    if mixed_audit:
        (out/"mixed_audit.json").write_text(json.dumps(mixed_audit,ensure_ascii=False,indent=2),encoding="utf-8")
    (out/"综合唤醒测试报告.md").write_text("\n\n".join(d.md)+"\n",encoding="utf-8")
    payload=json.dumps(all_rows,ensure_ascii=False).replace("</","<\\/")
    explorer='''<section id="explorer"><h2>10. 逐设备 / 模式 / ID筛选</h2><p>每行是最多三次尝试后的最终结果；组唤醒按接收ID分组，其他测试按网关ID。</p><div class="controls"><select id="type"></select><select id="port"><option value="">全部设备</option></select><select id="mode"><option value="">全部模式</option><option>1</option><option>2</option><option>3</option></select><select id="status"><option value="">全部状态</option><option>PASS</option><option>WAKE_TIMEOUT</option><option>FALSE_WAKE</option><option>ERROR</option></select><input id="id" type="number" min="0" max="255" placeholder="指定ID 0～255"><button id="prev">上一页</button><button id="next">下一页</button></div><p id="count"></p><div class="scroll"><table><thead><tr><th>设备</th><th>模式</th><th>TX ID</th><th>RX ID</th><th>最终结果</th><th>尝试数</th><th>曾有异常次数/阶段</th></tr></thead><tbody id="detail"></tbody></table></div></section>'''
    js='''const data=PAYLOAD,names=NAMES;let page=0;const el=id=>document.getElementById(id);Object.entries(names).forEach(([v,t])=>el('type').add(new Option(t,v)));[...new Set(data.map(r=>r.port))].sort().forEach(v=>el('port').add(new Option(v,v)));function draw(){const type=el('type').value,port=el('port').value,mode=el('mode').value,status=el('status').value,id=el('id').value;const rows=data.filter(r=>r.type===type&&(!port||r.port===port)&&(!mode||r.mode===+mode)&&(!status||r.status===status)&&(id===''||(type==='group_wakeup'?r.rx_id:r.tx_id)===+id));const size=64;page=Math.max(0,Math.min(page,Math.ceil(rows.length/size)-1));el('count').textContent=`匹配 ${rows.length} 条；第 ${page+1}/${Math.max(1,Math.ceil(rows.length/size))} 页`;el('detail').replaceChildren();rows.slice(page*size,(page+1)*size).forEach(r=>{const tr=document.createElement('tr');[r.port,r.mode,r.tx_id,r.rx_id,r.status,r.attempt_count,r.error_attempts+' / '+(r.error_phases||'无')].forEach(v=>{let td=document.createElement('td');td.textContent=v;tr.append(td)});el('detail').append(tr)});el('prev').disabled=page===0;el('next').disabled=(page+1)*size>=rows.length}['type','port','mode','status','id'].forEach(id=>el(id).addEventListener('change',()=>{page=0;draw()}));el('prev').onclick=()=>{page--;draw()};el('next').onclick=()=>{page++;draw()};draw();'''.replace('PAYLOAD',payload).replace('NAMES',json.dumps(NAMES,ensure_ascii=False))
    css='''body{font:16px/1.7 "Microsoft YaHei",sans-serif;color:#223047;background:#f1f5f9;margin:0}main{max-width:1360px;margin:auto;background:white;padding:32px}h1{color:#133f58}h2{margin-top:44px;border-bottom:2px solid #168875;padding-bottom:8px}p{overflow-wrap:anywhere}.scroll{overflow-x:auto}table{border-collapse:collapse;width:100%;font-size:13px}th{background:#e4f1ef}td,th{padding:8px;border:1px solid #d6dfe8;text-align:left;overflow-wrap:anywhere}figure{margin:24px 0}img{width:100%;height:auto}figcaption{color:#516475;font-size:13px}.controls{display:flex;flex-wrap:wrap;gap:8px}select,input,button{padding:8px;max-width:100%}@media(max-width:800px){main{padding:14px}body{font-size:14px}}@media print{main{padding:0}#explorer{display:none}h2{break-after:avoid}figure{break-inside:avoid}}'''
    (out/"综合唤醒测试报告.html").write_text('<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>16终端唤醒综合测试报告</title><style>'+css+'</style><main>'+''.join(d.ht)+explorer+'</main><script>'+js+'</script></html>',encoding="utf-8")
    repro=out/"reproduce";repro.mkdir(exist_ok=True)
    for name in (Path(__file__).name,"multi_terminal.py","verify_combined_wakeup_report.py"):
        shutil.copy2(Path(__file__).with_name(name),repro/name)
    print(json.dumps({a["type"]:a["total"] for a in data},ensure_ascii=False))

if __name__=="__main__":main()
