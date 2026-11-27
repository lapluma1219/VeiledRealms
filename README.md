# VeiledRealms · 秘境行纪

仓库：https://github.com/lapluma1219/VeiledRealms

UE 工程、C++ 模块、构建目标与应用统一命名为 VeiledRealms，中文显示名称为《秘境行纪》。首次启动新版前、关闭旧版应用后，可运行 `python3 Scripts/迁移旧存档.py` 一次性迁移旧存档；旧存档格式标记保留兼容。冻结的简历 Demo 不受此迁移影响。

UE **5.8.4** 原生C++ / Slate，Mac-first、单人整轮排牌肉鸽Demo。默认交付Shipping配置，避免本机Development配置出现的UE内存追踪初始化崩溃。

## 游玩

打包产物位于桌面独立目录 `VeiledRealms-Mac`，双击 `VeiledRealms-Mac/Mac/VeiledRealms-Mac-Shipping.app`。游戏不需要联网。

1. 地图公开节点类型与连线，进入后才揭示具体事件和选项。共同起点后选择分路，关底重新会合。
2. 战斗时先点手牌，再点玩家槽。点已排入的牌再点槽可以换位；未选牌时点已填槽可撤销。
3. 每轮3体力，先安排整轮再执行；可留空，可快进执行。任一方死亡立即停止。
4. 锻造提升本战全部砍杀伤害；战后清零。护盾在本回合内持续有效，受击扣除抵挡量，下一轮开始时清空。
5. 战后选牌可跳过。精英另给祝福，休息回血，商店限购。三层终点为恶龙。
6. 自动存档；保存退出后再次启动恢复冒险。重新开始会先确认。

打包版存档保存在macOS本应用沙盒的 `Library/Application Support/Epic/VeiledRealms/Saved/VeiledRealmsRun-v3.sav`，不在Git仓库；当前开发包Bundle ID为 `com.YourCompany.VeiledRealms`。

支持中文界面、手牌悬停放大、点击排牌与换位、攻击平移与受击反馈。尚未实现拖放、音效和骨骼动画。背景、角色与卡牌插画为 AI 辅助生成，地图标记由代码绘制，详见 `Content/UIArt/README.md`。

## 初始配置

60生命 / 12金币 / 每轮5张手牌 / 3体力。8张起始牌：砍杀×5（1费5伤）、防御×2（1费6盾）、锻造×1（1费使本战砍杀伤害+1）。坚守为奖励牌（2费13盾）。铁匠使本局锻造单次增量变为2。

三层均为卷轴地图：共同起点、两条各含两个中间节点的分路、共同关底。共8种完整路线，每层4步；第三层恶龙为最终战，无第四层。候选和牌序随机但可同种子复现。

磨刃提供一次性祝福：下一次锻造提高砍杀伤害的效果 +1，触发一次后消耗，不增加卡牌数量。未触发时保留在行囊中。旧存档的营火永久加成转换为一次性磨刃；永久祝福独立保留。

主菜单为暂停弹窗（可按 Esc），包含规则、保存退出、直接退出。直接退出需二次确认，确认后清除本局存档及旧版回退存档。

## 开发

项目源文件在 `Source/VeiledRealms`；规则、预览与实际结算共用 `VeiledRealmsRules.h`。

```bash
./Scripts/构建编辑器.sh
./Scripts/测试规则.sh
./Scripts/打包Mac.sh
./Scripts/渲染冒烟.py
```

默认打包Shipping；如需开发包可显式设置 `BUILD_CONFIG=Development`，但当前不建议将该配置用于试玩。默认引擎 `~/Applications/UE_5.8`，可用环境变量 `UE_ROOT` 替换。双击 `.uproject` 可打开工程；`Scripts/启动编辑器游戏.command` 运行独立游戏窗口，不是PIE。

日志、测试报告与中间文件均在被Git忽略的 `Saved` 下；不要将打包目录移入仓库。`-VeiledRealmsSeed=数字` 从指定种子新开局。专用 `-VeiledRealmsSmoke=Map/Battle/Plan/Reward/Event` 参数启动无输入的渲染检查，截图后自动退出且不修改正常存档。

## 实现边界

- 保存本项目的全部确定性整数状态、牌堆顺序、已选候选及随机源；执行过程中恢复保持锁定，从已保存的动作游标继续，不能重新编辑。
- 目前同名卡没有升级或差异属性，以独立牌堆元素和每轮手牌下标表示实例，确保一张手牌每轮只用一次。
- 共享一个持久随机源而非独立子流；同版本同种子同操作确定，预览不消耗随机源。将来新增内容可能改变后续随机结果，不承诺跨版本复现。
- 这是UI优先切片，无需蓝图/uasset制作流程；引擎Entry地图承载原生GameMode与Slate。可在UE中继续迭代场景。
- 未公证的开发包，未承诺其他Mac无提示分发。详见 `Docs/验收记录.md`。

## 本机 Unreal MCP（2026-11-20 验证）

使用 UE 5.8 自带的实验性插件，已在 `.uproject` 中仅对 Editor target 启用 `ModelContextProtocol`、`EditorToolset`、`SlateInspectorToolset`、`AutomationTestToolset`。打开本工程编辑器后自动提供 `http://127.0.0.1:18778/mcp`，本机已验证仅监听回环地址；关闭编辑器后服务停止。Codex 已注册 `unreal-veiledrealms`，新会话可加载该连接；已有会话如未刷新工具，需要重新加载客户端。

已验证：工具发现、读取 Entry 场景对象、StartPIE/StopPIE、Slate Observe/Snapshot/Screenshot，以及通过键盘确认从开始页进入角色选择页。Slate Click 在本机此次测试中只聚焦，未完成页面切换，应检查实际快照，必要时使用 PressKey。MCP 调用必须串行，不要并行操作 UE 游戏线程。

自动测试通过 MCP 运行 `VeiledRealms.Rules.CompleteSuite`：Success，0 errors、0 warnings。未修改游戏规则或正式试玩包。插件开关与自动启动配置位于 `Config/DefaultEditorPerProjectUserSettings.ini`。

护盾在整轮内保留，受击扣除实际抵挡量，下一轮开始时双方护盾清空。敌人防御不再清除玩家护盾。未选择的地图路线保留清晰连线，以叉号和灰暗节点表示不可通行。

## 版本与平台

当前规则回归包含 90 项检查。简历 Demo v0.1 已于 2026-11-27 在本地独立冻结源码与 Mac 成品；本仓库继续开发。当前 Mac 成品为 Apple Silicon 架构，尚未完成公证及跨设备分发验收。

Windows 打包脚本：`Scripts/PackageWindows.ps1`。需在安装 UE 5.8.4 与兼容 C++ 工具链的 Windows 环境执行；目前尚无已验证的 Windows 成品。
