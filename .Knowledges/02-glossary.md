# 术语表

> **角色**：AnimFeatureData 专用术语。  
> **何时阅读**：遇到陌生名词时。  
> **最后更新**：2026-07-17

| 术语 | 含义 |
|------|------|
| FeatureData | 挂在 AnimInstance 上的可拔插功能数据（USTRUCT 实例） |
| Feature 槽 / Slot | `FAnimFeatureDataSlot`：External 或 Owned 二选一 |
| ExternalProperty | 指向 AnimInstance 上镜像 `FStructProperty*` 的缓存（非 UObject） |
| OwnedData | 槽内 `FInstancedStruct`，无镜像时使用 |
| 镜像变量 | AnimBP `NewVariables` 中的整包 Struct 属性；默认=`Struct->GetName()`，或 meta `FeatureDataMirrorName` |
| FeatureDataMirrorName | USTRUCT meta：AnimBP 镜像变量的完整名字（换类型时用来对齐旧变量名） |
| 派生 Index | 同链一份载荷；Index 把 Base/Ex 指到同一下标；Get → `CachedMemory` |
| Sync | 按 `DefaultFeatureDataTypes` 增删镜像变量并 Mark 结构性修改 |
| `DefaultFeatureDataTypes` | Init / Sync 共用的默认类型列表；需要派生时挂叶子类型 |
| `FeatureDataTypesRequested` | ASM State 侧声明；InitializeState 时 Register（本插件不 Sync） |
| Fast Path | AnimBP Property Access 直接读 AnimInstance 属性，避免慢路径拷贝 |
| UncookedOnly | 仅编辑器模块；不进 cooked 运行时 |
| StructUtils | 引擎插件；提供 `FInstancedStruct` |
