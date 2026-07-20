# FeatureData 概览

> **角色**：可拔插功能数据 + AnimBP 整包镜像 Fast Path（原 SharedMemory 更名）。  
> **何时阅读**：改 Register / Sync / 接入新类型。  
> **相关源码**：`AnimFeatureDataSlot.h`、`AnimInstance_FeatureData.*`、`AnimBlueprintExtension_FeatureData.*`  
> **相关文档**：[00-routing.md](00-routing.md)、[10-runtime.md](10-runtime.md)、[20-editor-sync.md](20-editor-sync.md)  
> **最后更新**：2026-07-20

## 要解决什么

| 问题 | 做法 |
|------|------|
| 功能可拔、数据不可拔 | 数据以 `UScriptStruct` 槽存在，随 Register 入表 |
| 玩法穿透核心 AnimInstance | 核心不堆玩法成员；经 `IAnimFeatureDataInterface` 访问 |
| AnimBP 要 Fast Path | Sync 生成整包镜像 UPROPERTY（默认 `Struct->GetName()`，或 meta `FeatureDataMirrorName`）；标准 Properties 绑定字段 |
| 派生扩展 | 同一继承链**只留一条最具体槽**；`GetFeatureDataPtr<Base>()` 可落到 Ex |
| AnimNode 按 Tag 分发 | `RegisterAnimNodeFunction` + 三入口 `AnimNode_On*`（玩法 Tag 常量由调用方提供） |

## 模型

`FeatureDataSlots` + `FeatureDataIndex`（类型→下标）：同链一份载荷；Register 把 Base/Ex 写入 Index；**Get → `CachedMemory`**。

| 槽 | 条件 | 内存 |
|----|------|------|
| External | 存在镜像整包 `FStructProperty` | `ExternalProperty→` 缓存进 `CachedMemory` |
| Owned | 无对应属性 | `OwnedData` 缓存进 `CachedMemory` |

访问：`GetFeatureDataPtr<T>()` → `Index.Find` → `CachedMemory`。  
无每帧拷贝、无 AnimSubsystem。详情见 [10-runtime.md](10-runtime.md)。

**设计约定**：

- `DefaultFeatureDataTypes` → Init 时 Register；需要派生能力时挂**叶子类型**；通常应有镜像 → External。  
- 仅运行时 `RegisterFeatureData`（如 State 的 `FeatureDataTypesRequested`）可 Request Base；若已有 Ex 则 Index 已含 Base，直接忽略。  
- Owned Base 上再 Register Ex → **原地升级** + Index 写入 Ex。  
- External Base 上再 Register Ex → **拒绝并报错**（镜像无法原地容纳派生）；应改 Default 挂 Ex。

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
- AnimBP 绑定：Properties / Property Access → 镜像变量 → 字段（**无**自定义 Pin Binding 菜单）

## 接入步骤

1. 依赖并启用插件 `AnimFeatureData`（及 `StructUtils`）。  
2. AnimInstance 继承 `UAnimInstance_FeatureData`（或实现接口）。  
3. 配置 `DefaultFeatureDataTypes`（构造或 Class Defaults）。  
4. 编译 AnimBP，确认镜像变量出现。  
5. C++ 用 `GetFeatureDataPtr<T>()`；AnimBP 用 Properties 绑定。

## AnimNode Tag 分发（泛型）

| API | 说明 |
|-----|------|
| `RegisterAnimNodeFunction` / `Unregister` / `Clear` | Tag 解析为节点 Index → `FAnimNodeFunctionBinding` |
| `AnimNode_OnInitialUpdate` / `OnBecomeRelevant` / `OnUpdate` | AnimBP 三槽入口（`BlueprintThreadSafe`） |
| `AnimNodeFunctionBinding.h` | `FOnAnimNodeFunction` / Binding（**无**玩法 Tag 常量） |

`NativeUninitializeAnimation` 时 `ClearAnimNodeFunctions`。玩法 Tag 常量由各 AnimState 自己维持（如 Game 侧 `UAnimState_Moving::AnimNodeTag_Cycle`）；State 在自身 Init/UnInit 注册，见 ASM [14-animbp-integration.md](../../AnimStateMachine/.Knowledges/14-animbp-integration.md)。

## 与 AnimStateMachine 的边界

| 本插件 | AnimStateMachine |
|--------|------------------|
| 泛型槽、Sync、接口 | `FAnimLocomotionContext` 等领域 Struct |
| AnimNode 注册表 + 三入口（亦在 `IAnimFeatureDataInterface`） | 薄默认 State 回调；Tag 常量在各 State 上 |
| `UAnimInstance_FeatureData` | `UAnimInstance_SM` 继承并默认注册 Locomotion |
| — | State `FeatureDataTypesRequested` / AnimNode Register 在 `InitializeState` |

状态机接口与 FeatureData 接口**不继承**，能力分离。
