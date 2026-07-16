# FeatureData 概览

> **角色**：可拔插功能数据 + AnimBP 整包镜像 Fast Path（原 SharedMemory 更名）。
> **何时阅读**：改 Register / Sync / AnimBP 镜像绑定。
> **相关源码**：`AnimFeatureDataSlot.h`、`AnimInstance_FeatureData.h`、`AnimBlueprintExtension_FeatureData.*`
> **最后更新**：2026-07-16

## 要解决什么

| 问题 | 做法 |
|------|------|
| 功能可拔、数据不可拔 | 数据以 `UScriptStruct` 槽存在，随 Feature Register |
| 玩法穿透核心类 | 核心 AnimInstance 不堆玩法成员；经 `IAnimFeatureDataInterface` 访问 |

## 模型

`TMap<UScriptStruct*, FAnimFeatureDataSlot>`：Register **始终入表**。

| 槽 | 条件 | 内存 |
|----|------|------|
| External | 有 `AnimFeatureData_*` 整包 UPROPERTY | `ExternalProperty` |
| Owned | 无对应属性 | `OwnedData`（FInstancedStruct） |

`GetFeatureDataPtr` → 槽 `GetMemory(this)`。无每帧拷贝、无 AnimSubsystem。

## 生命周期（基类自管）

| 时机 | 行为 |
|------|------|
| `NativeInitializeAnimation` | `InitFeatureData()`（按 `DefaultFeatureDataTypes` Register） |
| `NativeUninitializeAnimation` | `ResetFeatureData()` |

子类（如 `UAnimInstance_SM`）**不要**再手动 Init/Reset；只配置 `DefaultFeatureDataTypes` / 额外 `RegisterFeatureData`。

## 配置与 Sync

- `DefaultFeatureDataTypes`（`UAnimInstance_FeatureData`）
- `SyncFeatureDataVariables`：Class Defaults 变更 / `HandleBeginCompilation` / PreCompile
- AnimBP 绑定：标准 Properties / Property Access，路径为镜像变量 `AnimFeatureData_*` 及其字段

## 接入

1. AnimInstance 继承 `UAnimInstance_FeatureData`（或自行实现 `IAnimFeatureDataInterface`）
2. 配置 `DefaultFeatureDataTypes`（构造或 Class Defaults）
3. 依赖本插件；AnimBP 由 Uncooked 模块自动挂 Extension
