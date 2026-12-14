# 任务跟踪

每个功能在 `.scratch/<feature-slug>/` 下维护一份需求文档和一组实现任务。

- 需求文档为 `.scratch/<feature-slug>/PRD.md`。
- 实现任务为 `.scratch/<feature-slug>/issues/<NN>-<slug>.md`，从 `01` 开始编号。
- 用任务文件顶部的 `Status:` 行记录分诊状态，取值见 [分诊标签](triage-labels.md)。
- 评论追加到任务文件末尾的 `## Comments` 下。

发布时创建对应的本地文件。读取任务时按用户给出的路径或当前功能下的编号定位文件。
