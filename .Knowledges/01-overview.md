# AnimInstanceExt 概览

> **角色**：AnimInstance 扩展宿主：FeatureData（可拔插槽 + AnimBP 镜像）与 AnimNodeFunction（Tag 三入口）。  
> **何时阅读**：改 Register / Sync / AnimNode 注册 / 接入新类型。  
> **相关源码**：`AnimInstance_Ext.*`、`AnimInstanceExtInterface.h`、`AnimFeatureDataSlot.h`、`AnimBlueprintExtension_FeatureData.*`、`AnimNodeFunctionBinding.h`  
> **相关文档**：[00-routing.md](00-routing.md)、[10-runtime.md](10-runtime.md)、[20-editor-sync.md](20-editor-sync.md)、[README.md](../README.md)  
> **最后更新**：2026-07-20

## 命名约定

| 层级 | 名称 | 说明 |
|------|------|------|
| 插件 / Runtime 模块 | `AnimInstanceExt` | 宿主品牌；同时含两大能力 |
| 宿主接口 | `IAnimInstanceExtInterface` | FeatureData API + AnimNode Tag 注册 |
| 基类 | `UAnimInstance_Ext` | 实现接口；持槽表与 AnimNode 注册表 |
| FeatureData 领域 | `FAnimFeatureDataSlot`、`RegisterFeatureData`、`GetFeatureData*` 等 | **保留** FeatureData 用语 |
| Uncooked 模块 | `AnimFeatureDataUncooked` | **仅** FeatureData 镜像 Sync（不改成 ExtUncooked） |
| AnimNode 领域 | `AnimNodeFunctionBinding`、`RegisterAnimNodeFunction`、`AnimNode_On*` | **保留** |

本插件是**独立**通用扩展：不包含领域 Struct、玩法 Tag 常量或其它项目插件的专有类型。

## 要解决什么

| 问题 | 做法 |
|------|------|
| 功能可拔、数据不可拔 | 数据以 `UScriptStruct` 槽存在，随 Register 入表 |
| 玩法穿透核心 AnimInstance | 核心不堆玩法成员；经 `IAnimInstanceExtInterface` 访问 |
| AnimBP 要 Fast Path | Sync 生成整包镜像 UPROPERTY（名=`Struct->GetName()`）；Base→Ex 时编译期升级并 Rename；标准 Properties 绑定字段 |
| 派生扩展 | 同一继承链**只留一条最具体槽**；`GetFeatureDataPtr<Base>()` 可落到 Ex |
| AnimNode 按 Tag 分发 | `RegisterAnimNodeFunction` + 三入口 `AnimNode_On*`（玩法 Tag 由调用方提供） |

## FeatureData 模型

`FeatureDataSlots` + `FeatureDataIndex`（类型→下标）：同链一份载荷；Register 把 Base/Ex 写入 Index；**Get → `CachedMemory`**。

| 槽 | 条件 | 内存 |
|----|------|------|
| External | 存在镜像整包 `FStructProperty` | `ExternalProperty→` 缓存进 `CachedMemory` |
| Owned | 无对应属性 | `OwnedData` 缓存进 `CachedMemory` |

访问：`GetFeatureDataPtr<T>()` → `Index.Find` → `CachedMemory`。  
无每帧拷贝、无 AnimSubsystem。详情见 [10-runtime.md](10-runtime.md)。

**设计约定**：

- `DefaultFeatureDataTypes` → Init 时 Register；需要派生能力时挂**叶子类型**；通常应有镜像 → External。  
- 仅运行时 `RegisterFeatureData` 可再挂类型；若已有派生槽则 Index 已含 Base，直接忽略。  
- Owned Base 上再 Register Ex → **原地升级** + Index 写入 Ex。  
- Owned 上再 Register 兄弟/异支类型 → **Warning 拒绝**（同链一份载荷）。  
- External Base 上再 Register Ex → **拒绝并报错**（镜像无法原地容纳派生）；应改 Default 挂 Ex。  
- 取址：`GetFeatureDataPtr`（可选 `bAutoRegister`）；无 `GetFeatureDataRef`。

## 生命周期（基类自管）

| 时机 | 行为 |
|------|------|
| `NativeInitializeAnimation` | `InitFeatureData()`：清空后按 `DefaultFeatureDataTypes` Register |
| `NativeUninitializeAnimation` | `ResetFeatureData()` + `ClearAnimNodeFunctions()` |
| `HandleObjectsReinstanced`（编辑器） | PIE 重编译后重建槽表，并从旧实例恢复已注册叶子类型 |

子类**不要**再手动 Init/Reset FeatureData；只配置 `DefaultFeatureDataTypes`，或在合适时机额外 `RegisterFeatureData` / AnimNode Register。

## 配置与 Sync

- 配置：`DefaultFeatureDataTypes`（`UAnimInstance_Ext`）  
- Sync：`UAnimBlueprintExtension_FeatureData::SyncFeatureDataVariables`（模块 `AnimFeatureDataUncooked`）  
  - 触发：Class Defaults 改类型列表、`OnBlueprintPreCompile`、`HandleBeginCompilation`  
- AnimBP 绑定：Properties / Property Access → 镜像变量 → 字段（**无**自定义 Pin Binding 菜单）

## FeatureData 接入步骤

1. 依赖并启用插件 `AnimInstanceExt`（及 `StructUtils`）。  
2. AnimInstance 继承 `UAnimInstance_Ext`（或实现 `IAnimInstanceExtInterface`）。  
3. 配置 `DefaultFeatureDataTypes`（构造或 Class Defaults）。  
4. 编译 AnimBP，确认镜像变量出现。  
5. C++ 用 `GetFeatureDataPtr<T>()`；AnimBP 用 Properties 绑定。

## AnimNodeFunction（泛型）

| API | 说明 |
|-----|------|
| `RegisterAnimNodeFunction` / `Unregister` / `Clear` | Tag 解析为节点 Index → `FAnimNodeFunctionBinding` |
| `AnimNode_OnInitialUpdate` / `OnBecomeRelevant` / `OnUpdate` | AnimBP 三槽入口（`BlueprintThreadSafe`） |
| `AnimNodeFunctionBinding.h` | `FOnAnimNodeFunction` / Binding（**无**玩法 Tag 常量） |

玩法 Tag 常量与回调归属由调用方自行维持；在启用/停用路径上 Register / Unregister。用法与约定见 [README.md](../README.md)「AnimNodeFunction」。
