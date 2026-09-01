# 知识库体检工具（KB Health Check）

对智能客服知识库做一次"体检"：自动扫描 FAQ 条目，标记有问题的条目并说明具体问题，给出治理建议，输出可交付业务方的治理报告。

> 本项目纯 Python 标准库实现，**零第三方依赖**，开箱即用（mock 模式无需任何 API Key）。

## 一、问题分类体系

依据知识库数据与业务规则摘要，定义 **6 类问题**（另含 1 个辅助类）：

| 类型 | 名称 | 含义 | 影响 | 严重度 |
|------|------|------|------|--------|
| `OUTDATED` | 内容过时 | 答案与当前业务规则矛盾（规则已更新但条目未同步） | 用户得到与现行规则不符的信息，可能导致错误下单/退货纠纷 | high |
| `CONFLICT` | 条目矛盾 | 不同条目之间互相矛盾（同问不同答） | 同一问题出现互相矛盾的答案，用户无所适从 | high |
| `DUPLICATE` | 条目重复 | 问题相同或高度相似，存在冗余 | 增加维护成本，且易因不同步产生不一致说法 | medium |
| `EMPTY` | 内容缺失 | 答案为空 | 被命中后无法回答，直接造成体验断裂 | high |
| `NON_ANSWER` | 非有效回答 | 推诿/不正面回答（"我们不管理"等） | 显得不专业，未给出可用引导 | medium |
| `COVERAGE_GAP` | 覆盖缺失 | 业务规则要求但 KB 无条目覆盖 | 用户相关问题命中不到答案 | medium |
| `OFF_TOPIC` | 答非所问（辅助） | 答案未正面回应问题核心 | 未正面解决用户问题 | medium |

> 一条目可同时存在多个问题（如 KB039 既是"内容过时"又与 KB001"重复/矛盾"）。

## 二、检测方法

检测流程分 5 步，"规则校验"为主、"LLM 语义质检"为辅：

```
load_kb → ①规则校验(OUTDATED) → ②空内容(EMPTY) → ③LLM语义质检(NON_ANSWER/OFF_TOPIC)
        → ④重复聚类+组内冲突(DUPLICATE/CONFLICT) → ⑤覆盖缺口(COVERAGE_GAP) → 报告
```

1. **规则校验（确定性，主力）**
   - `business_rules.py` 把 `task6_business_context.md` 提炼为结构化"事实规则"：每条规则含 `match` 关键词（定位相关条目）+ `violations` 正则（识别与规则矛盾的说法）+ 正确规则描述。
   - 命中即产生 `OUTDATED` 问题，并附"证据（命中片段）+ 正确规则 + 改正建议"。
   - 例：KB005 称"48 小时内发货、顺丰快递"，规则为"24 小时、中通/韵达/圆通" → 标记 2 条 OUTDATED。

2. **空内容检测**：`answer` 为空 → `EMPTY`。

3. **LLM 语义质检（mock / real 双模式）**
   - `llm_client.py` 提供 `LLMClient`，`analyze_entry()` 做非有效回答（推诿）与答非所问判定。
   - **mock 模式**：纯本地启发式——推诿关键词命中 + 答案长度/关键业务词覆盖度（保守判定，长答案不误判）。
   - **real 模式**：调用 OpenAI 兼容 `/chat/completions`，返回结构化 JSON。

4. **重复聚类 + 组内冲突**
   - 用字符 bigram + Jaccard 相似度聚类（阈值 0.45），并用"互斥实体词对"（在线 vs 电话、电子 vs 纸质、退货 vs 换货）排除不同主题。
   - 组内答案相似度过低（同问不同答）→ `CONFLICT`。

5. **覆盖缺口**：`COVERAGE_REQUIREMENTS` 列出业务规则要求覆盖的主题（如邮件客服），KB 无任何条目命中关键词 → `COVERAGE_GAP`。

## 三、治理建议逻辑

对每类问题给出**具体动作**（修改 / 合并 / 删除 / 新增 / 补全），并按"严重度 + 影响面"排优先级：

