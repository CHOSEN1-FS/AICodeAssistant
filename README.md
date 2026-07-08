# AI 代码助手 (AI Code Assistant)

基于 **Qt 6** 与 **C++17** 的桌面端 AI 编程助手，集成多轮对话、本地代码 RAG 检索与 MCP 工具调用。

---

## 功能概览

| 模块 | 说明 |
|------|------|
| 多轮对话 | 接入 DeepSeek Chat API，支持 SSE 流式输出 |
| 会话管理 | 新建 / 切换 / 删除会话，历史记录持久化到 SQLite |
| Markdown 渲染 | 标题、列表、引用、代码块；语法高亮；支持选中复制 |
| 项目文件浏览 | 扫描目录树，双击文件可发送给 AI 分析 |
| RAG 代码检索 | 代码分块 → 向量化 → 语义检索 → 注入 Prompt |
| 离线降级 | 未配置 Embedding Key 时自动使用 BM25 关键词检索 |
| MCP 工具协议 | JSON-RPC over stdio，可扩展文件操作、编译、Git 等工具 |

### 界面特点

- 浅色马卡龙主题（米白 + 浅绿点缀）
- 用户消息浅蓝气泡，AI 消息奶油黄气泡
- 对话区无滚动条干扰，支持鼠标滚轮浏览
- 消息内容支持拖选、双击选词、`Ctrl+C` 复制

---

## 技术栈

