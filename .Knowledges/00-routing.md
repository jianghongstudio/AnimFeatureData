# 问题路由

> **角色**：按任务 / 症状导向正确知识文档。  
> **何时阅读**：不确定该打开哪篇文档时。  
> **相关文档**：[README.md](../README.md)、[91-ai-maintenance.md](91-ai-maintenance.md)  
> **最后更新**：2026-07-20

## 按任务

| 任务 | 优先打开 | 可能还需要 |
|------|----------|------------|
| 理解插件做什么 / 命名约定 / 模块边界 | [README.md](../README.md)、[01-overview.md](01-overview.md) | [02-glossary.md](02-glossary.md) |
| 查术语 | [02-glossary.md](02-glossary.md) | — |
| 改 Register / Init / GetFeatureDataPtr / 槽表 / 派生 | [10-runtime.md](10-runtime.md) | [01-overview.md](01-overview.md) |
| 改 AnimNode Tag 三入口 / RegisterAnimNodeFunction | [10-runtime.md](10-runtime.md)、[01-overview.md](01-overview.md)、README「AnimNodeFunction」 | — |
| 查 GC / 指针生命周期 / 线程 | [10-runtime.md](10-runtime.md) | README「UE 知识点」 |
| 改 AnimBP 镜像 Sync / 编译触发 | [20-editor-sync.md](20-editor-sync.md) | [01-overview.md](01-overview.md) |
| 接入新 AnimInstance / 新 Feature Struct / 派生扩展 | [01-overview.md](01-overview.md)、[10-runtime.md](10-runtime.md) | README |
| 同步知识库 | [91-ai-maintenance.md](91-ai-maintenance.md) | README |

## 按症状

| 症状 | 可能原因 | 文档 |
|------|----------|------|
| `GetFeatureDataPtr` 为 null | 未 Init；类型未 Register；Struct 名与镜像不一致 | [10-runtime.md](10-runtime.md) |
| `GetPtr<Ex>` null / 升级被拒 | Default 只挂了 Base External；应改 Default 挂 Ex | [10-runtime.md](10-runtime.md) |
| C++ 有数据但 AnimBP 读不到 | 未进 `DefaultFeatureDataTypes`；未 Sync/编译；走了 Owned 而非 External | [20-editor-sync.md](20-editor-sync.md)、[10-runtime.md](10-runtime.md) |
| 改 DefaultTypes 后镜像未更新 | Sync 未 Mark；编译中延迟 Mark 失败（已加重试） | [20-editor-sync.md](20-editor-sync.md) |
| Properties 里没有 FeatureData 项 | 镜像变量未生成或未编译 | [20-editor-sync.md](20-editor-sync.md) |
| AnimNode 回调不触发 | Tag 不一致；未 Register；AnimBP Functions 未绑三入口；未编译 | README「AnimNodeFunction」、[10-runtime.md](10-runtime.md) |
| 担心 UObject 被 GC | 先确认 Struct 字段为 UPROPERTY；再看双槽 GC 说明 | [10-runtime.md](10-runtime.md) |
