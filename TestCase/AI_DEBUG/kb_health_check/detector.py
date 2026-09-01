# -*- coding: utf-8 -*-
"""检测引擎：扫描知识库，标记问题条目并说明具体问题。

问题分类体系（6 类）：
  1. OUTDATED    内容过时   答案与当前业务规则矛盾（规则已更新但条目未同步）
  2. CONFLICT    条目矛盾   不同条目之间互相矛盾（同问不同答/同主题冲突）
  3. DUPLICATE   条目重复   问题相同或高度相似，存在冗余
  4. EMPTY       内容缺失   答案为空
  5. NON_ANSWER  非有效回答 推诿/不正面回答（"我们不管理"等）
  6. COVERAGE_GAP 覆盖缺失 业务规则要求但 KB 无任何条目覆盖

检测流程：规则校验(OUTDATED) -> 空内容(EMPTY) -> LLM 语义质检(NON_ANSWER/OFF_TOPIC)
          -> 重复聚类(DUPLICATE) -> 组内冲突(CONFLICT) -> 覆盖缺口(COVERAGE_GAP)
"""
import json
import os

import config
import business_rules
import llm_client

TYPE_LABEL = {
    "OUTDATED": "内容过时",
    "CONFLICT": "条目矛盾",
    "DUPLICATE": "条目重复",
    "EMPTY": "内容缺失",
    "NON_ANSWER": "非有效回答",
    "COVERAGE_GAP": "覆盖缺失",
    "OFF_TOPIC": "答非所问",
}

SEVERITY_RANK = {"high": 3, "medium": 2, "low": 1}


def load_kb(path=None):
    with open(path or config.KB_ARTICLES_PATH, "r", encoding="utf-8") as f:
        return json.load(f)


def _make_issue(entry_id, itype, severity, title, detail, suggestion, evidence=""):
    return {
        "entry_id": entry_id,
        "type": itype,
        "type_label": TYPE_LABEL.get(itype, itype),
        "severity": severity,
        "title": title,
        "detail": detail,
        "suggestion": suggestion,
        "evidence": evidence,
    }


def run_rule_checks(entries, checks):
    """逐条目用业务规则校验，命中违规模式即产生 OUTDATED 问题。"""
    issues = []
    for e in entries:
        text = (e.get("question", "") + " " + e.get("answer", "")).lower()
        for fc in checks:
            if not any(kw.lower() in text for kw in fc["match"]):
                continue
            answer = e.get("answer", "") or ""
            for pattern, msg in fc["_violations"]:
                m = pattern.search(answer)
                if m:
                    issues.append(_make_issue(
                        e["id"], "OUTDATED", fc["severity"],
                        f"与业务规则矛盾：{fc['name']}",
                        f"{msg}。正确规则：{fc['rule']}",
                        f"按当前规则更正：{fc['rule']}。更新后同步 updated_at 并复核相关条目。",
                        evidence=f"命中：'{m.group()}' | 规则：{fc['rule']}",
                    ))
    return issues


def detect_empty(entries):
    issues = []
    for e in entries:
        if not (e.get("answer") or "").strip():
            issues.append(_make_issue(
                e["id"], "EMPTY", "high",
                "答案内容为空",
                "该条目 answer 字段为空，被检索命中将无法回答用户，属严重缺陷。",
                "补全答案；无法立即补全则先下架/隐藏，避免线上误命中。",
                evidence=f"question='{e.get('question','')}' answer=''"))
    return issues


def run_llm_quality(entries, client):
    """调用 LLM（mock/real）做语义质检：NON_ANSWER / OFF_TOPIC。"""
    issues = []
    for e in entries:
        if not (e.get("answer") or "").strip():
            continue  # 空内容已在 detect_empty 处理
        res = client.analyze_entry(e)
        for it in res.get("issues", []):
            t = it.get("type", "")
            if t in ("NON_ANSWER", "OFF_TOPIC"):
                issues.append(_make_issue(
                    e["id"], t, "medium",
                    {"NON_ANSWER": "非有效回答（推诿）", "OFF_TOPIC": "答非所问"}[t],
                    it.get("msg", ""),
                    res.get("suggestion", "重写为正面回答"),
                ))
    return issues


def detect_duplicates_and_conflicts(entries, client):
    """重复聚类 + 组内冲突。返回 (duplicate_issues, conflict_issues, groups)。"""
    dup_issues, conflict_issues = [], []
    groups = client.find_duplicate_groups(entries)
    id2entry = {e["id"]: e for e in entries}
    for grp in groups:
        members = [id2entry[i] for i in grp]
        # 重复问题
        for mid in grp:
            others = [x for x in grp if x != mid]
            dup_issues.append(_make_issue(
                mid, "DUPLICATE", "medium",
                f"与条目重复：{', '.join(others)}",
                "问题相同或高度相似，存在冗余，易造成用户看到不一致答案。",
                "合并为一条权威答案，保留 updated_at 最新者，其余归档/删除并设置重定向。",
                evidence=f"重复组：{grp}"))
        # 组内冲突
        if client.find_conflicts_in_group(members):
            conflict_issues.append(_make_issue(
                ",".join(grp), "CONFLICT", "high",
                f"重复组内答案矛盾：{grp}",
                "同一/相似问题给出互相不一致的答案，用户易被误导，且与业务规则对照后通常仅一方正确。",
                "以业务规则为准保留正确条目，纠正或删除错误条目，合并为单一权威答案。",
                evidence="组内答案相似度低（同问不同答）"))
    return dup_issues, conflict_issues, groups


def check_coverage(entries, requirements):
    """覆盖缺口：业务规则要求但 KB 无任何条目覆盖。"""
    issues = []
    for req in requirements:
        covered = False
        for e in entries:
            text = (e.get("question", "") + " " + e.get("answer", "")).lower()
            if any(kw.lower() in text for kw in req["keywords"]):
                covered = True
                break
        if not covered:
            issues.append(_make_issue(
                "KB-NEW", "COVERAGE_GAP", "medium",
                f"覆盖缺失：{req['topic']}",
                req["note"],
                f"新增条目覆盖该主题，答案须符合规则：{req['rule']}",
                evidence=f"关键词均未命中：{req['keywords']}"))
    return issues


def scan(entries=None):
    """主扫描入口，返回 (issues, groups, total_entries, problem_entry_ids)。"""
    business_rules.compile_checks()
    client = llm_client.LLMClient()
    entries = entries if entries is not None else load_kb()

    issues = []
    issues += run_rule_checks(entries, business_rules.FACT_CHECKS)
    issues += detect_empty(entries)
    issues += run_llm_quality(entries, client)
    dup, conf, groups = detect_duplicates_and_conflicts(entries, client)
    issues += dup
    issues += conf
    issues += check_coverage(entries, business_rules.COVERAGE_REQUIREMENTS)

    # 按严重度排序
    issues.sort(key=lambda x: (-SEVERITY_RANK.get(x["severity"], 0), x["entry_id"]))

    problem_ids = sorted({i["entry_id"] for i in issues if i["entry_id"] != "KB-NEW"})
    return issues, groups, len(entries), problem_ids
