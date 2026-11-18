# 锻剑 / ForgeTheBlade

UE **5.8.4** 原生C++ / Slate，Mac-first、单人整轮排牌肉鸽Demo。默认交付Shipping配置，避免本机Development配置出现的UE内存追踪初始化崩溃。

## 游玩

打包产物位于桌面独立目录 `ForgeTheBlade-Mac-Shipping`，双击 `ForgeTheBlade-Mac-Shipping/Mac/ForgeTheBlade-Mac-Shipping.app`。游戏不需要联网。

1. 地图公开整层路线。点击第一节点确定路线，此后只能顺本链前进。
2. 战斗时先点手牌，再点玩家槽。点已排入的牌再点槽可以换位；未选牌时点已填槽可撤销。
3. 每轮3体力，先安排整轮再执行；可留空，可快进执行。任一方死亡立即停止。
4. 锻造提升本战全部砍杀伤害；战后清零。护盾只保护紧接着的一次敌动作。
5. 战后选牌可跳过。精英另给祝福，休息回血，商店限购。三层终点为恶龙。
6. 自动存档；保存退出后再次启动恢复冒险。重新开始会先确认。

打包版存档保存在macOS本应用沙盒的 `Library/Application Support/Epic/ForgeTheBlade/Saved/ForgeRun-v2.sav`，不在Git仓库；当前开发包Bundle ID为 `com.YourCompany.ForgeTheBlade`。

支持中文界面、鼠标点击排牌与换位；暂未做拖放、音效与完整动画。所有画面为原创程序矢量占位，不使用杀戮尖塔素材。

## 初始配置

60生命 / 12金币 / 每轮5张手牌 / 3体力。8张起始牌：砍杀×5（1费5伤）、防御×2（1费6盾）、锻造×1（1费使本战砍杀伤害+1）。坚守为奖励牌（2费13盾）。铁匠使本局锻造单次增量变为2。

地图为v0.2固定邻接链：第一层2条、第二层3条、第三层2条；共12种完整路线，每层4–5步。候选和牌序随机但可同种子复现。

## 开发

项目源文件在 `Source/ForgeTheBlade`；规则、预览与实际结算共用 `ForgeRules.h`。

```bash
./Scripts/构建编辑器.sh
./Scripts/测试规则.sh
./Scripts/打包Mac.sh
./Scripts/渲染冒烟.py
```

默认打包Shipping；如需开发包可显式设置 `BUILD_CONFIG=Development`，但当前不建议将该配置用于试玩。默认引擎 `~/Applications/UE_5.8`，可用环境变量 `UE_ROOT` 替换。双击 `.uproject` 可打开工程；`Scripts/启动编辑器游戏.command` 运行独立游戏窗口，不是PIE。

日志、测试报告与中间文件均在被Git忽略的 `Saved` 下；不要将打包目录移入仓库。`-ForgeSeed=数字` 从指定种子新开局。专用 `-ForgeSmoke=Map/Battle/Plan/Reward/Event` 参数启动无输入的渲染检查，截图后自动退出且不修改正常存档。

## 实现边界

- 保存本项目的全部确定性整数状态、牌堆顺序、已选候选及随机源；执行过程中恢复保持锁定，从已保存的动作游标继续，不能重新编辑。
- 目前同名卡没有升级或差异属性，以独立牌堆元素和每轮手牌下标表示实例，确保一张手牌每轮只用一次。
- 共享一个持久随机源而非独立子流；同版本同种子同操作确定，预览不消耗随机源。将来新增内容可能改变后续随机结果，不承诺跨版本复现。
- 这是UI优先切片，无需蓝图/uasset制作流程；引擎Entry地图承载原生GameMode与Slate。可在UE中继续迭代场景。
- 未公证的开发包，未承诺其他Mac无提示分发。详见 `Docs/验收记录.md`。
