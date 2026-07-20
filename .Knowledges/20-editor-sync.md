# 编辑器：AnimBP Sync 与绑定

> **角色**：镜像变量如何生成、何时 Sync、如何绑定。  
> **何时阅读**：改 Extension / Module 触发逻辑；AnimBP 看不到 FeatureData。  
> **相关源码**：`AnimBlueprintExtension_FeatureData.*`、`AnimFeatureDataUncookedModule.*`、`FeatureDataAnimBPAccess.h`  
> **最后更新**：2026-07-20

## 模块边界

- 插件宿主：`AnimInstanceExt`（Runtime）。  
- **FeatureData 专属** Uncooked 模块：`AnimFeatureDataUncooked`（仅镜像 Sync；不承载 AnimNodeFunction）。  
- Extension：`UAnimBlueprintExtension_FeatureData`。

## Sync 做什么

`SyncFeatureDataVariables(AnimBlueprint, TypesOverride?)`：

1. 解析类型列表：`TypesOverride` 或从 GeneratedClass / Skeleton / Parent CDO 读 `DefaultFeatureDataTypes`。  
2. **Upgrade**：对每个 Wanted `Ex`，若已有 Base 镜像（类型为 Super，或变量名=某个 Super 的 `GetName()`）：  
   - `VarType` 改为 Ex；  
   - 若名 ≠ `Ex->GetName()`，`FBlueprintEditorUtils::RenameMemberVariable` 重定向图内路径。  
3. **Delete**：识别为 FeatureData 镜像（Struct 类型且名=`Struct->GetName()`）但不在 Wanted 中的变量（及变量节点）。  
4. **Add / 校正**：为每个仍缺的类型新建整包变量；Category=`FeatureData`；Flags 含 Edit + BlueprintVisible。  
5. 若有变更：`MarkBlueprintAsStructurallyModified`（编译中则 NextTick 有限次重试，最多 8 次）。

镜像名：`AnimFeatureDataAccess::MakeMirrorVarName` → **始终** `Struct->GetName()`（例：`FMyFeature` → `MyFeature`）。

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
3. **Properties** → 找到镜像整包（如 `My Feature`）→ 展开字段。  

本插件**不再**提供自定义「FeatureData \| Struct \| Field」Pin Binding 菜单；Properties 路径足够。

## 与运行时的衔接

- Sync + 编译成功 → GeneratedClass 有 `FStructProperty`。  
- `NativeInitializeAnimation` → `FindStructProperty` 命中 → External。  
- C++ 与 AnimBP 读写同一镜像内存。  
- DefaultTypes 从 Base 换成 Ex 后，编译一次即可：镜像类型升级、路径随 Rename 更新，运行时按 `Ex->GetName()` 找到 External。

若只 Register、从未 Sync/编译：走 Owned，AnimBP 无对应 Properties 项。

## 已删除内容（勿再找回）

- `FeatureDataMirrorName` meta（运行时无 GetMetaData；改由 Sync Upgrade）  
- `FeatureDataPinBinding` / `FeatureDataPropertyAccessBinding`  
- ModularFeature `PropertyAccessBlueprintBinding` 注册  
- `IsBindableProperty` / `MakeMirrorPropertyPath` 等仅服务旧菜单的辅助 API  
