# AnimInstanceExt

> **角色**：AnimInstance 扩展宿主插件（FeatureData 槽 + AnimNodeFunction Tag 分发）。  
> **何时阅读**：接入 FeatureData / AnimNode 注册、改 Slot / Sync、或理解本插件 UE 机制时。  
> **知识库**：[.Knowledges/00-routing.md](.Knowledges/00-routing.md)  
> **最后更新**：2026-07-20

## 要解决什么

动画玩法常需要跨状态共享的轻量数据（例如 Jump / Land / Sprint 标志）。若全部焊在 `UAnimInstance` 子类成员上：

- 核心 AnimInstance 会随玩法膨胀，功能难以拔插
- AnimBP 转移条件要读这些字段时，又希望走 **Property Access Fast Path**，而不是每帧 Blueprint 拷贝

本插件的做法：

1. **运行时**：用 `UScriptStruct` 类型槽（`FAnimFeatureDataSlot`）挂可拔插数据  
2. **编辑器**：按 `DefaultFeatureDataTypes` 在 AnimBP 上自动生成**整包镜像变量**（名见下），供标准 Properties / Property Access 绑定  
3. **无 AnimSubsystem**：数据就在 AnimInstance 上（镜像 UPROPERTY 或 Owned `FInstancedStruct`）  
4. **AnimNode Tag 分发**：`RegisterAnimNodeFunction` + AnimBP 三入口（依赖 `AnimGraphRuntime`）

领域 Struct（如 `FAnimLocomotionContext`）在 **AnimStateMachine**；玩法 Tag 常量由各 AnimState 维持；本插件只提供泛型内核。

## 模块

| 模块 | 类型 | LoadingPhase | 职责 |
|------|------|--------------|------|
| `AnimInstanceExt` | Runtime | Default | 接口、基类 AnimInstance、双槽、命名/反射查找 |
| `AnimInstanceExtUncooked` | UncookedOnly | PreDefault | AnimBP Extension：同步镜像变量；PreCompile / PropertyChanged 触发 Sync |

依赖插件：`StructUtils`（`FInstancedStruct`）。

## 核心概念（30 秒）

```mermaid
flowchart LR
  Defaults[DefaultFeatureDataTypes] --> Init[InitFeatureData / Register]
  Init --> Slot{AnimBP 有镜像 UPROPERTY?}
  Slot -->|是| Ext[ExternalProperty 指向镜像内存]
  Slot -->|否| Own[OwnedData FInstancedStruct]
  Ext --> Ptr[GetFeatureDataPtr]
  Own --> Ptr
  Sync[Uncooked Sync] --> Mirror[镜像变量 StructName 或 FeatureDataMirrorName]
  Mirror --> Ext
  Bind[AnimBP Properties 绑定] --> Mirror
```

| 名称 | 含义 |
|------|------|
| FeatureData | 挂在 AnimInstance 上的可拔插 USTRUCT 数据 |
| External 槽 | 有同名镜像 `FStructProperty` 时，直接读写该属性内存（Fast Path 同源） |
| Owned 槽 | 无镜像时，槽内自持 `FInstancedStruct`（典型：仅运行时 `RegisterFeatureData`） |
| Sync | 编辑器按类型列表增删 AnimBP `NewVariables` 中的镜像变量 |

## 快速接入

1. AnimInstance 继承 `UAnimInstance_Ext`（或自行实现 `IAnimFeatureDataInterface`）  
2. 在构造函数或 Class Defaults 配置 `DefaultFeatureDataTypes`  
3. 项目 / 其它插件依赖并启用 `AnimInstanceExt`  
4. 打开对应 AnimBP 编译一次：应出现镜像变量（默认=`Struct->GetName()`）  
5. 转移条件 Pin → Bind → **Properties** → 展开镜像 Struct → 选字段  
6. C++：`GetFeatureDataPtr<T>()` 或领域 Helper（如 `AnimLocomotionContext::GetMutablePtr`）

**约定**：

- 需要 AnimBP Fast Path 的类型必须进 `DefaultFeatureDataTypes`；仅 State `FeatureDataTypesRequested` 且无镜像 → Owned。  
- **派生一份载荷、Index 多类型**：Register 把 Base/Ex 指到同一槽；`Get` = `Find` → `CachedMemory`。需要扩展时在 Default 挂叶子类型（可用 `FeatureDataMirrorName` 对齐旧名）。External Base 上再 Register Ex 会报错拒绝。

## 源码地图

| 路径 | 内容 |
|------|------|
| `AnimFeatureDataInterface.h` | Register / GetDefaultTypes / GetFeatureDataMemory / `GetFeatureDataPtr` |
| `AnimFeatureDataSlot.h` | 载荷槽：`CachedMemory` + External / Owned |
| `AnimFeatureDataAccess.h` | `MakeMirrorVarName`、`FindStructProperty` |
| `AnimNodeFunctionBinding.h` | AnimNode 回调委托与 Binding |
| `AnimInstance_Ext.*` | Init/Reset、槽表、默认类型列表、AnimNode 三入口/注册表 |
| `AnimBlueprintExtension_FeatureData.*` | Sync 镜像变量、编译期挂接 |
| `FeatureDataAnimBPAccess.h` | 从 AnimBP CDO / Parent 读 `DefaultFeatureDataTypes` |
| `AnimInstanceExtUncookedModule.*` | PreCompile、PropertyChanged、PostEngineInit |

## 知识库索引

| 文档 | 内容 |
|------|------|
| [00-routing.md](.Knowledges/00-routing.md) | 按任务 / 症状路由 |
| [01-overview.md](.Knowledges/01-overview.md) | 模型、生命周期、接入细节 |
| [02-glossary.md](.Knowledges/02-glossary.md) | 术语 |
| [10-runtime.md](.Knowledges/10-runtime.md) | 运行时双槽、API、GC、线程注意 |
| [20-editor-sync.md](.Knowledges/20-editor-sync.md) | AnimBP Sync 与绑定方式 |
| [91-ai-maintenance.md](.Knowledges/91-ai-maintenance.md) | 改代码后如何同步文档 |

