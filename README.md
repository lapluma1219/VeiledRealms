# VeiledRealms · 秘境行纪

仓库：[https://github.com/lapluma1219/VeiledRealms](https://github.com/lapluma1219/VeiledRealms)

## 这是一款什么游戏？

《秘境行纪》是一款奇幻题材的单人卡牌策略冒险游戏。玩家选择同行者，在分岔的旅途中探索秘境，通过收集卡牌、获取祝福和安排战斗中的行动顺序，迎战旅途尽头的敌人。

## 实机视频演示

[实机演示视频（29 秒）](https://github.com/lapluma1219/VeiledRealms/releases/tag/gameplay-preview-v1)

战斗演示 · 事件抉择 · 随机强化。视频文件见 Release 页面的 Assets。

## Demo 链接

[下载试玩 Demo v0.1（macOS · Apple Silicon）](https://github.com/lapluma1219/VeiledRealms/releases/tag/demo-v0.1)

2026 年 11 月 27 日冻结版本，约 111 MB。

## 持续开发版本链接

待发布。受开发进度影响，不保证随时可用。

## 游戏内容

- **三位同行者（v0.3 开发版）**：见习剑士通过锻造强化攻击；见习魔法师生成并堆叠火球施法；老牧师以失血和溢出治疗为背后灵充能。每位角色有7种职业卡牌，可在旅途中构筑不同搭配。冻结 Demo v0.1 仍保留单角色版本。
- **三层冒险**：每层7个节点，路线多次分叉、汇合，逐层挑战关底敌人。
- **卡牌战斗**：玩家与敌人的行动交错进行，出牌顺序影响攻防结果。
- **旅途成长**：24个事件分为通用池与楼层专属池，同一局不重复遇见；隐藏结果、风险战斗、商店与休息共同影响牌组和祝福。
- **完整单局流程**：包含角色选择、探索、战斗、奖励与最终结算，支持保存并继续冒险。

## 如何安装？

从上方 Demo 链接下载 macOS 压缩包，完整解压后启动游戏，无需安装 Unreal Engine。

- **当前试玩版仅支持 macOS（Apple Silicon）**：Demo v0.1 解压后打开 `ForgeTheBlade-Mac-Shipping.app`（冻结版本保留了改名前的应用文件名）。

仓库的源码压缩包不包含可直接运行的游戏。如需从源码开发，使用 Unreal Engine 5.8.4 打开 `VeiledRealms.uproject`；构建与打包脚本位于 `Scripts/`。

## 玩法说明

1. 开始冒险并选择角色，在地图上点击可前往的节点，确认后进入。
2. 战斗中悬停手牌查看效果，点击手牌，再点击出牌区的空槽安排动作。每轮体力有限，可以保留空槽。
3. 出击前可调整安排；未选中手牌时，点击已填入的卡牌可将其收回。确认后点击「出击」，按顺序结算双方行动。
4. 锻造提升本场战斗的砍杀伤害，战后重置；护盾抵挡伤害，剩余护盾在下一轮开始时清空。
5. 战斗之外可获取新卡牌和祝福，在行囊中查看牌组与已获得的效果。
6. 法师的法术溢流点击后消耗 1 点行动值，立即获得 3 张火球术（弱）；带【蓄力】的牌首张正常付费，叠在同名牌上时不额外消耗行动值。点击词缀可查看说明。
7. 老牧师的背后灵【神外之主】由实际失血的一半、全额溢出治疗充能，满 40 后释放 60 点伤害。祷告负责治疗，自绝主动失血，悲悯增加本回合受击失血并在回合末治疗；旅途中可选择强化治疗或自伤回复的成长路线。
8. 按 `Esc` 或点击「主菜单」暂停，选择「保存退出」保留进度；「直接退出」经确认后放弃本局进度。

## 项目结构

```text
VeiledRealms/
├── VeiledRealms.uproject           # Unreal Engine 工程入口
├── Source/VeiledRealms/            # 游戏源码
│   ├── VeiledRealmsGame.cpp        # 界面、交互与游戏流程
│   ├── VeiledRealmsGameMode.h      # 游戏模式入口
│   ├── VeiledRealmsRules.h         # 战斗规则、冒险状态与存档
│   ├── VeiledRealmsChecks.h        # 规则检查
│   ├── VeiledRealmsAutomation.cpp  # 引擎自动化测试入口
│   └── VeiledRealms.Build.cs       # 模块构建配置
├── Content/UIArt/                 # 背景、角色与卡牌素材
├── Config/                        # 引擎与项目配置
├── Build/Mac/Resources/            # macOS 打包配置
├── Scripts/                       # 构建、打包、测试与存档迁移脚本
└── Tests/                         # 独立规则与存档迁移测试
```
