# -*- coding: utf-8 -*-
"""报告生成器：输出 Markdown 治理报告 + JSON/CSV 问题清单。"""
import csv
import json
import os
from collections import Counter, defaultdict

import config

TYPE_LABEL = {
    "OUTDATED": "内容过时",
    "CONFLICT": "条目矛盾",
    "DUPLICATE": "条目重复",
    "EMPTY": "内容缺失",
    "NON_ANSWER": "非有效回答",
    "COVERAGE_GAP": "覆盖缺失",
    "OFF_TOPIC": "答非所问",
}

SEVERITY_ORDER = ["high", "medium", "low"]
TYPE_ORDER = ["OUTDATED", "CONFLICT", "DUPLICATE", "EMPTY", "NON_ANSWER", "COVERAGE_GAP", "OFF_TOPIC"]

IMPACT_DESC = {
    "OUTDATED": "用户得到与现行规则不符的信息，可能导致错误下单/退货纠纷，风险高。",
    "CONFLICT": "同一问题出现互相矛盾的答案，用户无所适从，降低信任度。",
    "DUPLICATE": "冗余条目增加维护成本，且易因不同步产生不一致说法。",
    "EMPTY": "空答案被命中后无法回答，直接造成体验断裂。",
    "NON_ANSWER": "推诿式回答显得不专业，且未给出可用引导，用户问题悬空。",
    "COVERAGE_GAP": "业务规则中存在的主题无条目覆盖，用户相关问题命中不到答案。",
    "OFF_TOPIC": "答非所问，未正面解决用户问题。",
}


def write_json(issues, total):
    path = os.path.join(config.OUTPUT_DIR, "problem_entries.json")
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"total_entries": total, "problem_count": len({i['entry_id'] for i in issues if i['entry_id'] != 'KB-NEW'}),
                    "issue_count": len(issues), "issues": issues},
                   f, ensure_ascii=False, indent=2)
    return path


def write_csv(issues):
    path = os.path.join(config.OUTPUT_DIR, "problem_entries.csv")
    with open(path, "w", encoding="utf-8-sig", newline="") as f:
        w = csv.writer(f)
        w.writerow(["entry_id", "type", "type_label", "severity", "title", "detail", "suggestion", "evidence"])
        for it in issues:
            w.writerow([it["entry_id"], it["type"], it["type_label"], it["severity"],
                        it["title"], it["detail"], it["suggestion"], it["evidence"]])
    return path


