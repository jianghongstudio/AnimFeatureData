# 编辑器：AnimBP Sync 与绑定

> **角色**：镜像变量如何生成、何时 Sync、如何绑定。  
> **何时阅读**：改 Extension / Module 触发逻辑；AnimBP 看不到 FeatureData。  
> **相关源码**：`AnimBlueprintExtension_FeatureData.*`、`AnimFeatureDataUncookedModule.*`、`FeatureDataAnimBPAccess.h`  
> **最后更新**：2026-07-17

## Sync 做什么

`SyncFeatureDataVariables(AnimBlueprint, TypesOverride?)`：

1. 解析类型列表：`TypesOverride` 或从 GeneratedClass / Skeleton / Parent CDO 读 `DefaultFeatureDataTypes`。  
2. 删除：识别为 FeatureData 镜像但不在 Wanted 集合中的 `NewVariables`（及变量节点）。  
3. 添加 / 校正：为每个类型确保存在整包 Struct 变量；Category=`FeatureData`；Flags 含 Edit + BlueprintVisible。  
4. 若有变更：`MarkBlueprintAsStructurallyModified`（编译中则 NextTick 有限次重试，最多 8 次）。

镜像名：`AnimFeatureDataAccess::MakeMirrorVarName`：

1. 若 USTRUCT 有 meta **`FeatureDataMirrorName`** → 使用该短名（例：`AnimFastPath_Locomotion`）。  
2. 否则若 `Struct->GetName()` 已以 `AnimFeatureData_` 开头 → 原样使用。  
3. 否则 → `AnimFeatureData_` + `Struct->GetName()`（不剥前导 `F`）。

删除识别：名以 `AnimFeatureData_` 开头，**或**变量类型的 `MakeMirrorVarName` 与变量名一致（覆盖短名镜像）。

## 何时触发

| 时机 | 位置 |
|------|------|
| 改 CDO 上 `DefaultFeatureDataTypes` | `OnObjectPropertyChanged` → Sync（带 TypesOverride） |
| Blueprint PreCompile | `OnBlueprintPreCompile` → Sync |
| Extension 开始编译 | `HandleBeginCompilation` → `SyncNewVariables` |

模块在 `GEditor` 未就绪时通过 `OnPostEngineInit` 延迟订阅 PreCompile，并在 Shutdown 注销。

## 如何绑定（标准 UE）

1. 确保类型在 `DefaultFeatureDataTypes` 且 AnimBP 已编译出镜像。  
2. 打开转移条件等 Details → Binding / Pin。  
3. **Properties** → 找到 `Anim Feature Data …` 整包 → 展开字段（如 `bIsJumping`）。  

本插件**不再**提供自定义「FeatureData \| Struct \| Field」Pin Binding 菜单；Properties 路径足够。

## 与运行时的衔接

- Sync + 编译成功 → GeneratedClass 有 `FStructProperty`。  
- `NativeInitializeAnimation` → `FindStructProperty` 命中 → External。  
- C++ 与 AnimBP 读写同一镜像内存。

若只 Register、从未 Sync/编译：走 Owned，AnimBP 无对应 Properties 项。

## 已删除内容（勿再找回）

- `FeatureDataPinBinding` / `FeatureDataPropertyAccessBinding`  
- ModularFeature `PropertyAccessBlueprintBinding` 注册  
- `IsBindableProperty` / `MakeMirrorPropertyPath` 等仅服务旧菜单的辅助 API  
