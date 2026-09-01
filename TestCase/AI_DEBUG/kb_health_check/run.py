# -*- coding: utf-8 -*-
"""知识库体检工具 - 入口。

用法：
    python run.py                 # 默认 mock 模式，扫描并生成报告
    LLM_MODE=real python run.py   # 调用真实 LLM API（需配置 Key）

输出：output/ 下 governance_report.md / problem_entries.json / problem_entries.csv
"""
import json
import os
import sys
import time

import config
import detector
import report_generator

BANNER = r"""
========================================================================
   知识库体检工具  KB Health Check   (LLM_MODE={mode})
========================================================================
"""


def main():
    mode = config.LLM_MODE
    print(BANNER.format(mode=mode))
    if not os.path.exists(config.KB_ARTICLES_PATH):
        print(f"[ERROR] 未找到知识库文件：{config.KB_ARTICLES_PATH}")
        sys.exit(1)

    print(f"[1/4] 加载知识库：{os.path.basename(config.KB_ARTICLES_PATH)}")
    entries = detector.load_kb()
    print(f"      共 {len(entries)} 条 FAQ\n")

    print("[2/4] 扫描问题条目（规则校验 + LLM 语义质检 + 重复/冲突 + 覆盖缺口）...")
    t0 = time.time()
    issues, groups, total, problem_ids = detector.scan(entries)
    print(f"      扫描完成，耗时 {time.time()-t0:.2f}s，发现 {len(issues)} 个问题实例\n")

    print("[3/4] 生成治理报告与问题清单...")
    out = report_generator.generate(issues, groups, total, problem_ids, entries)
    for k, v in out.items():
        print(f"      -> {k}: {v}")
    print()

    print("[4/4] 摘要\n")
    print(f"  知识库条目总数    : {total}")
    print(f"  存在问题的条目数  : {len(problem_ids)} ({len(problem_ids)/total*100:.1f}%)")
    print(f"  问题实例总数      : {len(issues)}（含一条目多问题）")
    print(f"  重复组数          : {len(groups)}")
    from collections import Counter
    tc = Counter(i["type"] for i in issues)
    print("  问题类型分布      :")
    for t, c in tc.most_common():
        print(f"      - {t:<13} {detector.TYPE_LABEL.get(t,t):<8} x{c}")

    print("\n  问题条目清单（按严重度排序）：")
    print("  " + "-" * 70)
    for it in issues:
        print(f"  [{it['severity']:<6}] {it['entry_id']:<7} {it['type']:<12} {it['title']}")
    print("  " + "-" * 70)

    print(f"\n报告已生成：{out['markdown']}")
    print("========================================================================\n")


if __name__ == "__main__":
    main()
