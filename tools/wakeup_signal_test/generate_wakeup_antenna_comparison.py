"""Compare three finished antenna campaigns using their detailed report data."""

import argparse
from collections import Counter
from datetime import datetime, timedelta, timezone
import html
import json
import os
from pathlib import Path
from urllib.parse import quote

from generate_combined_wakeup_report import Document, NAMES, pct, plt


LABELS = ("固定单天线", "固定四天线", "随机四天线")
STATUSES = ("PASS", "WAKE_TIMEOUT", "FALSE_WAKE", "ERROR")


def read_report(folder):
    data = json.loads((folder / "analysis.json").read_text(encoding="utf-8"))
    stages = {stage["type"]: stage for stage in data}
    assert stages.keys() == NAMES.keys()
    for stage in stages.values():
        rows = stage["rows"]
        counts = Counter(row["status"] for row in rows)
        assert len(rows) == stage["total"]["items"]
        assert all(counts[status] == stage["total"][status] for status in STATUSES)
    return stages


def item_key(row):
    return row["port"], row["mode"], row["tx_id"], row["rx_id"]


def metric(kind, single):
    return ("单次误唤醒率" if single else "三次内误唤醒项比例") if kind == "false_wakeup" else (
        "单次成功率" if single else "三次汇总通过率"
    )


def value(stage, single):
    if single:
        counts = stage["single_attempt"]
        return counts["awake"], counts["valid"]
    counts = stage["total"]
    return counts["FALSE_WAKE" if stage["type"] == "false_wakeup" else "PASS"], counts["items"]


def formatted(numerator, denominator):
    return f"{pct(numerator, denominator)}（{numerator:,}/{denominator:,}）"


def comparison_plot(document, reports, single):
    fig, axes = plt.subplots(1, 3, figsize=(12, 3.2), layout="constrained")
    for ax, kind in zip(axes, NAMES):
        fractions = [value(report[kind], single) for report in reports]
        rates = [100 * n / d for n, d in fractions]
        bars = ax.barh(LABELS, rates, color=("#8b97ab", "#3878a9", "#17816b"), height=.55)
        ax.bar_label(bars, [f"{v:.2f}%" for v in rates], padding=3, fontsize=9)
        ax.set_xlim(0, max(rates) * 1.19 if kind == "false_wakeup" else 119)
        ax.invert_yaxis()
        ax.set_title(f"{NAMES[kind]}\n{metric(kind, single)}")
        ax.set_xlabel("%")
        ax.grid(axis="x", alpha=.2)
        ax.set_axisbelow(True)
    path = "单次指标对比.png" if single else "三次汇总指标对比.png"
    fig.savefig(document.output / path)
    plt.close(fig)
    document.image(path, "单次有效尝试指标" if single else "三次最终结果对比")


