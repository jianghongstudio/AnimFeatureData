# FeatureData 概览

> **角色**：可拔插功能数据 + AnimBP 整包镜像 Fast Path（原 SharedMemory 更名）。  
> **何时阅读**：改 Register / Sync / 接入新类型。  
> **相关源码**：`AnimFeatureDataSlot.h`、`AnimInstance_FeatureData.*`、`AnimBlueprintExtension_FeatureData.*`  
> **相关文档**：[00-routing.md](00-routing.md)、[10-runtime.md](10-runtime.md)、[20-editor-sync.md](20-editor-sync.md)  
> **最后更新**：2026-07-16

## 要解决什么

| 问题 | 做法 |
|------|------|
| 功能可拔、数据不可拔 | 数据以 `UScriptStruct` 槽存在，随 Register 入表 |
| 玩法穿透核心 AnimInstance | 核心不堆玩法成员；经 `IAnimFeatureDataInterface` 访问 |
| AnimBP 要 Fast Path | Sync 生成整包镜像 UPROPERTY（默认 `AnimFeatureData_<Struct>`，或 meta `FeatureDataMirrorName` 短名）；标准 Properties 绑定字段 |

## 模型

`TMap<TObjectPtr<UScriptStruct>, FAnimFeatureDataSlot>`（`Transient`）：Register **始终入表**。

| 槽 | 条件 | 内存 |
|----|------|------|
| External | 存在 `AnimFeatureData_*` 整包 `FStructProperty` | `ExternalProperty->ContainerPtrToValuePtr(Owner)` |
| Owned | 无对应属性 | `OwnedData`（`FInstancedStruct`） |

访问：`GetFeatureDataPtr<T>()` → `GetFeatureDataMemory(T::StaticStruct())` → `Slot.GetMemory(this)`。  
无每帧拷贝、无 AnimSubsystem。

**设计约定**：

- `DefaultFeatureDataTypes` → Init 时 Register；通常应有镜像 → External（需 AnimBP 已 Sync 并编译）。  
- 仅运行时 `RegisterFeatureData`（如 State 的 `FeatureDataTypesRequested`）且无镜像 → Owned。  
- 已存在的槽 **不会** 从 Owned 升级为 External（early-return）；依赖 Init 时属性已存在。

## 生命周期（基类自管）

| 时机 | 行为 |
|------|------|
| `NativeInitializeAnimation` | `InitFeatureData()`：清空后按 `DefaultFeatureDataTypes` Register |
| `NativeUninitializeAnimation` | `ResetFeatureData()`：清空槽表 |

子类（如 `UAnimInstance_SM`）**不要**再手动 Init/Reset；只配置 `DefaultFeatureDataTypes`，或在合适时机额外 `RegisterFeatureData`。

## 配置与 Sync

- 配置：`DefaultFeatureDataTypes`（`UAnimInstance_FeatureData`）  
- Sync：`UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables`  
  - 触发：Class Defaults 改类型列表、`OnBlueprintPreCompile`、`HandleBeginCompilation`  
- AnimBP 绑定：Properties / Property Access → `AnimFeatureData_*` → 字段（**无**自定义 Pin Binding 菜单）

## 接入步骤

1. 依赖并启用插件 `AnimFeatureData`（及 `StructUtils`）。  
2. AnimInstance 继承 `UAnimInstance_FeatureData`（或实现接口）。  
3. 配置 `DefaultFeatureDataTypes`（构造或 Class Defaults）。  
4. 编译 AnimBP，确认镜像变量出现。  
5. C++ 用 `GetFeatureDataPtr<T>()`；AnimBP 用 Properties 绑定。

## 与 AnimStateMachine 的边界

| 本插件 | AnimStateMachine |
|--------|------------------|
| 泛型槽、Sync、接口 | `FAnimLocomotionContext` 等领域 Struct |
| `UAnimInstance_FeatureData` | `UAnimInstance_SM` 继承并默认注册 Locomotion |
| — | State `FeatureDataTypesRequested` 在 `InitializeState` 时 Register |

状态机接口与 FeatureData 接口**不继承**，能力分离。
