# 运行时：双槽、API、GC、派生

> **角色**：运行时行为、指针约定、派生兼容、GC 与线程注意。  
> **何时阅读**：改 Slot / Register / GetMemory；排查 null、脏数据、怀疑 GC。  
> **相关源码**：`AnimFeatureDataSlot.h`、`AnimInstance_Ext.cpp`、`AnimInstanceExtInterface.h`、`AnimFeatureDataAccess.h`  
> **最后更新**：2026-07-20

## 宿主接口

运行时入口是 `IAnimInstanceExtInterface`（`UAnimInstance_Ext` 实现）：FeatureData 的 Register/Get **与** AnimNode Tag 注册表同属此接口；领域 API 名仍用 FeatureData 前缀。

## AnimNode 注册与分发

- 接口：`IAnimInstanceExtInterface::RegisterAnimNodeFunction(Tag)` / `Unregister` / `Clear`  
- 实现：`TMap<int32, FAnimNodeFunctionBinding>`（Register 时 Tag → `FAnimSubsystem_Tag` 解析节点 Index）  
- 入口：`AnimNode_On*` → `Node.GetNodeIndex()` → Broadcast  
- `ClearAnimNodeFunctions`：`NativeUninitializeAnimation` 清空  
- 玩法 Tag 由调用方自行定义与持有；经 `IAnimInstanceExtInterface` 注册

## Register 与取址

- `FeatureDataSlots`：同链一份载荷（`CachedMemory` 在 Bind 时写好）  
- `FeatureDataIndex`：类型 → 槽下标（Register 写入 InStruct 及 Super）  
- **Get = `Index.Find` → `Slots[i].CachedMemory`**（无扫表、无 External/Owned 分支）

```text
RegisterFeatureData(InStruct)
  if Index 已有 InStruct → return
  if Index 已有某个 Super
    External → 报错拒绝
    Owned → Bind 升级 + IndexTypeChain
  else 新槽 + IndexTypeChain

GetFeatureDataMemory(Requested)
  Index.Find → CachedMemory
```

`GetFeatureDataPtr<T>()` = `static_cast<T*>(GetFeatureDataMemory(T::StaticStruct()))`。

## 派生：一份载荷，Base/Ex 同下标

| 已有 | 再 Register | 结果 |
|------|-------------|------|
| Ex（Index 已含 Base） | Base | `Contains` 直接忽略 |
| Base + Owned | Ex | 原地升级 + Index 写入 Ex |
| Base（External） | Ex | **拒绝**并 Error/ensure |
| 无关类型 | — | 新开一槽 |

**External Base → Ex 被拒绝的原因**：镜像 UPROPERTY 按基类布局分配，不能原地容纳派生。  
**正确做法**：在 `DefaultFeatureDataTypes` 挂派生类型，Sync/编译 AnimBP；Sync 会把 Base 镜像升级为 Ex 并 Rename 图内路径。

`GetFeatureDataPtr<Ex>()` 在仅注册 Base 时仍为 `nullptr`（Index 无 Ex 键）。

## 双槽语义

| | External | Owned |
|--|----------|-------|
| 典型来源 | `DefaultFeatureDataTypes` + 已编译镜像 | 仅运行时 Register、无镜像 |
| 与 AnimBP | 同一块内存，Fast Path 一致 | AnimBP **看不到**（无变量） |

## 指针约定（重要）

- `GetFeatureDataPtr` 返回的指针**仅在本帧 / 本调用栈内使用**。  
- `ResetFeatureData` / `NativeUninitializeAnimation` 之后不得再解引用旧指针。  

## GC（结构体字段为 UPROPERTY 的前提）

| 数据 | 如何被扫到 |
|------|------------|
| `DefaultFeatureDataTypes` | `TArray<TObjectPtr<UScriptStruct>>` UPROPERTY |
| `Slot.StructType` / Index Key | `TObjectPtr<UScriptStruct>` UPROPERTY |
| Owned 内 UObject 字段 | `OwnedData` UPROPERTY + `FInstancedStruct` AddReferencedObjects |
| External 内 UObject 字段 | AnimInstance 上镜像 Struct 的 UPROPERTY 反射 |
| `ExternalProperty*` | **不是** UObject；跟 Class 属性表，不走 UObject GC |

## ExternalProperty 缓存

- 为避免每帧 `FindFProperty` 而缓存 `FStructProperty*`。  
- 策略：**保留缓存**（性能优先）。

## 线程

- 写：常见于游戏线程上的玩法逻辑（`GetFeatureDataPtr` / 自写 Helper）。  
- 读：Anim 线程 Property Access（常见 ThreadSafe Context）。

## 常见失败

| 现象 | 检查 |
|------|------|
| ptr == nullptr | 是否已 Init；类型是否 Register；查 Ex 时是否只注册了 Base |
| `GetPtr<Ex>()` 为 null | Default 是否仍只挂了 Base；External 升级是否被拒绝（看日志） |
| C++ 与 AnimBP 不一致 | 是否 External；镜像类型是否为最具体类型 |
| 拒绝升级报错 | 把派生挂进 `DefaultFeatureDataTypes` 并 Sync/编译 |