def local_date(value):
    return datetime.fromisoformat(value).astimezone(timezone(timedelta(hours=8))).strftime("%m-%d %H:%M")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--single", required=True, type=Path)
    parser.add_argument("--four", required=True, type=Path)
    parser.add_argument("--random4", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path)
    args = parser.parse_args()
    folders = [args.single.resolve(), args.four.resolve(), args.random4.resolve()]
    reports = [read_report(folder) for folder in folders]
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)

    comparison_config = ("frequency_hz", "tx_gain", "modes", "ids", "duration_ms",
                         "receiver_duration_ms", "timer_wakeup_ms", "timer_guard_ms",
                         "min_radio_window_ms", "repeats")
    for kind in NAMES:
        reference = reports[0][kind]
        keys = {item_key(row) for row in reference["rows"]}
        assert len(keys) == 12288
        for report in reports:
            stage = report[kind]
            assert len(stage["rows"]) == len(keys)
            assert {item_key(row) for row in stage["rows"]} == keys
            assert all(stage["config"][k] == reference["config"][k] for k in comparison_config)

    doc = Document()
    doc.output = output
    doc.heading("三种天线发射方案的唤醒测试结果对比", 1)
    doc.paragraph("未来科技城 A19 栋楼顶网关，F1 栋 12 楼小会议室 16 台终端。492.3 MHz，模式 1～3，ID 0～255。每种方案、每类测试均记录 12,288 个终端最终项。")
    doc.heading("总体结果")
    doc.table(["测试与指标", *LABELS], [
        [f"{NAMES[kind]} · {metric(kind, single)}",
         *[formatted(*value(report[kind], single)) for report in reports]]
        for single in (False, True) for kind in NAMES
    ])
    doc.paragraph("三次汇总以终端最终项为单位，流程异常留在分母。单次指标以全部有效终端尝试为分母，包含重试，排除未获得有效观测的尝试。误唤醒按判定窗口内的提前响应计数。")
    comparison_plot(doc, reports, False)
    comparison_plot(doc, reports, True)

    doc.heading("各模式结果")
    mode_rows = []
    for kind, name in NAMES.items():
        status = "FALSE_WAKE" if kind == "false_wakeup" else "PASS"
        for mode in (1, 2, 3):
            counts = [sum(r["status"] == status and r["mode"] == mode for r in report[kind]["rows"])
                      for report in reports]
            mode_rows.append([name, mode, *[formatted(n, 4096) for n in counts]])
    doc.table(["测试类型","模式",*LABELS], mode_rows)
    doc.paragraph("同配置和组内全唤醒列为三次汇总通过率。误唤醒列为三次内误唤醒项比例。各模式分母均为 4,096 项。")
    doc.heading("未唤醒、误唤醒与最终异常")
    doc.table(["方案","测试类型","未唤醒","误唤醒","最终异常","未获有效观测的尝试"], [
        [label, name, stage["total"]["WAKE_TIMEOUT"],stage["total"]["FALSE_WAKE"],
         stage["total"]["ERROR"],stage["single_attempt"]["excluded"]]
        for label,report in zip(LABELS,reports) for kind,name in NAMES.items() for stage in [report[kind]]
    ])
    doc.heading("结果差异")
    fixed_four = reports[1]
    random_four = reports[2]
    for kind in ("matching", "group_wakeup"):
        numbers = [value(report[kind], False)[0] for report in reports]
        delta_single = (numbers[2] - numbers[0]) * 100 / 12288
        delta_four = (numbers[2] - numbers[1]) * 100 / 12288
        doc.paragraph(f"{NAMES[kind]}中，随机四天线较固定单天线多通过 {numbers[2]-numbers[0]} 项（+{delta_single:.2f} 个百分点），较固定四天线多通过 {numbers[2]-numbers[1]} 项（+{delta_four:.2f} 个百分点）。")
    doc.paragraph(f"误唤醒项从固定四天线的 {fixed_four['false_wakeup']['total']['FALSE_WAKE']} 项降至随机四天线的 {random_four['false_wakeup']['total']['FALSE_WAKE']} 项。固定单天线记录 {reports[0]['false_wakeup']['total']['FALSE_WAKE']} 项。随机四天线的误唤醒分布在模式 1、2、3，仍需结合具体 ID 和响应记录判断。")
    doc.paragraph("固定单天线的非通过结果集中在 COM399。以同一 COM 端口对照，以下数据保留各批次的完整分母，便于看出单个端口对总体结果的影响。")
    doc.table(["COM399 三次汇总",*LABELS], [
        [NAMES[kind], *[formatted(sum(r["status"]=="PASS" and r["port"]=="COM399"
                                     for r in report[kind]["rows"]),768) for report in reports]]
        for kind in ("matching","group_wakeup")
    ])
    doc.paragraph("三种方案使用相同的测试参数和端口集合，测试在不同时间段开展。跨批次用 COM 端口编号对齐，场地和终端天线条件沿用历史记录，现场摆位与环境变化缺少独立记录。以上差值反映这三次测试的实测结果。")
    doc.heading("对应详细报告")
    for label, folder, report in zip(LABELS, folders, reports):
        start = min(stage["first"] for stage in report.values())
        end = max(stage["last"] for stage in report.values())
        relative = Path(os.path.relpath(folder / "综合唤醒测试报告.html", output)).as_posix()
        href = quote(relative, safe="/")
        line = f"{label}（北京时间 {local_date(start)} 至 {local_date(end)}）"
        doc.md.append(f"- {line} [详细报告]({href})")
        doc.ht.append(f'<p>{html.escape(line)} <a href="{href}">详细报告</a></p>')
    title = "三种天线发射方案的唤醒测试结果对比"
    (output / f"{title}.md").write_text("\n\n".join(doc.md)+"\n", encoding="utf-8")
    css = ("body{background:#f1f5f9;color:#223047;margin:0;font:16px/1.65 'Microsoft YaHei',sans-serif}"
           "main{max-width:1200px;margin:auto;padding:28px;background:white}h2{border-bottom:2px solid #168875}"
           ".scroll{overflow-x:auto}table{width:100%;border-collapse:collapse;font-size:14px}th,td{padding:8px;"
           "text-align:left;border:1px solid #d6dfe8}th{background:#e4f1ef}figure{margin:20px 0}"
           "img{width:100%;height:auto}figcaption{font-size:14px;color:#516475}@media(max-width:700px){main{padding:12px}}")
    (output / f"{title}.html").write_text(
        f'<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" '
        f'content="width=device-width,initial-scale=1"><title>{title}</title><style>{css}</style>'
        f'<main>{"".join(doc.ht)}</main></html>', encoding="utf-8"
    )


if __name__ == "__main__":
    main()
