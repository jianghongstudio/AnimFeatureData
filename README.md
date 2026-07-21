# AnimInstanceExt

> **角色**：AnimInstance 扩展宿主插件（FeatureData 槽 + AnimNodeFunction Tag 分发）。  
> **何时阅读**：接入 FeatureData / AnimNode 注册、改 Slot / Sync、或理解本插件 UE 机制时。  
> **知识库**：[.Knowledges/00-routing.md](.Knowledges/00-routing.md)  
> **最后更新**：2026-07-21

## 要解决什么

本插件同时提供两类能力，都挂在 `UAnimInstance_Ext` / `IAnimInstanceExtInterface` 上：

| 能力 | 痛点 | 做法 |
|------|------|------|
| **FeatureData** | 玩法数据焊在 AnimInstance 成员上 → 类膨胀、难拔插；AnimBP 又要 Fast Path | `UScriptStruct` 槽 + AnimBP 整包镜像 |
| **AnimNodeFunction** | AnimInstance 上堆满 `SetUpAnim_*` / `UpdateAnim_*`；玩法与图节点硬绑定 | 引擎节点 **Tag** + 三入口分发 + 运行时按 Tag 注册回调 |

二者独立：可以只用 FeatureData、只用 AnimNodeFunction，或两者一起用。本插件不附带领域 Struct 或玩法 Tag 常量；由项目自行定义并接入。

## 模块

| 模块 | 类型 | LoadingPhase | 职责 |
|------|------|--------------|------|
| `AnimInstanceExt` | Runtime | Default | 宿主：FeatureData 槽 + AnimNode 注册表 / 三入口 |
| `AnimFeatureDataUncooked` | UncookedOnly | PreDefault | **仅** FeatureData：AnimBP 镜像 Sync |

依赖：`StructUtils`（FeatureData Owned 槽）；Runtime 另依赖 `AnimGraphRuntime`（AnimNode 入口签名）。

---

## FeatureData：概念

跨状态共享的轻量 USTRUCT 数据（标志、采样、Settings…），以**类型槽**挂在 AnimInstance 上，而不是散装成员。

```mermaid
flowchart LR
  Defaults[DefaultFeatureDataTypes] --> Init[InitFeatureData / Register]
  Init --> Slot{AnimBP 有镜像 UPROPERTY?}
  Slot -->|是| Ext[External：读写镜像内存]
  Slot -->|否| Own[Owned：FInstancedStruct]
  Ext --> Ptr[GetFeatureDataPtr]
  Own --> Ptr
  Sync[AnimFeatureDataUncooked Sync] --> Mirror[镜像变量]
  Mirror --> Ext
```

| 名称 | 含义 |
|------|------|
| FeatureData | 可拔插功能数据（`USTRUCT` 实例） |
| External 槽 | 有镜像 `FStructProperty` → 与 AnimBP Fast Path **同一块内存** |
| Owned 槽 | 无镜像时槽内自持 `FInstancedStruct`（典型：仅运行时 Register） |
| Sync | 编辑器按 `DefaultFeatureDataTypes` 增删 AnimBP `NewVariables` 镜像 |
| 镜像名 | 始终 `Struct->GetName()`；Base→Ex 时 Sync/编译自动改类型并 Rename 图内路径 |

**约定**：同继承链只留一份最具体载荷；Register 把 Base/Ex 写入同一 Index；External Base 上再 Register Ex 会拒绝（应改 Default 挂叶子类型）；Owned 上再 Register 兄弟类型会 Warning 拒绝。细节见 [.Knowledges/10-runtime.md](.Knowledges/10-runtime.md)。

### FeatureData：使用

1. 依赖并启用插件 `AnimInstanceExt`（及 `StructUtils`）。  
2. AnimInstance 继承 `UAnimInstance_Ext`（或实现 `IAnimInstanceExtInterface`）。  
3. 配置 `DefaultFeatureDataTypes`（构造函数或 Class Defaults）；需要 Fast Path 的类型必须进此列表。  
4. 编译对应 AnimBP → 出现镜像整包变量。  
5. AnimBP：转移条件等 → Bind → **Properties** → 展开镜像 → 选字段（Thread Safe Property Access）。  
6. C++：`GetFeatureDataPtr<T>()`（只读）或 `GetFeatureDataPtr<T>(bAutoRegister)`（默认 `false`；`true` 时未命中才 Register，仍可能失败返回 `nullptr`）。

