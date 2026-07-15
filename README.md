# AnimFeatureData

> **角色**：AnimInstance 可拔插功能数据（Feature Data）插件索引。
> **何时阅读**：接入 FeatureData、改 Slot/Sync/Binding 时。
> **相关文档**：[.Knowledges/01-overview.md](.Knowledges/01-overview.md)
> **最后更新**：2026-07-16

## 要解决什么

- **功能可拔，数据跟着走**：玩法 Struct 挂在类型槽上，不焊死在核心 AnimInstance 成员里
- **玩法不穿透核心类**：State / Feature 自带数据；核心只认泛型槽 + 可选 AnimBP 整包镜像 Fast Path

## 模块

| 模块 | 类型 | 职责 |
|------|------|------|
| `AnimFeatureData` | Runtime | `IAnimFeatureDataInterface`、`UAnimInstance_FeatureData`、Slot/Access |
| `AnimFeatureDataUncooked` | UncookedOnly | Extension Sync、Pin Binding、Property Access 菜单 |

## 改造状态

| 阶段 | 状态 |
|------|------|
| 从 AnimStateMachine 拆出泛型内核 | 已落地 |
| 删除 ASM Subsystem / 迁移临时代码 | 已完成 |
| 由 AnimSharedMemory 更名为 AnimFeatureData | 已完成 |

领域类型（如 `FAnimLocomotionContext`）仍在 **AnimStateMachine**。