## 改造状态

| 阶段 | 状态 |
|------|------|
| 从 AnimStateMachine 拆出泛型内核 | 已落地 |
| 删除 ASM Subsystem / 迁移临时代码 | 已完成 |
| AnimSharedMemory → AnimFeatureData → AnimInstanceExt 更名 | 已完成 |
| 删除自定义 Pin Binding 菜单（改用标准 Properties） | 已完成 |
| ExternalProperty 缓存策略 | 保留（性能优先；日常 PIE 热编未复现悬空） |

## 利用到的 UE 知识点

下列机制构成本插件的设计基础；改插件前建议对照引擎文档 / 源码理解。

### 1. `UAnimInstance` 生命周期

- `NativeInitializeAnimation` / `NativeUninitializeAnimation`：本插件在此 `InitFeatureData` / `ResetFeatureData`。  
- 槽表是 `Transient` 的运行时状态，不序列化进资产；随 AnimInstance 初始化重建。

### 2. `USTRUCT` + `UScriptStruct` 类型擦除

- 玩法数据用 `USTRUCT`，运行时以 `UScriptStruct*` 为键注册。  
- `T::StaticStruct()` 取得类型元数据；`GetFeatureDataPtr<T>()` 再 `static_cast` 回具体类型。  
- 镜像变量名：优先 USTRUCT meta `FeatureDataMirrorName`（完整变量名）；否则 `Struct->GetName()`（无 `AnimFeatureData_` 前缀）。

### 3. `FInstancedStruct`（StructUtils）

- Owned 槽用 `FInstancedStruct::InitializeAs(UScriptStruct*)` 堆上持有一份 Struct 实例。  
- 标记为 `UPROPERTY` 时，引擎通过 `WithAddStructReferencedObjects` 扫描 Struct 内的 `UObject` 引用（前提：字段本身是 `UPROPERTY`）。  
- 适合「类型运行时才知道、又要进 GC」的 Struct 存储。

### 4. 反射属性与 `FStructProperty`

- External 槽：`FindFProperty<FStructProperty>(Class, VarName)` 找到 AnimBP 生成的整包属性。  
- `ContainerPtrToValuePtr` 从 AnimInstance 对象算出 Struct 内存地址。  
- 缓存的是 `FStructProperty*`（FField），**不是** UObject；生命周期跟 `UClass` 属性表走，与 UObject GC 是两套问题。

### 5. `UPROPERTY` / `TObjectPtr` 与 GC

- `DefaultFeatureDataTypes`、`FeatureData` Map（含 `TObjectPtr` Key）、`OwnedData` 均为 `UPROPERTY`（或 Map 内 UPROPERTY 字段），GC 可扫到类型与 Owned 内对象引用。  
- External 路径下，Struct 内对象引用由 AnimInstance 上的镜像 `UPROPERTY` 扫到。  
- `GetFeatureDataPtr` 返回的 `T*` **不是** GC 根：只指向 AnimInstance / InstancedStruct 体内存；勿跨 `Reset`/`Uninitialize` 长期缓存。

### 6. AnimBP `NewVariables` 与结构性修改

- Uncooked Sync 向 `UAnimBlueprint::NewVariables` 增删 `FBPVariableDescription`（`PC_Struct`）。  
- 变更后调用 `FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified`，触发 Skeleton / GeneratedClass 重建，运行时才能 `FindStructProperty`。  
- 编译过程中若不能立即 Mark，则 NextTick 有限次重试（避免 `bBeingCompiled` 时丢更新）。

### 7. `UAnimBlueprintExtension`

- 继承 `UAnimBlueprintExtension`，在 `HandleBeginCompilation` 再 Sync 一次变量。  
- `RequestExtension` / `FindExtension` 把扩展挂到 AnimBP 上（编辑器侧，无运行时 Subsystem）。

### 8. Property Access Fast Path

- AnimGraph 转移条件等可绑定 AnimInstance 上的属性路径。  
- 镜像是**整包 Struct 变量**，在 Properties 里展开字段绑定即可（本插件已删除自定义 Pin Binding 菜单）。  
- Fast Path 读的是与 External 槽**同一块**镜像内存；C++ `GetFeatureDataPtr` 写 External 时，AnimBP 读到的就是同一数据。

### 9. UncookedOnly 模块

- `AnimFeatureDataUncooked` 仅编辑器加载，不进 cooked 游戏包。  
- Runtime 模块不依赖编辑器 API；打包后只保留槽与接口逻辑。  
- 模块 `Startup`：订阅 `OnBlueprintPreCompile`、`OnObjectPropertyChanged`；若启动时尚无 `GEditor`，则经 `OnPostEngineInit` 延迟绑定，并在 `Shutdown` 注销。

### 10. 接口与多重继承

- `UAnimInstance_Ext`：`UAnimInstance` + `IAnimFeatureDataInterface`。  
- 状态机能力（`IAnimStateMachineInterface`）与 FeatureData **刻意分离**，避免核心接口膨胀。  
- 蓝图侧可读镜像；C++ 侧优先 `GetFeatureDataPtr`，不要假设存在「返回 `FInstancedStruct*`」的 External 路径（该 API 已删除）。

### 11. 并发注意（非 GC）

- State 常在游戏线程 `GetMutablePtr` 写；Anim 评估线程可能 Property Access 读。  
- 对 bool 标志等轻量字段通常可接受；若 Struct 变大或强一致，需自行约定写入时机 / Context。