仅运行时 `RegisterFeatureData`、且从未 Sync 镜像 → Owned，AnimBP 不可见。镜像 Sync 细节见 [.Knowledges/20-editor-sync.md](.Knowledges/20-editor-sync.md)。

---

## AnimNodeFunction：概念

把「某个 AnimGraph 节点在 InitialUpdate / BecomeRelevant / Update 时该干什么」从 AnimInstance 成员函数拆成：**图上 Tag + 统一三入口 + 运行时按 Tag 注册回调**。

```mermaid
flowchart TB
  Node["AnimBP 节点<br/>Tag = Cycle / FAnimSubsystem_Tag<br/>Functions 三槽 → AnimNode_On*"]
  Ext["UAnimInstance_Ext<br/>NodeIndex → Binding.Broadcast"]
  Reg["RegisterAnimNodeFunction Tag=Cycle<br/>OnUpdate.AddUObject"]
  Node --> Ext
  Reg --> Ext
```

| 名称 | 含义 |
|------|------|
| Tag | 引擎 AnimGraph 节点 Tag（`FName`）；本插件**不**定义玩法 Tag 常量 |
| 三入口 | `AnimNode_OnInitialUpdate` / `OnBecomeRelevant` / `OnUpdate`（`BlueprintThreadSafe`） |
| `FAnimNodeFunctionBinding` | 同一 Tag 上的三个 `FOnAnimNodeFunction` 多播 |
| Register / Unregister / Clear | 按 Tag 解析节点 Index 后挂接 / 移除 / 清空（Uninitialize 时 Clear） |

未 Register 的 Tag：入口 no-op。建议在玩法对象自身生命周期里 Register/Unregister，**不要**在 AnimInstance 上堆满玩法专用入口函数。

### AnimNodeFunction：使用

**AnimBP（一次配置）**

1. 选中目标 AnimGraph 节点 → 设置引擎 **Tag**（与 C++ 注册用的 `FName` 一致）。  
2. 节点 Functions：  
   - Initial Update → `AnimNode_OnInitialUpdate`  
   - Become Relevant → `AnimNode_OnBecomeRelevant`  
   - Update → `AnimNode_OnUpdate`  
3. 编译 AnimBP（Tag 子系统才能解析到节点 Index）。

**C++（按 Tag 挂回调）**

```cpp
// 取得宿主接口（AnimInstance 实现 IAnimInstanceExtInterface）
IAnimInstanceExtInterface* Ext = Cast<IAnimInstanceExtInterface>(AnimInstance);

// 注册：Tag → Binding，再挂需要的槽
FAnimNodeFunctionBinding& Binding = Ext->RegisterAnimNodeFunction(FName(TEXT("Cycle")));
Binding.OnBecomeRelevant.AddUObject(this, &UMyType::SetUpAnim_Cycle);
Binding.OnUpdate.AddUObject(this, &UMyType::UpdateAnim_Cycle);

// 卸载
Ext->UnregisterAnimNodeFunction(FName(TEXT("Cycle")));
```

**约定**：

- Tag 字符串与 AnimBP 节点 Tag **完全一致**（大小写敏感）。  
- 回调签名：`(const FAnimUpdateContext&, const FAnimNodeReference&)`。  
- 只需 Update 时可只 `Add` `OnUpdate`；不必三个都绑。  
- 典型模式：在负责该节点玩法的对象上持有 Tag 常量，于启用/停用时 Register / Unregister。  
- 若某节点类型另有引擎专用 Initial 槽（如 PoseSearch），按其文档绑定，不必强行改走 `AnimNode_OnInitialUpdate`。

---

## 源码地图

