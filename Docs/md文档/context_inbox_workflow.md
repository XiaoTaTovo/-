# Context / INBOX / OUTBOX 工作流

## 文件职责

- `CONTEXT.md`：记录项目长期事实、当前工程基线和已吸收的重要结论。
- `TASKS.md`：记录任务编号、依赖关系、冲突边界和总体看板。
- `OUTBOX.md`：主控对话下发任务卡，执行对话只能领取一个明确任务。
- `INBOX.md`：执行对话完成或阻塞后回写 5-8 条摘要，等待主控吸收。
- `Docs/md文档/TI_Car_工作流与目录架构规范.md`：记录目录职责、主工程入口、资料区/源码区边界。
- `Docs/md文档/TI_Car_目录文件初步理解.md`：记录当前文件夹和关键文件用途。

## 主控对话流程

1. 开始时读取 `AGENTS.md`、`CONTEXT.md`、`TASKS.md`、`INBOX.md`、`OUTBOX.md`。
2. 必要时读取 `Docs/md文档/TI_Car_工作流与目录架构规范.md` 和 `Docs/md文档/TI_Car_目录文件初步理解.md`。
3. 吸收 `INBOX.md` 的未处理内容。
4. 根据结果更新 `CONTEXT.md`、`TASKS.md` 和 `OUTBOX.md`。
5. 只在 `OUTBOX.md` 中下发任务卡，不在聊天中堆长任务全文。
6. 给用户输出短启动口令和当前调度判断。

## 执行对话流程

1. 读取核心文件。
2. 从 `OUTBOX.md` 领取一个任务编号。
3. 若任务涉及目录、源码或资料迁移，读取 `Docs/md文档/TI_Car_工作流与目录架构规范.md` 和 `Docs/md文档/TI_Car_目录文件初步理解.md`。
4. 严格按任务卡边界执行。
5. 完成后向 `INBOX.md` 追加 5-8 条摘要。
6. 不自行扩大范围，不抢占其他任务卡。
