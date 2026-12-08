"""Read-only analysis of one campaign; generate reproducible MD/HTML/PNG/CSV."""
import argparse
import base64
import collections
import csv
import hashlib
import html
import json
from pathlib import Path
import statistics
import shutil

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np

plt.rcParams.update({"font.sans-serif":["Microsoft YaHei","SimHei","DejaVu Sans"],
                     "axes.unicode_minus":False,"font.size":10,"savefig.dpi":160})


def load_csv(path):
    with path.open(encoding="utf-8-sig",newline="") as file:
        return list(csv.DictReader(file))


def ratio(a,b):
    return a/b if b else None


def percent(value):
    return "未测/无有效样本" if value is None else f"{value*100:.2f}%"


def csv_out(path,rows):
    if not rows:return
    with path.open("w",encoding="utf-8-sig",newline="") as file:
        writer=csv.DictWriter(file,list(rows[0]))
        writer.writeheader();writer.writerows(rows)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source",type=Path)
    args=parser.parse_args()
    source=args.source.resolve()
    output=source/"report";output.mkdir(exist_ok=True)
    images=output/"images";images.mkdir(exist_ok=True)
    config=json.loads((source/"config.json").read_text(encoding="utf-8-sig"))
    original_summary=json.loads((source/"summary.json").read_text(encoding="utf-8"))
    final=load_csv(source/"terminal_results.csv")
    attempts=load_csv(source/"terminal_attempts.csv")
    case_rows=load_csv(source/"results.csv")
    ports=json.loads((source/"terminal_inventory.json").read_text())
    final_by={(r["case"],r["port"]):r for r in final}
    assert len(final_by)==len(final)
    cases={r["case"] for r in final}
    history=collections.defaultdict(list)
    omitted=[]
    for row in attempts:
        if (row["case"],row["port"]) in final_by:
            history[row["case"],row["port"]].append(row)
        else:omitted.append(row)
    assert set(collections.Counter(r["case"] for r in final).values())=={len(ports)}
    raw_keys=[(r["case"],r["port"],r["attempt"]) for r in attempts]
    assert len(set(raw_keys))==len(raw_keys)
    errors=collections.Counter()
    keyed=collections.defaultdict(list)
    rebuilt=[]
    for key,row in final_by.items():
        hist=history[key]
        valid=[r for r in hist if r["wireless_awake"] in ("True","False")]
        success=sum(r["wireless_awake"]=="True" for r in valid)
        error=sum(r["status"]=="ERROR" for r in hist)
        assert len(hist)==int(row["attempt_count"])
        assert len(valid)==int(row["observed_attempts"])
        assert success==int(row["wireless_wake_count"])
        assert error==int(row["error_attempts"])
        assert all(r["receiver_id"]==r["id"] and r["receiver_mode"]==r["mode"] and
                   int(r["receiver_frequency_hz"])==config["frequency_hz"] for r in hist)
        for r in hist:
            if r["error"]:errors[r["error"]]+=1
        r={"case":row["case"],"port":row["port"],"mode":int(row["mode"]),"id":int(row["id"]),
           "repeat":int(row["repeat"]),"original_status":row["status"],"attempts":len(hist),
           "valid":len(valid),"success":success,"errors":error,"any_success":int(success>0),
           "first_valid":int(hist[0]["wireless_awake"] in ("True","False")),
           "first_success":int(hist[0]["wireless_awake"]=="True"),
           "first_attempt_success_index":min((int(a["attempt"]) for a in hist if a["wireless_awake"]=="True"),default=None)}
        rebuilt.append(r);keyed[row["port"],int(row["mode"]),int(row["id"])].append(r)

    def aggregate(rows):
        counts={name:sum(r[name] for r in rows) for name in
                ("attempts","valid","success","errors","any_success","first_valid","first_success")}
        counts.update(items=len(rows),error_items=sum(r["errors"]>0 for r in rows),
                      original_pass=sum(r["original_status"]=="PASS" for r in rows),
                      original_timeout=sum(r["original_status"]=="WAKE_TIMEOUT" for r in rows),
                      original_error=sum(r["original_status"]=="ERROR" for r in rows))
        counts.update(rate=ratio(counts["success"],counts["valid"]),
                      eventual_rate=ratio(counts["any_success"],counts["items"]),
                      valid_rate=ratio(counts["valid"],counts["attempts"]),
                      error_rate=ratio(counts["errors"],counts["attempts"]),
                      error_item_rate=ratio(counts["error_items"],counts["items"]),
                      first_rate=ratio(counts["first_success"],counts["first_valid"]))
        return counts
    total=aggregate(rebuilt)
    modes=[{"mode":mode,**aggregate([r for r in rebuilt if r["mode"]==mode])} for mode in (1,2,3)]
    device_modes=[{"port":port,"mode":mode,**aggregate([r for r in rebuilt if r["port"]==port and r["mode"]==mode])}
                  for port in ports for mode in (1,2,3)]
    device_rows=[{"port":port,**aggregate([r for r in rebuilt if r["port"]==port])} for port in ports]
    cells=[]
    for port in ports:
        for mode in (1,2,3):
            for wid in range(256):
                rows=keyed[port,mode,wid]
                cells.append({"port":port,"mode":mode,"id":wid,"group":wid//32+1,
                              "planned_repeats":config["repeats"],**aggregate(rows)})
    assert total["items"]==71072 and total["success"]==104161 and total["valid"]==112083
    assert total["errors"]==9821 and len(cases)==4442 and len(omitted)==16
    source_files=["config.json","summary.json","results.csv","terminal_results.csv","terminal_attempts.csv"]
    hashes={name:hashlib.sha256((source/name).read_bytes()).hexdigest() for name in source_files}
    metadata={}
    with next(source.glob("journal_*.jsonl")).open(encoding="utf-8") as file:
        for _ in range(50):
            row=json.loads(next(file))
            if "started" not in metadata:metadata["started"]=row["utc"]
            if row["kind"] in ("binary_uploaded","calibration_copied","ssh_start"):
                metadata[row["kind"]]=row
    audit={"source":source.name,"config":config,"ports":ports,"total":total,"modes":modes,
           "device_modes":device_modes,"device_rows":device_rows,"cells":cells,
           "complete_cases":len(cases),"planned_cases":len(config["modes"])*len(config["ids"])*config["repeats"],
           "omitted_attempts":len(omitted),"omitted_cases":sorted({r['case'] for r in omitted}),
           "original_summary_counts":original_summary["counts"],"errors":dict(errors),"hashes":hashes,
           "metadata":metadata,"original_error_with_success":sum(r["original_status"]=="ERROR" and r["any_success"] for r in rebuilt)}
    by_case=collections.defaultdict(list)
    for row in rebuilt:by_case[row['case']].append(row)
    audit['all_terminals_eventual_cases']=sum(all(r['any_success'] for r in rows) for rows in by_case.values())
    audit['same_attempt_all_pass_cases']=sum(r['case'] in cases and r['same_attempt_all_pass']=='True' for r in case_rows)
    (output/"analysis.json").write_text(json.dumps(audit,ensure_ascii=False,indent=2),encoding="utf-8")
    csv_out(output/"设备模式汇总.csv",device_modes)
    csv_out(output/"设备模式ID明细.csv",cells)
    csv_out(output/"逐终端重复测试重建.csv",rebuilt)
    csv_out(output/"未成功项.csv",[r for r in rebuilt if not r["any_success"]])
    evidence=output/'evidence';evidence.mkdir(exist_ok=True)
    for name in ('ERROR原因分析.md','phase_summary.json','phase_samples.json','errors.jsonl','timing_audit.json'):
        if (source/'error_analysis'/name).exists():
            shutil.copy2(source/'error_analysis'/name,evidence/name)
    cmap=plt.get_cmap("RdYlGn").copy();cmap.set_bad("#e5e7eb")
    colors=["#147d92","#eb9b35","#9ca3af"]
    def save(fig,name):
        fig.savefig(images/name,bbox_inches="tight",facecolor="white");plt.close(fig)
    fig,axes=plt.subplots(1,2,figsize=(12,4.2))
    x=np.arange(3);width=.25
    for offset,key,label,color in [(-1,"rate","单次尝试成功率",colors[0]),(0,"eventual_rate","三次内曾成功比例",colors[1]),(1,"valid_rate","有效尝试比例","#6584a1")]:
        values=[(m[key] or 0)*100 for m in modes]
        axes[0].bar(x+offset*width,values,width,label=label,color=color)
    axes[0].set(xticks=x,xticklabels=["模式1","模式2","模式3\n未测"],ylim=(0,110),ylabel="比例（%）",title="模式对比：成功、重试与样本有效性")
    axes[0].legend(fontsize=8,loc="lower left")
    axes[1].barh(["完整网关项","已记录含中断","未开始"],[4442,1,audit['planned_cases']-4443],color=[colors[0],colors[1],"#d3d8df"])
    for y,v in enumerate([4442,1,audit['planned_cases']-4443]):axes[1].text(v+20,y,str(v),va="center")
    axes[1].set(title="测试完成范围 / 计划7680项",xlabel="网关配置 × 独立重复项",xlim=(0,5000))
    fig.tight_layout();save(fig,"总体与模式.png")
    fig,ax=plt.subplots(figsize=(9,8))
    matrix=np.array([[np.nan if (value:=next(r for r in device_modes if r['port']==p and r['mode']==m)['rate']) is None else value for m in (1,2,3)] for p in ports])
    im=ax.imshow(matrix,cmap=cmap,vmin=0,vmax=1,aspect="auto")
    for i in range(len(ports)):
        for j in range(3):ax.text(j,i,"未测" if np.isnan(matrix[i,j]) else f"{matrix[i,j]*100:.2f}%",ha="center",va="center",fontsize=9)
    ax.set(xticks=range(3),xticklabels=["模式1","模式2（部分）","模式3"],yticks=range(len(ports)),yticklabels=ports,title="各设备 × 模式：单次尝试成功率（有效样本口径）")
    fig.colorbar(im,ax=ax,label="成功 / 有效尝试");fig.tight_layout();save(fig,"设备模式热力图.png")
    fig,axes=plt.subplots(1,2,figsize=(12,6.8))
    axes[0].barh(ports,[r['error_item_rate']*100 for r in device_rows],color="#d95f4b")
    axes[0].invert_yaxis();axes[0].set(xlabel="最终项中曾异常的比例（%）",title="设备异常分布（不等于RF失败）")
    axes[1].bar(["无准备异常","有准备异常"],[3.644,1.347],color=[colors[0],"#d95f4b"])
    axes[1].set(ylabel="剩余有效窗口中位数（秒）",title="多终端准备异常压缩无线判定时间",ylim=(0,4.4))
    for i,v in enumerate([3.644,1.347]):axes[1].text(i,v+.06,f"{v:.3f}s",ha="center")
    fig.tight_layout();save(fig,"异常与时序裕量.png")
    for port in ports:
        fig,axes=plt.subplots(3,1,figsize=(13,8.2))
        for ax,mode in zip(axes,(1,2,3)):
            selected=[c for c in cells if c['port']==port and c['mode']==mode]
            values=np.array([c['rate'] if c['rate'] is not None else np.nan for c in selected]).reshape(8,32)
            ax.imshow(values,cmap=cmap,vmin=0,vmax=1,aspect="auto")
            ax.set(title=f"{port} / 模式{mode}"+("（未测）" if mode==3 else ""),
                   yticks=range(8),yticklabels=[f"组{i+1}: {i*32}～{i*32+31}" for i in range(8)],
                   xticks=range(0,32,4),xticklabels=range(0,32,4),xlabel="组内ID偏移（绝对ID＝组首＋偏移）")
            ax.set_xticks(np.arange(-.5,32,1),minor=True);ax.set_yticks(np.arange(-.5,8,1),minor=True)
            ax.grid(which="minor",color="white",linewidth=.3);ax.tick_params(which="minor",bottom=False,left=False)
        fig.suptitle("单次尝试成功率：红0%—黄50%—绿100%；灰色未测或无有效样本",fontsize=12)
        fig.tight_layout();save(fig,f"ID_{port}.png")
    print(f"Aggregated {len(rebuilt)} terminal items; {len(cells)} device/mode/ID cells; charts generated",flush=True)
    def table(headers,rows):
        return "| "+" | ".join(headers)+" |\n|"+"|".join(["---"]*len(headers))+"|\n"+"\n".join("| "+" | ".join(map(str,row))+" |" for row in rows)+"\n"
    md=["# 四天线同时同频发送：同配置唤醒测试报告", "",
        "测试批次：20261201_182405_0234c46b　｜　数据日期：2026-12-01～2026-12-02　｜　报告日期：2026-12-02", "",
        "> 本批次仅为同配置唤醒测试。网关 **4 根天线同时、同频发送**，此条件由测试方确认；不套用历史轮换或各天线分频方案。测试中途停止，不能称为三模式全部测试完成。", "",
        "## 1. 主要结果与结论", "",
        f"主指标——单次尝试唤醒成功率：**{total['success']:,} / {total['valid']:,} = {percent(total['rate'])}**。",
        f"三次内曾确认成功：**{total['any_success']:,} / {total['items']:,} = {percent(total['eventual_rate'])}**；这包含有成功、也有流程异常的项，应同时阅读异常统计。",
        f"有效尝试比例：**{total['valid']:,} / {total['attempts']:,} = {percent(total['valid_rate'])}**；异常尝试 **{total['errors']:,}**。",
        f"完整测试项中曾出现异常的终端项 **{total['error_items']:,} / {total['items']:,} = {percent(total['error_item_rate'])}**。",
        "",
        "已完成模式1全部256个ID各10次，模式2的ID0～187各10次及ID188前2次；模式2的ID188第3次人工停止，模式3未开始。",
        "16个终端，共4442个完整网关项、71072个完整逐终端项。最后中断项的16条逐次记录单独排除，未删除。",
        "运行日志起点为2026-12-01 18:24:06，停止时间2026-12-02 09:17:49，跨度约14小时53分43秒，包含准备、重试和恢复等待。",
        "",
        "![总体与模式](images/总体与模式.png)", "",
        "本轮有效样本显示模式1优于模式2，但模式2只完成部分ID，且各设备异常比例差异较大，不能据此作不受测试流程影响的RF性能排名。",
        "ERROR主要发生在发射前，且存在等待定时恢复的时序裕量不足；必须将本轮结果描述为该工具与窗口条件下的观察结果。", "",
        "## 2. 测试目的、设备与条件", "",
        table(["项目","本批次条件"],[
            ["测试类型","同配置：网关与全部终端的模式、ID、唤醒频率相同"],
            ["发射天线","网关4根天线同时同频发送；不属于轮换发射或不同频偏发射"],
            ["网关控制","SSH 127.0.0.1:10022，root，整轮复用一个测试进程"],
            ["发射程序参数","Test8710RFTxTone 6 492300000 46；6为启动速率参数，不是唤醒模式"],
            ["唤醒模式与ID","计划模式1、2、3，ID0～255；分8组，每组32个"],
            ["独立重复与重试","每个模式/ID独立重复10次；每次最多3次尝试；不能把尝试次数当成独立重复次数"],
            ["请求发送时长／接收时长","5000 ms ／ 1000 ms"],
            ["定时唤醒周期／保护区","5000 ms ／ 200 ms；从ENTER发送前计时，4800 ms后不再判无线成功"],
            ["查询设置","115200 baud；查询超时0.7 s，查询间隔0.2 s，休眠稳定0.2 s"],
            ["恢复等待","原批次额外恢复超时8 s；没有后续新版的恢复裕量及稳定确认机制"],
            ["设备标识",f"16个终端，以COM端口标识：{', '.join(ports)}"],
            ["距离、摆位、天线型号、温湿度","未提供／未记录，不作假定"],
            ["四路具体物理编号及各路实测功率","未提供；TX gain=46是配置码，不等于实测dBm"],
            ["空口验证","未提供频谱仪/示波器证据；四天线同频条件按测试方说明记录"]]),
        "程序SHA256：`"+metadata['binary_uploaded']['sha256']+"`。校准SHA256：`"+metadata['calibration_copied']['sha256']+"`。",
        "网关原有TxDC/txadc.txt复制到独立运行目录后使用；此报告分析历史文件，不连接设备、不修改配置。",
        "",
        "## 3. 测试方案与操作流程", "",
        "1. 通过AT+RST日志识别16个串口候选，逐端验证AT查询可用。",
        "2. 启动并初始化网关，配置492.3 MHz及TX增益46，后续模式/ID通过u输入。",
        "3. 各终端并行执行WORKMODE、组合WAKEUPCFG、休眠前查询及ENTERSLEEP，逐条检查应答。",
        "4. ENTER后等待0.2秒，并做两次短查询确认无响应；各端定时起点独立记录。",
        "5. 共享一次网关发射，每个终端并行查询；在其有效窗口内出现新的+FREQ与AT_OK才记PASS。",
        "6. 定时边界后的启动输出/响应仅用于恢复，不算无线成功。未通过可重复配置，最多3次。",
        "7. 各端在最多3次中曾成功即可结束该项；分次累计成功与同一次发射全部成功分别记录。",
        "8. 最后用户点击停止，记录中断并退出网关测试进程；旧结果不因后续工具修改而改写。", "",
        "```text\nAT+WORKMODE=21\nAT+WAKEUPCFG=8,5000;9,<ID>,1000,492300000,<唤醒模式>\nAT+FREQ?\nAT+ENTERSLEEP\n```", "",
        "组首ID 0/32/64/96/128/160/192/224可唤醒对应组全部32个ID。本轮终端与发送ID相同，因此组首仍属于预期唤醒，不能当作误唤醒证据。", "",
        "## 4. 统计口径与完整性审计", "",
        table(["指标","分子／分母与说明"],[
            ["单次尝试成功率（主指标）","有效观察中的无线响应数／有效观察数；按端口、模式、ID分层，用样本数加权汇总，不直接平均百分比"],
            ["有效观察","已形成wireless_awake=True/False记录；准备错误不进入有效观察分母"],
            ["首次尝试成功率","仅第1次尝试中成功／有效观察；排除该次准备错误，单独提供有效样本数"],
            ["三次内曾成功比例（重建）","逐终端完整重复项中，至少一次确认成功的项／全部完整重复项；异常标志并行保留"],
            ["原工具最终标签","照原CSV保留；历史逻辑any ERROR优先于any PASS，不等同于未曾成功"],
            ["未测／无有效样本","灰色／无数据，不能显示0%；ID重复不足10次须显示实际次数"],
            ["采样特性","成功后可提前结束，重试由其他端口表现触发；尝试样本不独立同分布，不据此推算总体置信范围"]]),
        f"原标签PASS {total['original_pass']:,}、WAKE_TIMEOUT {total['original_timeout']:,}、ERROR {total['original_error']:,}；其中ERROR但曾成功 {audit['original_error_with_success']:,}。",
        "仅在原PASS/WAKE_TIMEOUT子集计算会得到99.95%，该数排除了9778个有成功历史的ERROR项，故不作为本报告三次内主结果。",
        "重建后有成功71031项；没有确认成功41项，其中32项原标签WAKE_TIMEOUT，9项含异常和超时。异常并未因此消失。",
        "每个最终项均与逐次CSV的attempt_count/observed_attempts/wireless_wake_count/error_attempts核对一致；无重复键。",
        "顶层summary记录4443项，逐终端最终只对应4442个完整网关项；差异为m2_id188_r3人工中断。原CSV121920次记录中排除该项16次，保留完整项121904次。", "",
        "## 5. 同配置唤醒测试结果", "",
        f"补充全员视角：共有 **{audit['all_terminals_eventual_cases']} / 4442** 个网关项中，16个终端均在最多三次内至少成功一次；其中 **{audit['same_attempt_all_pass_cases']} / 4442** 项曾在同一次共享发射中全员通过。两者与逐终端主成功率分母不同，不相加。", "",
        "### 5.1 各模式总体", "",
        table(["模式","完整网关项／计划","成功／有效尝试","单次成功率","三次内曾成功／终端项","三次内比例","异常尝试"],[
            [m['mode'],f"{m['items']//16} / 2560",f"{m['success']} / {m['valid']}",percent(m['rate']),
             f"{m['any_success']} / {m['items']}",percent(m['eventual_rate']),m['errors']] for m in modes]),
        "模式2的ID188仅完成2/10次独立重复；189～255未测；模式3全部未测。报告不将其补零。", "",
        "### 5.2 各设备总体", "",
        table(["设备","成功／有效尝试","单次成功率","三次内曾成功／项","三次内比例","异常尝试","曾异常终端项比例"],[
            [r['port'],f"{r['success']} / {r['valid']}",percent(r['rate']),f"{r['any_success']} / {r['items']}",
             percent(r['eventual_rate']),r['errors'],percent(r['error_item_rate'])] for r in device_rows]),
        "![设备模式热力图](images/设备模式热力图.png)", "",
        "### 5.3 各设备、各模式与ID", "",
        "静态图按组排列ID：行表示8个组，列表示组内偏移0～31；绝对ID=组首+列偏移。",
        "颜色是单次成功率，灰色为未测/无有效样本；不能从绿色推断异常为0。精确分子分母、异常数和独立重复次数见HTML悬停/详情及CSV。",
        "模式3统一显示未测。HTML还可切换异常尝试比例、三次内比例和首次尝试成功率。", ""]
    for port in ports:
        rows=[r for r in device_modes if r['port']==port]
        md += [f"#### {port}","",table(["模式","成功／有效","单次成功率","首次尝试成功／有效","三次内成功／重复项","异常／总尝试"],[
            [r['mode'],f"{r['success']}/{r['valid']}",percent(r['rate']),f"{r['first_success']}/{r['first_valid']}",
             f"{r['any_success']}/{r['items']}",f"{r['errors']}/{r['attempts']}"] for r in rows]),
            f"![{port} 各模式ID热力图](images/ID_{port}.png)",""]
    worst=sorted([c for c in cells if c['valid'] and c['rate']<.9],key=lambda c:(c['rate'],-c['valid']))
    md += ["### 5.4 低成功率ID定位（最低30项）","",
           "下表按单次成功率升序列出，不含未测格；完整12288个设备/模式/ID格见HTML及CSV。低率格必须结合样本量和异常查看。","",
           table(["设备","模式","ID","成功／有效","成功率","完整重复／10","异常／总尝试"],[
               [c['port'],c['mode'],c['id'],f"{c['success']}/{c['valid']}",percent(c['rate']),f"{c['items']}/10",f"{c['errors']}/{c['attempts']}"] for c in worst[:30]]),
           "## 6. ERROR与时序限制","","![异常与时序](images/异常与时序裕量.png)","",
           table(["阶段","完整项异常次数"],[["ENTER应答超时",9667],["休眠前查询无完整响应",135],["WAKEUPCFG应答超时",13],["WORKMODE应答超时",6]]),
           "异常尝试9821次中98.43%发生在ENTERSLEEP应答等待。持续j或无完整AT响应按测试方补充，表示终端唤醒/定时恢复尚未确认，不能立即配置下一轮。",
           "有准备异常时，其余有效端到发射确认时的无线窗口中位数仅1.347秒，最低0.690秒；无准备异常时中位数3.644秒。",
           "端口打开顺序与异常率明显相关，但设备和USB位置未交换对照，尚不能判定具体PC/USB/固件根因，也不能把异常率排名等同于终端硬件排名。",
           "原始阶段分析只能确认命令应答不完整和窗口收缩，不足以证明每次终端当时的低功耗/定时状态。用户补充的解释与原始证据分别注明。",
           "2026-12-02已修改工具，增加定时恢复裕量、稳定AT确认及恢复/配置/休眠阶段屏障，但本批次运行于修复前，尚无新版复测数据，不能回填为已修复通过。",
           "详细证据见[ERROR专项分析](evidence/ERROR原因分析.md)。该附件保留专项分析时的文本；本报告已纳入测试方对j/恢复状态的补充，且三次内比例以本报告重建口径为准。","",
           "## 7. 误唤醒测试结果（预留）","",
           "**本批次未提供，未测试，不计算误唤醒率。** 后续使用独立批次补充：网关组首广播范围外的接收ID/模式/频率、有效观察次数、误唤醒次数、逐设备/模式/ID结果，以及定时恢复排除证据。",
           table(["批次","终端与模式","不匹配条件","误唤醒／有效观察","误唤醒率","结论"],[["待补充","待补充","待补充","未提供","未计算","待测"]]),
           "## 8. 组内全唤醒测试结果（预留）","",
           "**本批次未提供，未测试。** 同配置数据中的组首ID，只测试了接收端相同组首，不能替代网关固定组首、终端遍历组内32个ID的全唤醒测试。",
           table(["批次","网关组首","终端遍历范围","设备／模式","成功／有效观察","结果"],[["待补充","待补充","组首～组首+31","待补充","未提供","待测"]]),
           "## 9. 后续建议","",
           "先用新版恢复流程做1/2/4/8/16终端、正反打开顺序及定时周期对照，确认异常率和有效窗口；再补齐模式2余项及模式3。",
           "重测前记录设备编号映射、距离/摆位、USB连接及供电、固件版本、四路天线编号与实测功率。旧批次保留作对照，不与新版重试和窗口参数混合统计。",
           "## 10. 文件与复现","",
           "- [离线交互报告](唤醒测试报告.html)：无需网络，含全部ID格与筛选表。",
           "- [设备模式汇总](设备模式汇总.csv)、[设备模式ID明细](设备模式ID明细.csv)、[逐终端重建](逐终端重复测试重建.csv)、[没有成功项](未成功项.csv)。",
           "- [计算与审计数据](analysis.json)，源文件SHA256如下；数值直接取本批次，不合并之前小规模测试。",
           table(["源文件","SHA256"],list(hashes.items())),
           "复现（仓库根目录）：\n\n```powershell\npython tools/wakeup_signal_test/generate_wakeup_report.py tools/wakeup_signal_test/results/20261201_182405_0234c46b\n```",
           "本报告原始输入只读，派生图表和统计位于本批次report/。"]
    markdown="\n".join(md)+"\n"
    (output/"唤醒测试报告.md").write_text(markdown,encoding="utf-8")
    build_html(output,audit,markdown)
    print(output,flush=True)