| 路径 | 内容 |
|------|------|
| `AnimInstanceExtInterface.h` | 宿主接口：FeatureData Register/Get + AnimNode Tag 注册 |
| `AnimFeatureDataSlot.h` | 载荷槽：`CachedMemory` + External / Owned |
| `AnimFeatureDataAccess.h` | `MakeMirrorVarName`、`FindStructProperty` |
| `AnimNodeFunctionBinding.h` | AnimNode 回调委托与 Binding |
| `AnimInstance_Ext.*` | Init/Reset、槽表、默认类型列表、AnimNode 三入口/注册表 |
| `AnimBlueprintExtension_FeatureData.*` | Sync 镜像变量、编译期挂接 |
| `FeatureDataAnimBPAccess.h` | 从 AnimBP CDO / Parent 读 `DefaultFeatureDataTypes` |
| `AnimFeatureDataUncookedModule.*` | PreCompile、PropertyChanged、PostEngineInit |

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
| FeatureData 槽 + AnimBP 镜像 Sync | 已落地 |
| AnimNode Tag 三入口分发 | 已落地 |
| AnimSharedMemory → AnimFeatureData → AnimInstanceExt 更名 | 已完成 |
| 宿主接口 `IAnimInstanceExtInterface`；Uncooked 保留 `AnimFeatureDataUncooked` | 已完成 |
| 删除自定义 Pin Binding 菜单（改用标准 Properties） | 已完成 |
| ExternalProperty 缓存策略 | 保留（性能优先；日常 PIE 热编未复现悬空） |

## 利用到的 UE 知识点

下列机制构成本插件的设计基础；改插件前建议对照引擎文档 / 源码理解。

### 1. `UAnimInstance` 生命周期

- `NativeInitializeAnimation` / `NativeUninitializeAnimation`：本插件在此 `InitFeatureData` / `ResetFeatureData`。  
- 槽表是 `Transient` 的运行时状态，不序列化进资产；随 AnimInstance 初始化重建。

### 2. `USTRUCT` + `UScriptStruct` 类型擦除

- 玩法数据用 `USTRUCT`，运行时以 `UScriptStruct*` 为键注册。  
- `T::StaticStruct()` 取得类型元数据；`GetFeatureDataPtr<T>()` / `GetFeatureDataPtr<T>(bAutoRegister)` 再 `static_cast` 回具体类型（无 Ref API；Register 可能失败）。  
- 镜像变量名：始终 `Struct->GetName()`。DefaultTypes 从 Base 换成 Ex 时，Uncooked Sync 升级镜像类型并 Rename 图内路径。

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

- `UAnimInstance_Ext`：`UAnimInstance` + `IAnimInstanceExtInterface`（宿主接口，覆盖 FeatureData + AnimNodeFunction）。  
- 项目其它能力接口应与本宿主接口 **组合实现、勿互相继承**，避免核心接口膨胀。  
- 蓝图侧可读镜像；C++ 侧优先 `GetFeatureDataPtr`，不要假设存在「返回 `FInstancedStruct*`」的 External 路径（该 API 已删除）。

### 11. AnimGraph 节点 Tag 与 Functions

- 引擎 `FAnimSubsystem_Tag`：按节点 Tag 查 NodeIndex；`RegisterAnimNodeFunction` 注册时解析并缓存。  
- AnimBP 节点 Functions 三槽可绑到 AnimInstance 的 `UFUNCTION`；本插件提供统一的 `AnimNode_On*` 入口再二次分发。  
- 入口标 `BlueprintThreadSafe`，与 Anim 评估线程调用约定一致；回调内仍应遵守线程安全（勿随便改 UObject 图）。

### 12. 并发注意（非 GC）

- FeatureData：常见写法是游戏线程写、`GetFeatureDataPtr` / Property Access 在 Anim 线程读。  
- AnimNodeFunction：三入口在 Anim 线程路径上 Broadcast；回调实现需自洽（轻量读 Memory / 设节点参数等）。  
- 对 bool 标志等轻量字段通常可接受；若 Struct 变大或强一致，需自行约定写入时机 / Context。
