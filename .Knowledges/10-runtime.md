# 运行时：双槽、API、GC

> **角色**：运行时行为、指针约定、GC 与线程注意。  
> **何时阅读**：改 Slot / Register / GetMemory；排查 null、脏数据、怀疑 GC。  
> **相关源码**：`AnimFeatureDataSlot.h`、`AnimInstance_FeatureData.cpp`、`AnimFeatureDataInterface.h`、`AnimFeatureDataAccess.h`  
> **最后更新**：2026-07-16

## Register 与取址

```text
RegisterFeatureData(InStruct)
  if 已 Contains → return
  FindStructProperty(this, InStruct)
    命中 → ExternalProperty = Prop
    未命中 → OwnedData.InitializeAs(InStruct)

GetFeatureDataMemory(InStruct)
  Slot.GetMemory(this)
    External → ContainerPtrToValuePtr(Owner)
    else Owned → GetMutableMemory / GetMemory
```

`GetFeatureDataPtr<T>()` = `static_cast<T*>(GetFeatureDataMemory(T::StaticStruct()))`。

## 双槽语义

| | External | Owned |
|--|----------|-------|
| 典型来源 | `DefaultFeatureDataTypes` + 已编译镜像 | 仅运行时 Register、无镜像 |
| 与 AnimBP | 同一块内存，Fast Path 一致 | AnimBP **看不到**（无变量） |
| 升级 | 已注册不会自动改绑；靠下次 Init | — |

## 指针约定（重要）

- `GetFeatureDataPtr` 返回的指针**仅在本帧 / 本调用栈内使用**。  
- `ResetFeatureData` / `NativeUninitializeAnimation` 之后不得再解引用旧指针（Owned 内存已释放；External 也随实例生命周期结束）。  
- 现有 ASM State 均为「取指针 → 立刻读写」，符合约定。

## GC（结构体字段为 UPROPERTY 的前提）

| 数据 | 如何被扫到 |
|------|------------|
| `DefaultFeatureDataTypes` | `TArray<TObjectPtr<UScriptStruct>>` UPROPERTY |
| Map Key 类型 | `TObjectPtr<UScriptStruct>` |
| Owned 内 UObject 字段 | `OwnedData` UPROPERTY + `FInstancedStruct` AddReferencedObjects |
| External 内 UObject 字段 | AnimInstance 上镜像 Struct 的 UPROPERTY 反射 |
| `ExternalProperty*` | **不是** UObject；跟 Class 属性表，不走 UObject GC |

结论：在 Struct 字段正确标记 `UPROPERTY` 时，**双槽没有已知的 UObject 漏根**。  
若字段是裸 `UObject*` 且无 UPROPERTY，Owned/External 都会漏——那是 Struct 定义问题，不是槽的问题。

`Transient` 的 `FeatureData` Map：不存盘，但对象存活期间仍参与 GC 扫描。

## ExternalProperty 缓存

- 为避免每帧 `FindFProperty` 而缓存 `FStructProperty*`。  
- 风险窗口：GeneratedClass 属性表重建且 AnimInstance **未** Uninit→Init。  
- 验证：PIE 中增类型再编译、停 PIE 对照——当前工作流未复现问题；Live Coding 改头文件 Struct 通常不可用。  
- 策略：**保留缓存**（性能优先）。

## 线程

- 写：游戏线程 State / 逻辑 `GetMutablePtr`。  
- 读：Anim 线程 Property Access（常见 ThreadSafe Context）。  
- 轻量 bool 标志一般可接受；需要强一致时自行约定写入时机。

## 常见失败

| 现象 | 检查 |
|------|------|
| ptr == nullptr | 是否已 `NativeInitializeAnimation`；类型是否 Register；`StaticStruct` 是否与注册键一致 |
| C++ 与 AnimBP 不一致 | 是否 External；镜像是否已编译；是否误用两套类型名 |
| 删 DefaultTypes 后绑定坏了 | 预期行为：镜像删除，旧 Binding 失效 |