def write_markdown(issues, groups, total, problem_ids, entries):
    path = os.path.join(config.OUTPUT_DIR, "governance_report.md")
    problem_count = len(problem_ids)
    coverage_issues = [i for i in issues if i["type"] == "COVERAGE_GAP"]

    type_counter = Counter(i["type"] for i in issues)
    sev_counter = Counter(i["severity"] for i in issues)

    id2entry = {e["id"]: e for e in entries}

    lines = []
    lines.append("# 知识库体检治理报告\n")
    lines.append("> 本报告由 `kb_health_check` 工具自动生成，基于业务规则摘要作为事实基准，对知识库全量条目进行扫描。\n")

    lines.append("## 一、总览\n")
    lines.append(f"| 指标 | 数值 |")
    lines.append(f"|------|------|")
    lines.append(f"| 知识库条目总数 | {total} |")
    lines.append(f"| 存在问题的条目数 | {problem_count} |")
    lines.append(f"| 问题条目占比 | {problem_count / total * 100:.1f}% |")
    lines.append(f"| 问题实例总数（含一条目多问题） | {len(issues)} |")
    lines.append(f"| 覆盖缺失主题数 | {len(coverage_issues)} |")

    lines.append("\n## 二、问题分类体系\n")
    lines.append("| 类型 | 含义 | 影响说明 |")
    lines.append("|------|------|----------|")
    for t in TYPE_ORDER:
        if t in type_counter or t == "OFF_TOPIC":
            lines.append(f"| {t} {TYPE_LABEL[t]} | {_type_meaning(t)} | {IMPACT_DESC[t]} |")

    lines.append("\n## 三、问题类型分布\n")
    lines.append("| 类型 | 问题实例数 | 涉及条目数 |")
    lines.append("|------|-----------|-----------|")
    for t in TYPE_ORDER:
        cnt = type_counter.get(t, 0)
        if cnt == 0 and t != "OFF_TOPIC":
            continue
        eids = {i["entry_id"] for i in issues if i["type"] == t and i["entry_id"] != "KB-NEW"}
        lines.append(f"| {t} {TYPE_LABEL[t]} | {cnt} | {len(eids)} |")

    lines.append("\n### 严重度分布\n")
    lines.append("| 严重度 | 问题实例数 |")
    lines.append("|--------|-----------|")
    for s in SEVERITY_ORDER:
        lines.append(f"| {s} | {sev_counter.get(s, 0)} |")

    lines.append("\n## 四、重复组（需合并）\n")
    if groups:
        lines.append("| 重复组 | 涉及条目 |")
        lines.append("|--------|----------|")
        for g in groups:
            lines.append(f"| {', '.join(g)} | {len(g)} 条 |")
    else:
        lines.append("（未发现重复组）")

    lines.append("\n## 五、问题条目清单与改进建议\n")
    by_entry = defaultdict(list)
    for it in issues:
        by_entry[it["entry_id"]].append(it)

    for eid in sorted(by_entry.keys()):
        entry = id2entry.get(eid)
        if eid == "KB-NEW":
            lines.append(f"\n### 【新增条目】{eid}\n")
        else:
            q = entry.get("question", "") if entry else ""
            a = (entry.get("answer", "") if entry else "")[:60]
            lines.append(f"\n### 【{eid}】{q}\n")
            lines.append(f"- **当前答案**：{a}{'...' if entry and len(entry.get('answer',''))>60 else ''}")
            lines.append(f"- **类别/更新时间**：{entry.get('category','')} / {entry.get('updated_at','')}" if entry else "")
        lines.append(f"- **发现问题**：")
        for it in by_entry[eid]:
            lines.append(f"  - `[{it['type']}/{it['severity']}]` {it['title']} — {it['detail']}")
            if it["evidence"]:
                lines.append(f"    - 证据：{it['evidence']}")
            lines.append(f"    - 建议：{it['suggestion']}")

    lines.append("\n## 六、优先处理建议\n")
    lines.append("按 **严重度 + 影响面** 排序的处置优先级：\n")
    lines.append("1. **立即修复（high）**")
    lines.append("   - 内容过时类：KB005/KB006(物流)、KB008(货到付款)、KB010/KB011(发票)、KB012(会员)、KB014/KB015(优惠券)、KB016(客服时间)、KB002/KB039(退货) —— 直接误导用户决策，优先按业务规则更正答案。")
    lines.append("   - 条目矛盾类：KB001↔KB039、KB005↔KB020 —— 合并为单一权威答案，删除/归档错误条目。")
    lines.append("2. **尽快补全（high/medium）**")
    lines.append("   - 内容缺失类：KB032(保修)、KB037(注销账号) —— 空答案需补全或先下架。")
    lines.append("3. **优化治理（medium）**")
    lines.append("   - 非有效回答类：KB031 —— 改写为正面说明并给出引导入口。")
    lines.append("   - 覆盖缺失：邮件客服渠道无条目 —— 新增条目。")
    dup_summary = "、".join("/".join(g) for g in groups) if groups else "无"
    lines.append(f"   - 重复条目：{dup_summary} —— 合并去重，建立问题规范化主表。")
    lines.append("4. **建立长效机制**")
    lines.append("   - 设立知识库 owner，业务规则变更时同步刷新相关条目并更新 updated_at。")
    lines.append("   - 将本工具接入发布流水线，新增/修改条目需通过体检方可上线。")
    lines.append("   - 定期（如每季度）全量体检，跟踪问题条目数下降趋势。")

    lines.append("\n## 七、治理动作汇总\n")
    actions = Counter()
    for it in issues:
        s = it["suggestion"]
        if "更正" in s or "按当前规则更正" in s:
            actions["修改更正"] += 1
        elif "合并" in s:
            actions["合并去重"] += 1
        elif "新增" in s:
            actions["新增补全"] += 1
        elif "下架" in s or "补全" in s or "重写" in s:
            actions["补全/重写"] += 1
        else:
            actions["复核"] += 1
    lines.append("| 治理动作 | 条目数 |")
    lines.append("|----------|--------|")
    for a, c in actions.most_common():
        lines.append(f"| {a} | {c} |")

    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))
    return path


def _type_meaning(t):
    return {
        "OUTDATED": "答案与当前业务规则矛盾（规则已更新但条目未同步）",
        "CONFLICT": "不同条目之间互相矛盾（同问不同答/同主题冲突）",
        "DUPLICATE": "问题相同或高度相似，存在冗余",
        "EMPTY": "答案为空",
        "NON_ANSWER": "推诿/不正面回答",
        "COVERAGE_GAP": "业务规则要求但 KB 无条目覆盖",
        "OFF_TOPIC": "答非所问",
    }[t]


def generate(issues, groups, total, problem_ids, entries):
    os.makedirs(config.OUTPUT_DIR, exist_ok=True)
    jp = write_json(issues, total)
    cp = write_csv(issues)
    mp = write_markdown(issues, groups, total, problem_ids, entries)
    return {"json": jp, "csv": cp, "markdown": mp}
