# -*- coding: utf-8 -*-
"""配置项：数据/输出路径、LLM 模式开关。"""
import os

# 项目根目录（本文件所在目录）
BASE_DIR = os.path.dirname(os.path.abspath(__file__))

# 数据文件
DATA_DIR = os.path.join(BASE_DIR, "data")
KB_ARTICLES_PATH = os.path.join(DATA_DIR, "task6_kb_articles.json")
BUSINESS_CONTEXT_PATH = os.path.join(DATA_DIR, "task6_business_context.md")

# 输出目录
OUTPUT_DIR = os.path.join(BASE_DIR, "output")

# LLM 模式：mock / real
# - mock:  使用本地启发式模拟 LLM 输出，无需 API Key，可离线运行
# - real:  调用真实 OpenAI 兼容接口（需设置 LLM_API_KEY / LLM_BASE_URL / LLM_MODEL）
LLM_MODE = os.environ.get("LLM_MODE", "mock")

# 真实模式参数（仅在 LLM_MODE=real 时使用）
LLM_BASE_URL = os.environ.get("LLM_BASE_URL", "https://api.openai.com/v1")
LLM_API_KEY = os.environ.get("LLM_API_KEY", "")
LLM_MODEL = os.environ.get("LLM_MODEL", "gpt-4o-mini")
