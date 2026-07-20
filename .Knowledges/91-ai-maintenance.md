# AI 协作与知识库维护

> **角色**：改 AnimInstanceExt 时如何同步文档。  
> **何时阅读**：改代码会话开始 / 收尾。  
> **相关文档**：[README.md](../README.md)、[00-routing.md](00-routing.md)  
> **最后更新**：2026-07-20

## 工作流

1. 读 [README.md](../README.md) 与 [00-routing.md](00-routing.md)。  
2. 打开对应领域文档后改源码。  
3. 按改动类型回写文档（下表）。  
4. 更新日期行「最后更新」。

## 改动 → 文档

| 改动类型 | 必须更新 | 建议更新 |
|----------|----------|----------|
| 模块边界 / 插件职责 / 命名约定 | README、[01-overview.md](01-overview.md) | [00-routing.md](00-routing.md)、[02-glossary.md](02-glossary.md) |
| 双槽 / Register / Init / GC 结论 | [10-runtime.md](10-runtime.md) | README「UE 知识点」、[02-glossary.md](02-glossary.md) |
| AnimNode Tag / 三入口 | README「AnimNodeFunction」、[10-runtime.md](10-runtime.md)、[01-overview.md](01-overview.md) | — |
| Sync / Extension / `AnimFeatureDataUncooked` | [20-editor-sync.md](20-editor-sync.md) | README |
| 新术语 / 重命名 | [02-glossary.md](02-glossary.md) | 全文检索本插件文档 |
| 改造阶段完成 | README「改造状态」 | — |

## 命名提醒

- **宿主品牌**：`AnimInstanceExt` / `UAnimInstance_Ext` / `IAnimInstanceExtInterface`  
- **FeatureData 领域名保留**：Slot / Register / Get / meta / Uncooked 模块名  
- **勿**把 `AnimFeatureDataUncooked` 再改成 `AnimInstanceExtUncooked`（它只服务 FeatureData Sync）

## 文档风格

- 文首四行：角色 / 何时阅读 / 相关源码或文档 / 最后更新。  
- 写「当前行为」与「约定」，少写过时方案对比。  
- **本插件文档保持独立**：不特指、不链接工程内其它插件（消费方文档由对方维护）。  
- UE 机制细节以 README「利用到的 UE 知识点」为总览，细节下沉到 `10` / `20`。
