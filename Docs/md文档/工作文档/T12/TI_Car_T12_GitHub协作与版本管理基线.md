# TI_Car T12 GitHub 协作与版本管理基线

更新时间：2026-07-04

## 1. 任务结论

本轮 T12 已完成本地 Git 基线搭建：确认项目原本不是 Git 仓库，新增 `.gitignore` 和 `.gitattributes`，初始化本地仓库，并给出 GitHub 远程仓库与多人协作流程建议。

本轮没有创建 GitHub 远程仓库，原因是当前机器未检测到可用 `gh` 命令，且仓库名、账号和可见性需要用户确认后再执行。

## 2. 当前本地状态

- 根目录：`D:\01_Workspace\12_Dev_Projects\AllCode\TI\TI_Car`
- 本地 Git：已初始化，默认分支建议使用 `main`
- 远程仓库：暂未配置
- GitHub CLI：当前不可用或未安装
- 本轮未修改业务代码、`.syscfg`、SysConfig 生成文件和 CCS 工程逻辑

## 3. 应纳入版本管理的内容

必须纳入：

- 根目录协作文件：`AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`INBOX.md`、`OUTBOX.md`
- 自写源码：`Users/`
- 当前 CCS 主工程：`empty_mspm0g3507_nortos_ticlang/`
- 当前 SysConfig 源文件：`empty_mspm0g3507_nortos_ticlang/empty_mspm0g3507.syscfg`
- CCS 工程元数据：`.project`、`.cproject`、`.ccsproject`、`.settings/`、`.clangd`
- 调试目标配置：`empty_mspm0g3507_nortos_ticlang/targetConfigs/`
- 项目工作文档：`Docs/md文档/`
- 小体积且确实必要的 PCB、赛题、引脚图等项目资料

可以纳入但需谨慎：

- `Docs/官方硬件驱动文件/` 中的参考源码和说明文档
- 第三方示例源码，只能作为资料留存，不能直接参与当前 CCS 构建
- 大体积资料需要先确认版权、必要性和体积影响

不应纳入：

- `empty_mspm0g3507_nortos_ticlang/Debug/`
- 编译产物：`.o`、`.d`、`.map`、`.out`、`.elf`、`.hex`、`.bin`
- 第三方预编译库：`.lib`、`.a`，除非明确评审并确认当前工程必须依赖
- IDE 临时缓存、日志、备份文件和本地环境文件
- `.pem`、`.key`、`.p12` 等密钥或签名文件
- 未整理的压缩包：`.zip`、`.rar`、`.7z`、`.tar.gz`
- 当前暂定为 AI 工作站模板的 `MCP/`、`Projects/`、`Rules/`、`Skills/`、`WorkFlow/`

## 4. 建议的 GitHub 仓库设置

- 仓库名：`TI_Car`
- 默认分支：`main`
- 可见性：建议先设为 Private；比赛阶段、队友代码和硬件资料未梳理清楚前不建议公开
- 远程名：`origin`
- 保护策略：`main` 禁止直接推送，功能开发走分支和 Pull Request

用户确认 GitHub 账号、仓库名和可见性后，可执行：

```powershell
git remote add origin git@github.com:<owner>/TI_Car.git
git push -u origin main
```

如果使用 HTTPS：

```powershell
git remote add origin https://github.com/<owner>/TI_Car.git
git push -u origin main
```

## 5. 分支策略

分支命名建议：

- `main`：稳定基线，只放已验收代码和文档
- `feature/T3-servo`
- `feature/T5-maixcam`
- `feature/T9-navigation`
- `docs/T12-git-baseline`
- `fix/<short-topic>`

规则：

- 一个执行对话或一个开发者一次只认领一个任务编号
- 涉及 `.syscfg`、CCS 工程配置、SysConfig 生成链路的任务必须串行
- 不在功能分支里顺手整理无关目录
- 合并前用 `git status --short` 和 `git diff --stat` 确认变更范围

## 6. 提交信息规范

建议格式：

```text
T12: establish git collaboration baseline
T3: add servo driver interface
T5: document maixcam uart frame parser
docs: update board smoke test checklist
fix: clamp motor speed command range
```

要求：

- 标题不超过 72 字符
- 能带任务编号就带任务编号
- 一次提交只表达一个主题
- 不提交纯构建产物变化

## 7. PR / 合并流程

建议流程：

1. 从 `main` 拉最新代码
2. 新建任务分支
3. 完成任务范围内修改
4. 本地检查忽略规则和差异范围
5. 提交并推送分支
6. 创建 PR，说明任务编号、修改文件、硬件资源占用、验证结果和遗留风险
7. 至少一人检查后合并

PR 描述模板：

```markdown
## 任务

- 编号：
- 目标：

## 修改

-

## 硬件资源

-

## 验证

-

## 风险

-
```

## 8. 首次提交建议

首次提交建议只做版本管理基线和当前已完成工程状态归档：

```powershell
git add .gitignore .gitattributes AGENTS.md CONTEXT.md TASKS.md INBOX.md OUTBOX.md Users empty_mspm0g3507_nortos_ticlang Docs/md文档
git status --short
git commit -m "T12: establish git collaboration baseline"
```

是否纳入 `Docs/官方硬件驱动文件/` 建议单独决策。该目录中已经发现大体积压缩包、编译产物、固件二进制、第三方预编译库和示例 `.pem` 密钥，当前 `.gitignore` 会默认阻止这些高风险文件被提交。

## 9. 常用检查命令

```powershell
git status --short
git diff --stat
git check-ignore -v empty_mspm0g3507_nortos_ticlang/Debug/empty_mspm0g3507_nortos_ticlang.out
git check-ignore -v "Docs/官方硬件驱动文件/驱动板闭环固件及说明 (1)/驱动板闭环例程/source/third_party/mcuboot/root-ec-p256.pem"
git ls-files
```

## 10. 后续待用户确认

- GitHub 账号或组织名
- 仓库名是否采用 `TI_Car`
- 仓库可见性是否采用 Private
- 是否安装 GitHub CLI，或直接在网页创建空仓库
- `Docs/官方硬件驱动文件/` 是否整体保留在 Git，还是只保留索引说明与关键小文件
