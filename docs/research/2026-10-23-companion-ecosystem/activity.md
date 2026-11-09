# 社区活跃度证据快照

采样日期：2026-10-23。来自 GitHub REST API；机器可读数据见 [activity-snapshot.json](activity-snapshot.json)，每项保留 API URL 与可取得的 commit SHA。日期为 UTC，不与本地日期混用。

## 方法与限制

- 每个项目尝试获取仓库元数据、默认分支最近 30 条提交、3 个 Release、最近更新的 10 个 Issue／PR。
- “作者／提交”指样本中已关联 GitHub 账号、排除账号名以 `[bot]` 结尾的作者数与提交数，不是项目总贡献者或完整 90 天活跃人数。无法识别的机器人和未关联账号仍有误差。
- Issue 样本包含 PR。“关闭／有评论／总数”只表明这些样本条目的状态，**不是解决率、维护者回应率或首次响应时间**。本轮没有完整审阅每条讨论。
- Release 列展示 API 返回样本首项，而非保证按发布日期排序的最新稳定版；完整列表在 JSON。GitHub Release 空列表也不代表没有 Steam、组件注册表或其他渠道发行。
- 部分请求遇到网络超时和未认证 API 限流，记录为未取到。未取到不算零；没有依靠推测补齐数据。随后网页补查部分活动页也未成功。
- `pushed_at` 可能由其他分支或 tag 更新触发，不替代默认分支提交日期。原始树快照的 SHA 与 commit 的含义不同，引用源码版本应使用本表 JSON 中明确标记的 commit SHA。

## 抽样结果

| 项目 | 默认分支最新提交 | 非 bot 作者／提交 | Release 样本首项 | Issue／PR 关闭／有评论／总数 | 仓库 push |
|---|---|---|---|---|---|
| [78/xiaozhi-esp32](https://github.com/78/xiaozhi-esp32) | 2026-10-23 | 5/30 | 未取到 | 1/3/10 | 2026-10-23 |
| [espressif/esp-brookesia](https://github.com/espressif/esp-brookesia) | 2026-10-15 | 3/30 | v0.4.2 2024-12-23 | 4/9/10 | 2026-10-15 |
| [stack-chan/stack-chan](https://github.com/stack-chan/stack-chan) | 未取到 | — | v2.0.1 2026-10-20 | 8/10/10 | 2026-10-20 |
| [m5stack/StackChan](https://github.com/m5stack/StackChan) | 未取到 | — | 无 GitHub Release 条目 | 9/6/10 | 2026-10-22 |
| [PetoiCamp/OpenCatEsp32-Quadruped-Robot](https://github.com/PetoiCamp/OpenCatEsp32-Quadruped-Robot) | 2026-09-08 | 3/30 | 无 GitHub Release 条目 | — | 2026-09-08 |
| [moonbench/catode32](https://github.com/moonbench/catode32) | 2026-10-23 | 1/30 | v0.10.0 2026-09-13 [预发布标志] | — | 2026-10-23 |
| [benda95280/TamaBouchi](https://github.com/benda95280/TamaBouchi) | 2025-07-08 | 1/24 | 无 GitHub Release 条目 | 0/0/0 | 2025-07-08 |
| [pollen-robotics/reachy_mini](https://github.com/pollen-robotics/reachy_mini) | 2026-10-22 | 3/30 | v1.12.0 2026-10-02 | 8/5/10 | 2026-10-23 |
| [moeru-ai/airi](https://github.com/moeru-ai/airi) | 2026-10-23 | 9/30 | v0.12.0-beta.6 2026-10-23 [预发布标志] | 5/9/10 | 2026-10-23 |
| [Open-LLM-VTuber/Open-LLM-VTuber](https://github.com/Open-LLM-VTuber/Open-LLM-VTuber) | 2026-05-15 | 5/30 | v1.2.1 2025-08-26 | 1/8/10 | 2026-05-15 |
| [Project-N-E-K-O/N.E.K.O](https://github.com/Project-N-E-K-O/N.E.K.O) | 未取到 | — | nightly 2026-10-02 [预发布标志] | — | 2026-10-23 |
| [LorisYounger/VPet](https://github.com/LorisYounger/VPet) | 未取到 | — | 无 GitHub Release 条目 | 5/7/10 | 2026-10-22 |
| [ayangweb/BongoCat](https://github.com/ayangweb/BongoCat) | 2026-10-22 | 4/30 | 未取到 | — | 未取到 |
| [zenghongtu/PPet](https://github.com/zenghongtu/PPet) | 未取到 | — | 未取到 | — | 未取到 |
| [OpenPetsHQ/openpets](https://github.com/OpenPetsHQ/openpets) | 未取到 | — | 未取到 | — | 未取到 |

## 怎么解释这些结果

- 小智、AIRI、Reachy Mini 的近期提交样本覆盖多位作者，且有对应工程与文档，可作为重点研究对象。AIRI 的发行还需区分预发布；不能按版本名字推断稳定性。
- Stack-chan 在 2026-10-20 有 v2.0.1 发行、Issue／PR 有近期更新，但提交列表未取到，贡献者近期分布保留未知。
- Brookesia 主分支近期有维护；GitHub Release 页面较旧，结合其分支与组件分发说明判断，不能只因 Release 日期旧就判停更。
- Catode32 最近 30 条提交主要来自一位作者：实现丰富、近期活跃，同时有单人维护风险。TamaBouchi 最近默认分支提交为 2025-07，更适合历史实现研究。
- Open-LLM-VTuber 最新默认分支提交为 2026-05，API 列出的正式发行在 2025-08；不要照抄文档“活跃开发”措辞当作当前维护强度。
- VPet 的 GitHub Release 列表为空，但官方文档有 Steam 与 MOD 分发；应分别看产品生态和仓库维护，不能单用 Release API 判断完整性。
- OpenPets 新地址为 OpenPetsHQ/openpets；旧 alvinunreal/openpets 已是兼容镜像，旧仓库数字不能用于评估当前社区。本轮新仓库 API 抽样未成功，因此其架构参考价值较高、维护强度的定量判断暂缺。
- PPet 的 2022 年发行时间来自[官方发行页](https://github.com/zenghongtu/PPet/releases)，不是本轮成功取得的 API 样本。BongoCat 当前平台承诺依 README，而不是 topic 标签。

后续做长期依赖决策，应补足至少 90 天提交／评审抽样，查看最近的构建失败与未解决兼容问题，并实际复现目标平台。此次排序是研究优先级，不是依赖采用或兼容认证。
