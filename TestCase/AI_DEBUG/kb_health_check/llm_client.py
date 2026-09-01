# -*- coding: utf-8 -*-
"""LLM 客户端：mock / real 双模式。

- mock：纯本地启发式，模拟 LLM 的"语义"判断（重复检测、非有效回答、答非所问），
        无需 API Key，可离线运行。
- real：调用 OpenAI 兼容接口，对单条目做语义质检并返回结构化 JSON。
        需设置环境变量 LLM_MODE=real 且 LLM_API_KEY / LLM_BASE_URL / LLM_MODEL。
"""
import json
import os
import re
import urllib.request

import config


def _char_bigrams(text):
    """中文友好的字符 bigram 集合（去标点/空白）。"""
    text = re.sub(r"[\s，。、？！,.\?\!；;：:（）()\"'“”‘’]", "", text)
    if len(text) < 2:
        return {text} if text else set()
    return {text[i:i + 2] for i in range(len(text) - 1)}


def _jaccard(a, b):
    sa, sb = _char_bigrams(a), _char_bigrams(b)
    if not sa and not sb:
        return 1.0
    if not sa or not sb:
        return 0.0
    return len(sa & sb) / len(sa | sb)


# ---- 非有效回答 / 答非所问的本地启发式（mock 模式使用） ----
_DEFLECTION_PATTERNS = [
    re.compile(r"我们不管理", re.I),
    re.compile(r"这个.{0,4}不.{0,2}(管|处理|负责)", re.I),
    re.compile(r"建议您联系.{0,8}(平台|微信|支付宝|银行)", re.I),
    re.compile(r"不属于.{0,6}(我们|本店|本平台)", re.I),
]


def _is_deflection(answer):
    return any(p.search(answer) for p in _DEFLECTION_PATTERNS)


def _question_key_terms(question):
    """从问题中提取关键业务词，用于判断答案是否切题。"""
    terms = re.findall(r"退货|发货|快递|货到付款|支付|发票|会员|优惠券|客服|地址|订单|退款|换货|破损|保修|分期|价保|评价|手机号|注销|学生|海外", question)
    return set(terms)


def _is_off_topic(question, answer):
    """保守判定答非所问：仅在答案较短且未触及问题任一核心业务词（含同义词）时判定。

    长答案不做粗暴判定（交由人工/真实 LLM 复核），以避免"换词表达"被误判。
    """
    answer = (answer or "").strip()
    if len(answer) >= 15:
        return False
    terms = _question_key_terms(question)
    if not terms:
        return False
    synonyms = {"发货": {"到货", "物流"}, "退货": {"退款", "退换"}, "快递": {"到货", "物流", "顺丰", "中通"}}
    expanded = set(terms)
    for t in list(terms):
        expanded |= synonyms.get(t, set())
    return not any(t in answer for t in expanded)


# 互斥实体词对：若两个问题分别含 a / b（且不含对方），说明是不同主题，不应判为重复
_EXCLUSIVE_PAIRS = [("在线", "电话"), ("电子", "纸质"), ("退货", "换货"), ("退款", "换货")]


def _mutually_exclusive(q1, q2):
    for a, b in _EXCLUSIVE_PAIRS:
        if (a in q1 and b in q2 and a not in q2 and b not in q1) or \
           (b in q1 and a in q2 and b not in q2 and a not in q1):
            return True
    return False


class LLMClient:
    def __init__(self, mode=None):
        self.mode = mode or config.LLM_MODE

    # ---------- 单条目语义质检 ----------
    def analyze_entry(self, entry):
        """返回 {quality, issues[], suggestion}。"""
        if self.mode == "real":
            return self._real_analyze(entry)
        return self._mock_analyze(entry)

    def _mock_analyze(self, entry):
        answer = entry.get("answer", "") or ""
        question = entry.get("question", "") or ""
        issues = []
        suggestion = ""

        if not answer.strip():
            issues.append({"type": "EMPTY", "msg": "答案内容为空，无法回答用户"})
            suggestion = "补充完整答案或暂时下架，避免空答案被检索命中"
            return {"quality": "poor", "issues": issues, "suggestion": suggestion}

        if _is_deflection(answer):
            issues.append({"type": "NON_ANSWER", "msg": "答案属于推诿/非正面回答：" + answer[:40]})
            suggestion = "改为正面说明边界（如本店不处理支付密码，请前往对应支付平台找回）并补充可引导的入口"

        if _is_off_topic(question, answer):
            issues.append({"type": "OFF_TOPIC", "msg": "答案似乎未正面回应问题中的核心业务点"})
            if not suggestion:
                suggestion = "重写答案，确保覆盖问题核心业务点"

        quality = "poor" if issues else "good"
        if quality == "good":
            suggestion = "内容基本切题，建议定期复核是否随业务规则更新"
        return {"quality": quality, "issues": issues, "suggestion": suggestion}

    def _real_analyze(self, entry):
        prompt = (
            "你是知识库质检员。判断以下 FAQ 条目是否有问题（答案为空/答非所问/推诿/过时/与事实矛盾）。"
            "仅返回 JSON：{\"quality\":\"good|poor\",\"issues\":[{\"type\":\"EMPTY|NON_ANSWER|OFF_TOPIC|OUTDATED\",\"msg\":\"...\"}],\"suggestion\":\"...\"}\n"
            f"条目：{json.dumps(entry, ensure_ascii=False)}"
        )
        data = json.dumps({
            "model": config.LLM_MODEL,
            "messages": [{"role": "user", "content": prompt}],
            "temperature": 0.0,
        }).encode("utf-8")
        req = urllib.request.Request(
            config.LLM_BASE_URL.rstrip("/") + "/chat/completions",
            data=data,
            headers={
                "Content-Type": "application/json",
                "Authorization": f"Bearer {config.LLM_API_KEY}",
            },
        )
        with urllib.request.urlopen(req, timeout=30) as resp:
            raw = json.loads(resp.read().decode("utf-8"))
        content = raw["choices"][0]["message"]["content"].strip()
        try:
            return json.loads(content)
        except json.JSONDecodeError:
            return {"quality": "unknown", "issues": [], "suggestion": content}

    # ---------- 重复条目聚类（语义相似度） ----------
    def find_duplicate_groups(self, entries, threshold=0.45):
        """返回 [[id,id,...], ...] 重复组。用字符 bigram Jaccard，并排除互斥实体词对。"""
        n = len(entries)
        groups = []
        used = set()
        for i in range(n):
            if entries[i]["id"] in used:
                continue
            qi = entries[i]["question"]
            group = [entries[i]["id"]]
            for j in range(i + 1, n):
                if entries[j]["id"] in used:
                    continue
                qj = entries[j]["question"]
                if _mutually_exclusive(qi, qj):
                    continue  # 在线客服 vs 电话客服 等属不同主题，不重复
                sim = _jaccard(qi, qj)
                if sim >= threshold:
                    group.append(entries[j]["id"])
            if len(group) > 1:
                for gid in group:
                    used.add(gid)
                groups.append(group)
        return groups

    # ---------- 跨条目冲突判定 ----------
    def find_conflicts_in_group(self, group_entries):
        """同一重复组内，若成员答案差异较大（同问不同答）则判定为冲突。"""
        answers = [e.get("answer", "") or "" for e in group_entries]
        if len(answers) < 2:
            return False
        sims = []
        for a in range(len(answers)):
            for b in range(a + 1, len(answers)):
                sims.append(_jaccard(answers[a], answers[b]))
        avg = sum(sims) / len(sims) if sims else 1.0
        # 答案平均相似度低，说明同一问题给出不一致答案 → 矛盾
        return avg < 0.35