def build_html(output,data,markdown):
    # The narrative comes from the same Markdown; only graph/table rendering differs.
    import re
    def inline(text):
        value=html.escape(text)
        value=re.sub(r"\*\*(.+?)\*\*",r"<strong>\1</strong>",value)
        value=re.sub(r"`([^`]+)`",r"<code>\1</code>",value)
        value=re.sub(r"\[([^\]]+)\]\(([^)]+)\)",r'<a href="\2">\1</a>',value)
        return value
    body=[];table=False;code=False
    for line in markdown.splitlines():
        if line.startswith("```"):
            if code:body.append("</code></pre>")
            else:body.append("<pre><code>")
            code=not code;continue
        if code:body.append(html.escape(line)+"\n");continue
        if table and not line.startswith("|"):
            body.append("</tbody></table></div>");table=False
        if line.startswith("|"):
            parts=[p.strip() for p in line.strip("|").split("|")]
            if all(set(p)<=set("-: ") for p in parts):continue
            if not table:
                body.append('<div class="scroll"><table><thead><tr>'+"".join("<th>"+inline(p)+"</th>" for p in parts)+"</tr></thead><tbody>");table=True
            else:body.append("<tr>"+"".join("<td>"+inline(p)+"</td>" for p in parts)+"</tr>")
        elif line.startswith("!["):
            match=re.match(r"!\[(.*?)\]\((.*?)\)",line)
            path=output/match[2]
            # Individual device plots stay in Markdown; HTML has an interactive grid.
            if "/ID_" not in match[2]:
                uri="data:image/png;base64,"+base64.b64encode(path.read_bytes()).decode()
                body.append(f'<img class="chart" alt="{html.escape(match[1])}" src="{uri}">')
        elif line.startswith("#"):
            level=len(line)-len(line.lstrip("#"));title=line[level:].strip()
            body.append(f'<h{level}>{inline(title)}</h{level}>')
        elif line.startswith("> "):body.append("<aside>"+inline(line[2:])+"</aside>")
        elif line:body.append("<p>"+inline(line)+"</p>")
    template=Path(__file__).with_name("wakeup_report_template.html").read_text(encoding="utf-8")
    payload=json.dumps({k:data[k] for k in ("ports","cells","total","modes","complete_cases","planned_cases")},ensure_ascii=False,separators=(",",":"))
    page=template.replace("__NARRATIVE__","\n".join(body)).replace("__DATA__",payload.replace("<","\\u003c"))
    (output/"唤醒测试报告.html").write_text(page,encoding="utf-8")


if __name__=="__main__":main()