- **立即修复（high）**：内容过时类（直接误导决策）+ 条目矛盾类 → 按业务规则更正/合并为单一权威答案。
- **尽快补全（high/medium）**：内容缺失（空答案）→ 补全或先下架。
- **优化治理（medium）**：非有效回答改写、覆盖缺失新增条目、重复条目合并去重。
- **长效机制**：设立知识库 owner、接入发布流水线、季度体检跟踪趋势。

报告 `output/governance_report.md` 含：总览、分类体系、类型分布、重复组、逐条目问题与建议、优先级、治理动作汇总。

## 四、AI 工具使用情况

| 环节 | 是否用 AI | 说明 |
|------|-----------|------|
| 规则校验（主力） | 否 | 确定性正则，基于业务规则事实，结果可解释、零成本 |
| 语义质检（推诿/答非所问） | 是（mock/real 双模式） | mock 为本地启发式；`LLM_MODE=real` 可接真实 LLM |
| 重复/冲突检测 | 是（本地算法） | 字符 bigram + Jaccard，模拟 LLM 语义相似判断 |
| 覆盖缺口 | 否 | 关键词命中判定 |
| 报告生成 | 否 | 模板化汇总 |

**默认 mock 模式**：无需 API Key 即可完整运行，结果稳定可复现。  
**切真实 LLM**：设置环境变量后即可，用于做更细的语义判定（如模糊答非所问）。

## 五、运行结果摘要（最近一次体检）

```
知识库条目总数    : 40
存在问题的条目数  : 19 (47.5%)
问题实例总数      : 29（含一条目多问题）
重复组数          : 2  (KB001/KB039、KB005/KB020)

问题类型分布:
  OUTDATED     内容过时    x19  (12 条目)
  DUPLICATE    条目重复    x4   (4 条目)
  CONFLICT     条目矛盾    x2   (2 条目)
  EMPTY        内容缺失    x2   (2 条目)
  COVERAGE_GAP 覆盖缺失    x1
  NON_ANSWER   非有效回答  x1   (1 条目)
```

典型问题条目：KB002(退货运费说法错误)、KB005/KB006(物流过时)、KB008(货到付款已停)、KB010/KB011(发票政策过时)、KB012(会员门槛错误)、KB014/KB015(优惠券过时)、KB016(客服时间错误)、KB032/KB037(空答案)、KB039(退货政策矛盾+重复)。

## 六、快速开始

```bash
# 1. 进入项目目录
cd TestCase/AI_DEBUG/kb_health_check

# 2. mock 模式运行（默认，零依赖）
python run.py

# 3.（可选）真实 LLM 模式
#    Windows PowerShell:
$env:LLM_MODE="real"; $env:LLM_BASE_URL="https://api.openai.com/v1"
$env:LLM_API_KEY="sk-xxx"; $env:LLM_MODEL="gpt-4o-mini"
python run.py
```

输出文件（`output/` 目录）：
- `governance_report.md` —— 交付业务方的治理报告
- `problem_entries.json` —— 结构化问题清单（程序可读）
- `problem_entries.csv` —— 问题清单表格（Excel 可读）

## 七、目录结构

```
kb_health_check/
├── config.py             # 路径与 LLM 模式配置
├── business_rules.py     # 业务规则结构化（事实规则 + 违规模式 + 覆盖要求）
├── llm_client.py         # LLM 客户端（mock + real 双模式 + 重复/冲突算法）
├── detector.py           # 检测引擎（规则/空/语义/重复/冲突/覆盖）
├── report_generator.py   # 报告生成（Markdown + JSON + CSV）
├── run.py                # 入口
├── data/
│   ├── task6_kb_articles.json
│   └── task6_business_context.md
└── output/
    ├── governance_report.md
    ├── problem_entries.json
    └── problem_entries.csv
```

## 八、截图说明

- **开发过程截图**：IDE 中可见 `detector.py`/`business_rules.py`/`llm_client.py` 等模块的开发与编辑。
- **运行结果截图**：终端执行 `python run.py` 后的摘要输出（见第五节）与 `output/governance_report.md` 内容。