| 层次 | 技术 |
|------|------|
| UI | Qt 6 Widgets（无 QML） |
| 语言 | C++17 |
| 构建 | **qmake**（`AICodeAssistant.pro`，推荐） |
| 对话 API | [DeepSeek Chat](https://platform.deepseek.com/) |
| Embedding API | [SiliconFlow](https://cloud.siliconflow.cn/)（`BAAI/bge-m3`，可选） |
| 数据库 | SQLite（`Qt::Sql`） |
| 工具协议 | [MCP](https://modelcontextprotocol.io/)（stdio） |
| 第三方 C++ 库 | 无（仅依赖 Qt 模块） |

**Qt 模块：** `Core` `Gui` `Widgets` `Network` `Sql`

> `CMakeLists.txt` 存在但**未与主工程同步**（仍指向 Qt5，且缺少 RAG/MCP 等源文件）。日常开发请使用 `AICodeAssistant.pro`。

---

## 项目结构

```
AICodeAssistant/
├── AICodeAssistant.pro      # 主构建文件（推荐）
├── CMakeLists.txt           # 备用（不完整，待更新）
├── README.md
├── .gitignore
├── docs/                    # 设计文档
│   ├── 可行性报告.md
│   └── 执行计划.md
├── resources/
│   ├── resources.qrc
│   └── styles/style.qss     # 全局 QSS 主题
└── src/
    ├── main.cpp
    ├── core/                # 业务逻辑
    │   ├── AIService.*          # DeepSeek 对话与流式请求
    │   ├── SSEClient.*          # SSE 解析
    │   ├── CodeSplitter.*       # 按函数/类切分代码块
    │   ├── EmbeddingClient.*    # SiliconFlow 向量化 + BM25 降级
    │   ├── VectorStore.*        # 内存向量索引与相似度检索
    │   ├── RAGService.*         # RAG 编排（索引 + 检索）
    │   ├── MCPClient.*          # MCP JSON-RPC 客户端
    │   ├── MCPServerManager.*   # MCP 子进程管理
    │   ├── FileIndexer.*        # 后台目录扫描
    │   ├── DatabaseManager.*    # SQLite 持久化
    │   ├── Message.*            # 消息模型
    │   └── ChatSession.*        # 会话模型
    ├── ui/                    # 界面层
    │   ├── MainWindow.*         # 主窗口与业务编排
    │   ├── ChatWidget.*         # 聊天区、输入框、欢迎页
    │   ├── ChatScrollPanel.*    # 自定义滚动容器（无滚动条）
    │   ├── ChatBubble.*         # 消息气泡
    │   ├── DocumentViewWidget.* # 可复制的文档渲染控件
    │   ├── SessionListWidget.*  # 会话历史侧栏
    │   ├── FileTreeWidget.*     # 文件树
    │   ├── MarkdownRenderer.*   # Markdown → HTML
    │   ├── CodeHighlighter.*    # 代码语法高亮
    │   └── SettingsDialog.*     # API Key 与模型设置
    └── utils/
        └── ThemeManager.*       # 加载 QSS 主题
```

---

## 架构说明

### 对话与 RAG 数据流

```
用户提问
  │
  ├─ RAGService::retrieveContext(query)     [已索引项目时]
  │   ├─ 有 SiliconFlow Key → Embedding → 向量检索 Top-5
  │   └─ 无 Key → BM25 关键词检索（离线）
  │
  ├─ 检索结果注入 System Prompt
  │
  ├─ AIService → DeepSeek Chat API（SSE 流式）
  │
  └─ 若回复含 <tool_call>…</tool_call>
        → MCPClient → MCP Server → 结果回注
```

### 为何使用两个 API？

DeepSeek **不提供** Embeddings 接口。代码向量化使用 SiliconFlow 的免费 `BAAI/bge-m3` 模型；DeepSeek Key **仅用于对话与分析**，两者计费独立。

### RAG 索引流程

1. 用户在「文件」页选择项目目录，点击「索引项目」
2. `CodeSplitter` 按函数/类切块，保留文件路径与行号
3. `EmbeddingClient` 批量向量化（或 BM25 建索引）
4. `VectorStore` 存入内存，供后续检索

> **注意：** 当前向量索引保存在内存中，**重启应用后需重新索引**。

---

## 环境要求

- **Qt 6.5+**（已在 Qt 6.11.1 + MinGW 64-bit 下验证）
- **C++17** 编译器（MinGW 64-bit 或 MSVC 2022）
- 网络访问（调用 DeepSeek / SiliconFlow API）
- Windows / Linux / macOS（Qt 跨平台，主要在 Windows 开发与测试）

---

## 构建与运行

### 方式一：Qt Creator（推荐）

1. 用 Qt Creator 打开 `AICodeAssistant.pro`
2. 选择 Kit（例如 Desktop Qt 6.x MinGW 64-bit）
3. 构建 → 运行

### 方式二：命令行

```bash
cd AICodeAssistant
mkdir build && cd build
qmake ../AICodeAssistant.pro
mingw32-make -j8        # Windows MinGW
# 或 nmake / jom         # MSVC

# 可执行文件
./debug/AICodeAssistant.exe      # Debug
./release/AICodeAssistant.exe    # Release
```

---

## 配置说明

### 1. API Key

| 用途 | 服务商 | 是否必须 | 获取方式 |
|------|--------|----------|----------|
| 对话问答 | DeepSeek | **是** | [platform.deepseek.com](https://platform.deepseek.com/) |
| 代码向量化 | SiliconFlow | 否（可 BM25 降级） | [cloud.siliconflow.cn](https://cloud.siliconflow.cn/) |

启动后：**工具 → 设置**，填入 Key 并保存。设置写入本地 SQLite，路径通常为：

```
%APPDATA%/AICodeAssistant/ai_assistant.db    # Windows
~/.local/share/AICodeAssistant/              # Linux（因平台而异）
```

### 2. API Key 的三种配置方式（任选其一）

| 方式 | 适用场景 | 是否进 Git |
|------|----------|------------|
| **程序内设置** | 日常使用（推荐） | 否，存在本地 SQLite |
| **`config.local.h`** | 本地开发默认值 | 否，已 gitignore |
| **留空** | 首次使用 / 开源用户 | — |

**推荐工作流：**

1. **首次开发**：复制模板并填入 Key（只需一次）
   ```bash
   cp src/config.local.h.example src/config.local.h
   # 编辑 config.local.h 填入 Key
   ```
2. **或在程序内**：工具 → 设置 → 保存（写入 `%APPDATA%/AICodeAssistant/ai_assistant.db`）
3. **之后每次调试**：直接编译运行，**无需再改任何文件**
4. **上传 GitHub**：`git push` 即可，`config.local.h` 和数据库都不会被提交

> `config.local.h` 仅在数据库里没有 Key 时作为兜底；一旦在设置里保存过，以数据库为准。

### 3. 默认 Key（已废弃写在源码里）

请勿再把 Key 写进 `MainWindow.h`。开发用 `src/config.local.h`，该文件已在 `.gitignore` 中。

```cpp
// src/config.local.h.example（仓库内模板，Key 为空）
#define DEFAULT_API_KEY ""
#define DEFAULT_EMBEDDING_API_KEY ""
```

### 4. 支持的对话模型

- `deepseek-chat`（默认）
- `deepseek-reasoner`
- `deepseek-coder`

### 5. MCP 服务器

MCP 配置保存在数据库 `settings` 表的 `mcp_servers` 字段（JSON 数组）。当前**无图形化配置界面**，需自行写入配置或扩展设置页。单条配置示例：

```json
{
  "name": "my-tools",
  "command": "path/to/mcp-server",
  "args": [],
  "autoStart": true
}
```

---

## 使用说明

1. **对话**：左侧「对话」页新建会话，输入问题，`Enter` 发送，`Shift+Enter` 换行
2. **分析文件**：「文件」页选择目录 → 浏览文件树 → 双击文件发送到对话
3. **RAG 检索**：索引项目后，针对代码库提问，AI 可引用文件路径与行号
4. **复制内容**：在消息或代码块中拖选文字，`Ctrl+C` 或右键复制

---

## 本地数据

| 数据 | 存储位置 | 说明 |
|------|----------|------|
| 会话与消息 | SQLite `sessions` / `messages` | 自动保存 |
| 用户设置 | SQLite `settings` | API Key、模型等 |
| RAG 向量索引 | 内存 | 重启后需重新索引 |

---

## 已知限制

- RAG 向量索引未持久化到磁盘（`VectorStore::save/load` 尚未接入主流程）
- 设置中的「最大 Token」暂未传入 `AIService`（代码内固定 `max_tokens: 4096`）
- MCP 服务器配置无 UI，`saveMCPServers()` 尚未在界面中调用
- `CMakeLists.txt` 与 `.pro` 不同步，CMake 构建不完整
- `setup_ssl.bat` 与 `openssl-*` 目录为 Qt5 时代遗留，Qt 6 通常无需 OpenSSL DLL

---

## 上传 GitHub 前的检查清单

- [ ] 确认 `src/config.local.h` 未被 git 跟踪（应在 `.gitignore` 中）
- [ ] 确认 `.gitignore` 已生效（勿提交 `build/`、`*.pro.user`、`*.db`）
- [ ] 选择并添加 `LICENSE` 文件（**只需做一次**）
- [ ] 补充截图到 `docs/screenshots/`（可选）
- [ ] 检查 `docs/` 内文档是否含敏感信息

> 日常调试和 `git push` **不需要**反复删改 Key 或许可证。

---

## 相关文档

- [docs/可行性报告.md](docs/可行性报告.md) — 功能可行性分析与实现状态
- [docs/执行计划.md](docs/执行计划.md) — 模块划分与数据流记录

---

## 许可证

尚未指定开源许可证。发布前请补充 `LICENSE` 文件。

---

## 致谢

- [DeepSeek](https://www.deepseek.com/) — 对话大模型 API
- [SiliconFlow](https://siliconflow.cn/) — Embedding 推理服务
- [Model Context Protocol](https://modelcontextprotocol.io/) — 工具调用协议
- [Qt](https://www.qt.io/) — 跨平台 UI 框架
