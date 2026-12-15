# 生活与质量更新 · Prison Quality of Life 1.6.22

[English](README.en.md) · [Steam 创意工坊](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843) · [安装与升级](#安装与升级) · [面板使用指南](docs/engineering/cheat-panel-1.6.21.md)

适用于《监狱建筑师》第一代 **Windows Steam 64 位版，构建 10630057**。可以只用建造、农业、物流或性能补丁，也可以单独启用游戏内作弊工具。用 **Prison QoL.exe** 选择功能并应用，以后从 Steam 正常启动，无需让管理器保持运行。

**[全部功能和使用方法](docs/Features.zh-CN.md)** · [管理器全部选项](#管理器全部选项与子选项索引) · [作弊面板上手](#作弊面板上手) · [原有 106 个字段](#游戏内作弊功能索引) · [扩展功能与使用条件](docs/engineering/cheat-expansion.md) · [源码构建说明](docs/SourceBuild.md)

**1.6.22 管理器从 Steam 创意工坊获取。** GitHub 本次只提供源码和说明。历史 Releases 中没有 1.6.22 安装包。

**订阅后还需手动应用。** 备份监狱，等待下载完成并退出游戏。打开 Prison QoL.exe，核对目录后勾选功能，点「应用」。只想改善经营时，保留「作弊」关闭。「全选」会包含作弊。

### 1.6.22 安装状态与诊断

- 顶部区分尚未应用、需要升级、有待应用的改动和已验证。「复查当前目录」从磁盘重读，未应用的勾选会被丢弃。
- 点「状态与诊断」查看实际写入的功能和备份状态。点「打开管理器目录」找随包指南。导出的文本只保存在本机，不含账号、路径或存档。可先自行查看再决定是否分享。
- 本版沿用 1.6.21 游戏补丁。管理器版本表示打开的程序版本。已验证且选项不变时可以直接启动。若发现旧补丁，核对选项后重新应用。
- 验收示例：勾选「地图物件取样」，应用后从 Steam 启动，载入备份监狱，将鼠标移到椅子上按中键。若已修改快捷键，用自定义键。建造栏应定位同款椅子，右键取消。
- 遇到文件占用时请关闭游戏和其他管理器，等 Steam 完成更新再复查。切换补丁前完成相关施工并等加派车离开。退订前保存退出，点「恢复原文件」，复查应显示未启用。还原不会撤销已保存的游戏操作。

## 游戏内作弊面板

- **更容易找功能。** 23 个分类、228 个功能入口分布在 60 个分区。按 **F3** 可直接找到 312 个可搜索字段中的某一项。同组的数值和开关在一起调整，搜索「售电价格」会定位到「收入倍数」中的售电一栏。
- **改动前能看清影响。** 面板分开显示「当前生效」和「待应用」。选择多间小屋后可以逐间查看可装数量。整图清运、地图拓展等操作需要核对后确认。组合设置只重试未完成的改动。
- **常用操作留在手边。** 收藏保存在本机，最近使用记录保留在本次会话中。点过地图上的物件或人物后，可以从「推荐」查找相关操作。推荐不会替你选择目标。齿轮菜单可关闭推荐和快捷金额。
- **自 1.6.17 以来的扩展。** [94 项扩展对照](docs/engineering/cheat-expansion.md)涵盖 206 个字段，列出工资、厨房供餐、五类农机、帮派领地、课程、发电、天气和时间推进等功能的适用条件。管理器采用无损压缩保留补丁与升级记录，应用图标提供 14 种尺寸。

## 安装与升级

**先核对版本。** 支持上述构建的原版、Tyr 1.5.0 默认修复组合，以及该组合加上 Tyr 的员工死亡士气衰减。管理器若提示版本不受支持，请核对目录与其他补丁。已启用 Tyr 同类士气补丁时，QoL 的对应选项不可重复勾选。[切换方法](#从-tyr-切换员工士气衰减)

### 从 Steam 创意工坊获取管理器

1. [订阅「生活与质量更新」](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)，启动游戏一次，等下载和同步完成，保存并完全退出。
2. 按 **Win + E** 打开资源管理器，把下方目录粘贴到地址栏，按回车。

   ```text
   %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
   ```

3. 双击 **Prison QoL.exe**。如果目录没有出现，先确认工坊下载已完成，再到 `%LOCALAPPDATA%\Introversion\Prison Architect\mods` 搜索该程序。工坊负责分发管理器，玩家无需在模组列表里启用脚本，也无需安装开发工具。

### 首次应用

1. 核对管理器显示的游戏目录和构建号。若安装了多个 Steam 库，可点「自动检测」。手选时，在 Steam 库右键游戏 →「管理」→「浏览本地文件」，再点管理器的「选择目录」，选中包含 `Prison Architect64.exe` 的文件夹。也可把文件夹或该程序拖进管理器。
2. 在「常用功能」「出货调度」「作物管理」「性能优化」「补丁修复」「作弊」中勾选所需项目。首次使用时，作弊及独立性能选项默认关闭。**「全选」也会勾选作弊工具**。只想使用普通补丁时请留意这个选项。
3. 点击「应用」。管理器校验游戏文件，把应用前的程序保存在游戏目录中的 `Prison QoL Backup`。看到成功提示后关闭管理器，从 Steam 启动。首次使用「出货调度」时，默认选择调度台、均衡取货和首选车长方案，调度台从 8 格开始。
4. 管理器右上角可切换简体中文与 English。「安装说明」介绍操作步骤，各项「详情」说明生效条件。程序同目录有[双语指南](docs/README%20-%20Prison%20QoL.txt) `README - Prison QoL.txt`。

### 升级和恢复

- **升级**　保存并完全退出游戏，保留 `Prison QoL Backup`。打开新版管理器，复查已装功能，按提示核对选项并应用。旧版农机统一免电设置会迁移为四类独立设置。Steam 更新或验证游戏文件后，可点「复查当前目录」重新查看补丁状态。
- **停用或恢复**　先处理相关施工和在途加派车辆，保存退出。取消某些勾选再点「应用」可以保留其他功能。点「恢复原文件」会还原首次应用前的原版或 Tyr 游戏程序。恢复程序无法撤回存档里已经完成的交易、扩地或收获。

## 作弊面板上手

1. 在管理器「作弊」页勾选「启用游戏内作弊工具」并应用。进入监狱后点击地图下方的「作弊」。第一次试用清运、扩地或快进前，建议先另存一份监狱。
2. 按 **F3** 输入 `售电价格`、`shoudianjiage` 或 `sdjg`，点击匹配项。把「售电」从 1 改为 2，只输入数字，按回车结束编辑，再点「应用改动」。此后实际售出的电按新价格结算，接收囚犯、出口和每日补助保持原值。
3. 想撤销这一栏时，用同一行的「恢复默认」。在「已启用的作弊」里可查看仍然生效的规则。查看完整的[面板操作和 60 个分区](docs/engineering/cheat-panel-1.6.21.md)。

| 想做什么 | 操作和结果 |
| --- | --- |
| 给多间小屋补货 | 搜索「补充小屋优质肥料」，输入每间 100 袋，框选几间小屋。左右翻页核对每间的位置、库存和余量。应用会给整个选区内符合条件的小屋补这种肥料，每间最多补到其上限。按 Esc 可放弃本次框选并保留原范围。 |
| 只改变太阳能发电 | 在「电力」的发电表里点太阳能一行的倍率或恒满功率。切换单元格保留倍率草稿，点「应用倍数」或「启用」才生效。只有太阳能和风力可选恒满功率。 |
| 给员工或囚犯满足需求 | 分别进入「员工」或「囚犯」，选人并勾选需求。默认只执行一次。勾选「持续满足」后，本次勾选的需求共用 1–720 游戏小时。冻结需求另有独立开关。 |
| 查看一笔款项 | 「财政」的加减款页面中，金额预设只填入草稿，提交后查看余额变化。**面板底部的 +10,000 和 −10,000 会立即记账**。政府补助预览显示未付基础额，最终余额变化以结算结果为准。 |
| 推进到未来的经营日 | 中间的日程、收支和事件会实际运行。停止快进只能阻止继续推进，已经发生的结果会保留。 |

**哪些设置能随存档恢复？** 手动保存和自动保存会把已应用、支持持久化的规则写进当前 `.prison`，包括余额锁定、独立倍率、限时需求及对象和区域规则。重新读档无需先打开面板，限时规则按存档中的游戏时间到期。切换监狱不带入上一所监狱的规则。旧存档没有记录时从关闭或原版倍率开始，已有研发前置豁免记录仍可读取。

要永久解除某项规则，在相应目标上取消后再保存。被移除或类型不匹配的电力对象在读档就绪后会被剔除。未提交的草稿、待确认操作和地图选区不会随监狱恢复。一次性加款、补货、收获或人物修改的结果随游戏正常保存，读档不会再次执行。

## 功能

| 开关 | 使用方法 |
| --- | --- |
| **砍树后不留树桩** | 用游戏自带的方式安排拆树。工人砍完后照常产出木材，该位置不会生成新树桩。存档里已有的树桩照常拆除。 |
| **自动替换已安装的旧门** | 选择新门或墙壁，单击已安装的单格门或双格门实际占用的任一格。墙壁工具也支持拖动。游戏安排工人施工，新门或墙体成功建成后才移除旧门。 |
| **建门和墙前自动清理树木** | 墙线可直接拖过树木。无障碍墙格可先施工，门在整个占地清理后施工。同种墙体计划重叠时只提交新增格。 |
| **地图物件取样** | 在管理器勾选并应用。把光标移到地图上已放置的可建造物件上，按鼠标中键进入该物件的建造预览。 |
| **均衡取货** | 在管理器的「出货调度」下勾选此项并应用，然后在出货调度台里打开「均衡取货」。垃圾和出货物品都有积压时，加派车交替取货。此选项也兼容独立的 **Outbound Logistics - Dispatch** 模组。 |
| **员工死亡士气惩罚逐渐消退** | 从首次产生尚未消退的惩罚开始，每过 1,440 个游戏分钟减轻 1 点。衰减状态随当前游戏世界重置，员工死亡统计、无事故计时和奖励沿用原版逻辑。 |
| **修复改造计划进度保存** | 让「三振出局计划」和「鲜花疗法」沿用课程额定人数，避免课程刷新名单时清空已报名学员的进度。 |
| **修复批量复制建造后持续掉帧** | 「补丁修复」中的选项，默认开启。应用后自动释放复制建造施工标记用过的 OpenGL 缓冲。 |
| **农作物喷洒装置自动施肥** | 默认开启。在「作物管理」设置。喷洒装置按目标地块所在种植区取用政策指定的肥料，每施肥一格用掉一袋。 |
| **喷洒播种与自动购种** | 在「作物管理」开启。喷洒装置按地块记录补种，消耗该地块所属种植区小屋里的对应种子。按农业政策自动购买的种子直接计入该小屋库存。 |
| **调整小屋肥料和种子容量** | 在「作物管理」开启。肥料、果实种子和农作物种子分别设置每种物资在一座小屋内的上限。 |
| **肥料自动补货** | 在「作物管理」单独开启，再到「报告 → 政策 → 农业政策」设置肥料类型、每次购买量和补货频率。肥料直接计入小屋库存，成功后才扣款。 |
| **自动装置频率** | 在「作物管理」开启，再到「报告 → 政策 → 农业政策」选择原版、30 游戏分钟或 1 至 24 游戏小时。 |
| **农业自动化优先** | 在「作物管理」开启。优先使用满足运行条件、能处理目标的农业装置，保留人工补位。 |
| **作物、花卉和果树损坏后自动补种** | 默认开启。在农业政策中启用「不间断种植」，按记录补种花园、果园、农田和菜园中的植株。 |
| **搜查不破坏植物** | 默认开启，农田、菜园、花卉和果树分别可选。被保护的类别免受搜查附带伤害，搜查仍照常执行。 |
| **逻辑桥信号传播优化** | 默认关闭。退出游戏，在管理器独立勾选后点击「应用」，再从 Steam 启动。传播遍历较大电路时按格查询已访问位置，沿用原版邻格顺序和存档格式。 |

关闭施工补丁或恢复应用前版本前，请先完成或取消相关施工任务。继续进行跨存档的施工时，请保持相应补丁开启。

### 地图物件取样 / Pick Map Object

此选项默认关闭。退出游戏，在管理器勾选「地图物件取样」，按需在下方选择鼠标中键或 `I`、`J`、`K`、`L`、`M`、`N`、`U`、`V`、`Y`，点击「应用」后从 Steam 启动。

将光标移到地图上已放好的床、门等物件，或已建成的墙壁、地板上，按快捷键。即使当前在地基、员工等其他建造栏，或建造栏已关闭，游戏也会打开目标所属的「物品」「墙壁和门」「地板」或「公用设施」栏并选中目标。物件与地板重叠时，优先取样可建造的物件。将光标移到可放置的地块即可查看预览，再用原版操作旋转和放置。取样沿用原版的研究解锁和内容限制。光标下没有可取样的目标时，中键继续执行游戏原有操作。

取样后，建造栏会滚动到所选条目并高亮显示。筛选条件与目标冲突时，先调整物件类型或内容包筛选，目标仍被搜索词隐藏时再清空搜索词。使用自定义键时，在搜索框里输入文字仍按原来的方式操作。

**Pick Map Object** is off by default. With the game closed, enable it in the manager and choose Middle Mouse or `I`, `J`, `K`, `L`, `M`, `N`, `U`, `V`, or `Y`. Click Apply, then start the game through Steam.

Point at a placed object, finished wall, or floor tile and press the shortcut. The game selects it and opens Objects, Walls & Doors, Flooring, or Utilities, even from another menu such as Foundations or Staff or with all build menus closed. A buildable object under the pointer takes precedence over the floor. Move to a valid tile to see the preview, then rotate and place it with the stock controls. The game's research unlocks and content restrictions still apply. Middle Mouse retains its stock action where there is no eligible target.

The build menu scrolls to and highlights the selected entry. It adjusts incompatible object-type or content-pack filters first and clears the search only if the entry is still hidden. Custom keys still type normally in the search box.

### 右键取消选中物品 / Right-click to Deselect Build Item

退出游戏，在管理器的「常用功能」中勾选「右键取消选中物品」并点击「应用」。在建造栏选中物品或使用地图取样后，在地图上右键单击即可取消预览和高亮。原版同一次右键触发的任务取消先执行，随后清除建造选中。当前建造栏、标签页和搜索条件会保留。墙壁、门、地板和普通公用设施也可以这样取消。按住右键拖动、搬动物件和公用设施连线工具仍按原版操作。

Close the game, enable **Right-click to deselect build item** under **General**, and click **Apply**. After selecting an item in a build menu or picking one from the map, right-click the map to clear its preview and highlight. Any stock task cancellation triggered by the click runs first. The build menu, tab, and search stay open. This also works for walls, doors, flooring, and ordinary utilities. Right-button dragging, moving objects, and utilities connection tools keep their stock controls.

### 拼音搜索 / Pinyin Search

退出游戏，在管理器勾选「拼音搜索」并点击「应用」。从 Steam 启动后，在物品、房间、墙壁、地板或快速建造栏的原版搜索框里输入中文名称、无声调拼音或拼音首字母。用 `guidian` 或 `gd` 可以找到「跪垫」，用 `xing xing shi` 或 `xxs` 可以找到「行刑室」。拼音不区分大小写，`ü` 也可以写成 `v`。首字母可能匹配多个条目，原版分类筛选、研究和 DLC 限制照常生效。

Close the game, enable **Pinyin search** in the manager, and click **Apply**. Launch through Steam and use the existing search box in Objects, Rooms, Walls, Flooring, or Quick Builds. Search by the displayed name, toneless Pinyin, or Pinyin initials. For example, `guidian` or `gd` finds 跪垫 (Prayer Mat), and `xing xing shi` or `xxs` finds 行刑室 (Execution). Matching ignores case, and `v` can stand for `ü`. Initials may match several entries. The game's category filters, research requirements, and DLC restrictions still apply.

拼音数据随补丁离线提供，采用 Unicode 17.0.0 Unihan。 / The patch bundles offline pronunciation data from Unicode 17.0.0 Unihan. [Unicode license](features/pinyin_search/LICENSE-UNICODE.txt)

### 帮派囚犯分类 / Prisoner Gang Categories

退出游戏，在管理器的「常用功能」中勾选「帮派囚犯分类」并应用。经典模式显示红帮、绿帮和蓝帮。新版帮派模式显示毒蛇帮、碎骨帮和豺狼帮。两种模式都可选择「所有帮派」，涵盖三个帮派的成员。

- **部署分区**。解锁部署后，在原版囚犯分类旁选择帮派图标，再左键点击目标分区来设置通行范围。右键点击分区清除帮派限制。刑级和帮派限制分别保存。巡逻页使用原版巡逻工具。
- **自定义区块**。在「部署 → 自定义区块」里同时选择允许通行的刑级和帮派，再点击地图区块。两组条件都设定时，进入的囚犯需要同时符合。勾选「所有帮派」会选中三个帮派。
- **牢房分配**。游戏在原版牢房复核时检查已有的帮派分区。有符合刑级、房型、容量和通行条件的帮派牢房时，现有住户也可换房，狱警按原版押送工单接手。
- **食堂分配**。自动食堂分配会检查候选食堂能否接纳监区允许的全部帮派，共享食堂仍可作候选。厨房的供餐连线、洗衣配送和手动指定的后勤连线沿用原版。
- **紧急命令**。自由开火、搜查、防范禁闭、点名和上锁囚禁的区块选项使用与部署相同的帮派徽记。先在部署划定帮派区块，自由开火按目标囚犯所在的区块判断，防范禁闭关闭所选区块内的门。搜查、点名和上锁囚禁按帮派身份筛选囚犯。
- **定时搜查**。在支持定时搜查的搜查命令里，点「自定义日程表」，用「目标区域」选择一个帮派或「所有帮派」，再设开始时间和频率并保存。监狱存档会保留这些日程。
- **改造方案日程表**。从报告打开方案调度器，在原版分区下拉框内按帮派分区查看课程。选「所有帮派」时，共属多个帮派的房间只列一次。

Close the game, enable **Prisoner gang categories** under **General**, and apply the patch. Legacy mode shows Red, Green and Blue. Enhanced modes show the Vipers, the Bone Breakers and the Jackals. Both modes include **All Gangs**, which targets members of all three.

- **Deployment sectors**. With Deployment unlocked, choose a gang icon beside the standard prisoner categories and left-click a sector to assign access. Right-click to clear the gang restriction. The prison keeps security designations and gang access separately. Patrol uses the stock patrol tools.
- **Custom Sector**. Under **Deployment → Custom Sector**, select the allowed security levels and gangs, then click a sector. When both filters are set, prisoners must meet both. All Gangs selects all three gangs.
- **Cell allocation**. The game's normal housing review checks existing gang designations. Current occupants can move to suitable gang cells subject to the stock security, room, capacity, and access checks. Guards use the normal escort jobs.
- **Canteen allocation**. Automatic links require a canteen to admit every gang permitted in the cell block. Shared canteens remain eligible. Kitchen supply, laundry delivery, and manual logistics links use the stock systems.
- **Emergency commands**. Freefire, searches, Lockdown, Roll Call, and Bangup use the same gang emblems as Deployment. Mark gang sectors in Deployment before issuing a scoped Freefire or Lockdown order. Freefire checks the target prisoner's current sector, and Lockdown closes doors in the selected sectors. Searches, Roll Call, and Bangup target gang members.
- **Scheduled searches**. Open the custom schedule from a search command that supports scheduling. Choose a gang or All Gangs under **Targeted Area**, set the start time and frequency, and save. These schedules are stored in the prison save.
- **Program Scheduler**. Open the Scheduler under Reports and use its sector dropdown to filter programs by gang sector. All Gangs lists rooms shared by multiple gangs once.

### 逻辑桥信号传播优化 / Logic Bridge Signal Propagation

这项优化适用于使用逻辑桥连接较长线路或大片连通电路的监狱。每次传播达到 32 个已访问格后，才尝试为本次调用启用位图。地图超过 262,144 格、无法分配位图或尺寸不符时沿用原版查找。勾选和取消都应在游戏退出后点击「应用」。

This option is off by default. Close the game, select **逻辑桥信号传播优化** (Logic Bridge Signal Propagation), click Apply, and start through Steam. The per-call bitmap becomes eligible after the first 32 visited tiles. Maps above 262,144 tiles and calls with an unavailable bitmap use the stock lookup. The option preserves the signal write order and the save format.

[隔离存档测试结果 / Isolated-save test results](性能分析/10630057/logic-bridge-live-ab.md)

[性能复核与开关调整 / Performance review](性能分析/10630057/performance-review.md)

### 自动保存、课程重排与员工栏 / Autosave, Reform Scheduling, and Staff Overview

保存并退出游戏。打开 **Prison QoL.exe**，在「性能优化」选择自动保存和讲师查找选项，在「常用功能」选择员工信息栏。点击「应用」后从 Steam 启动游戏。

- **自动保存文本写入优化**位于「性能优化」，默认关闭。它合并存档格式化时重复写出的空格，缩短大型存档保存时的卡顿。启用后，自动保存仍沿用游戏设置中的间隔。
- **改造课程讲师查找优化**位于「性能优化」，默认关闭。排课时提前排除类型不匹配的物件，保留原版讲师选择。收益集中在大型监狱重排课程的那几帧。
- **员工信息栏**默认关闭。进入存档后，在顶部警卫与囚犯计数之间查看其他员工的「待命人数／总人数」。悬停可查看整体状态，以及各岗位的总数、忙碌、需要休息、休息中和待命人数。处理工单和定点安排均计入忙碌。「需要休息」可与忙碌或待命重叠。

Save and quit. In **Prison QoL.exe** choose autosave and instructor lookup under **Performance**, and the staff overview under **General**. Click **Apply** and launch through Steam.

- **Autosave text writing optimization** is under **Performance** and off by default. It batches repeated padding written during save formatting to shorten the stall on large saves. The game keeps its configured autosave interval.
- **Reform program instructor lookup optimization** is under **Performance** and off by default. It skips unrelated object types early and preserves stock instructor choices. The benefit is concentrated in frames where a large prison reschedules its programs.
- **Staff overview** is off by default. The counter between guards and prisoners shows other employees on standby and the total employed. Hover for overall totals and each role’s busy, break needed, resting, and standby counts. Busy includes current jobs and area assignments. Staff who need a break can also be busy or on standby.

### 修复批量复制建造后持续掉帧 / Fix Sustained FPS Loss After Bulk Cloning

保存并退出游戏，打开 **Prison QoL.exe**，在「补丁修复」中确认该项已勾选，然后点「应用」，从 Steam 启动。启用后，游戏每次绘制复制建造的施工标记都会释放用过的 OpenGL 缓冲。原有存档可以继续玩。取消勾选并应用后，管理器会记住关闭设置。

Save and close the game, then open the local **Prison QoL.exe**. Under **Bug fixes**, leave **Fix sustained FPS loss after bulk cloning** checked, click **Apply**, and start the game through Steam. The fix releases temporary OpenGL buffers after drawing Clone construction markers. Existing saves remain usable. To turn it off, uncheck the option and click **Apply**. The manager remembers this choice.

[3× 隔离长测与施工复核 / 3× isolated run and construction checks](性能分析/10630057/construction-marker-buffer-cleanup-3x-20261125.md)

### 作物管理 / Crop Management

保存并退出游戏，打开 **Prison QoL.exe**。打开「作物管理」总开关，再勾选所需子项，点击「应用」，从 Steam 启动。关闭总开关会停用全部九项子功能，并记住勾选和容量设置。自动施肥、自动补种和搜查保护默认勾选。肥料订购、小屋容量和自动收集器箱位扩容默认关闭。

- **农作物喷洒装置自动施肥**。在「房间」划出农田或菜园，用「物品」放置小屋和农作物喷洒装置，再用「公用设施」接通供水。在「报告 → 政策 → 农业政策」通过「不间断施肥」选择肥料类型，可用「肥料自动补货」补充小屋库存。原版施肥工单仍能运送和使用其他来源的肥料。喷洒装置浇水时会为范围内符合条件且尚未施肥的作物施肥。每成功施肥一格消耗一袋，同一区域的多台装置共用库存。没有可用的所选肥料时只喷水。
- **调整小屋肥料和种子容量**。在三个输入框分别填写肥料、果实种子和农作物种子每种的容量。默认值为 2,000 袋、200 粒和 500 粒，每项可设 1–5,000。堆肥和优质肥料各自使用肥料上限，每种种子也各自计数。花卉种子使用农作物种子的上限。启用后每间小屋有六个共用箱位，可同时存放四种种子和两种肥料。已入库物资仍可使用并随存档保存，后续入库和采购按新上限判断。
- **肥料自动补货**。在管理器开启后，从游戏打开「报告 → 政策 → 农业政策」。先在「不间断施肥」选堆肥或优质肥料，再拖动「每次购买肥料」的标尺。最左端为「关闭」，开启后可选每间小屋每次 100 至 2,000 袋，每档 10 袋。检查补货时，只向位于有效种植区的小屋购买，实际数量受该种肥料的剩余容量、可用箱位和资金限制。例如容量和购买量都为 2,000 袋，已有 300 袋堆肥时，本次最多可买 1,700 袋堆肥。
- **自动采购直接入库**。肥料和种子购买后直接计入采购小屋的库存，按实际成功入库的数量扣款。小屋不能接收时不扣款。采购完成后即可使用这些物资，无需等货车、工人或农民。游戏的其他物资仍按原有配送和搬运流程处理。
- **小屋人工备用量**。在「报告 → 政策 → 农业政策」中，开启「肥料自动补货」后可调「小屋肥料人工备用量」，开启「喷洒播种与自动购种」后可调「每种种子人工备用量」。每间符合条件的小屋按品种分别计算，两项都可设 0–100，默认每种肥料 100 袋、每种种子 10 粒。打开单间小屋的选项，可在跟随政策、0、10、25、50 和 100 之间切换。备用物资使用小屋现有箱位。每项人工工单只领一份，已领取、待退回的物资仍计入补货库存。启用小屋容量扩充时，悬停可看设备、人工和已领取的数量。备用和领用记录随监狱保存。
- **小屋箱位满时**。肥料和种子按品种计量，同时共用小屋的实体箱位。新增物资必须能并入对应库存或放进空箱位。若小屋存满了不同的物资，新的品种需等一个箱位腾出来。
- **肥料补货频率**。在相同页面可选每 30 游戏分钟，或每 1、2、4、8、12 个游戏小时，或每 1、2、3、5、7 个游戏日检查一次。默认每 2 个游戏小时。购买量和频率随存档保存。旧存档已启用的库存门槛会迁移为每次 100 袋，之后可按需要重新设置每次订购量。
- **查看小屋库存**。开启自定义容量后，悬停小屋可查看每种已入库肥料和种子的数量及上限。例如「堆肥：410/2000」表示还能存 1,590 袋堆肥。
- **扩充农作物自动收集器箱位**。初级和高级收集器原版各有 5 个箱位，可统一改成 2×、3× 或 4×，分别为 10、15、20 个真实箱位。每箱容量沿用原版。20 是原版存档可记录的箱位数。调低倍率前可以先清空收集器。
- **自动装置频率**。在管理器中开启这一项，再到「报告 → 政策 → 农业政策」打开同名下拉框。选「原版」、每 30 游戏分钟或每 1 至 24 游戏小时中的一个整小时。设置适用于农作物喷洒装置、自动收割类装置和初级／高级自动收集器，随监狱存档保存。装置仍需满足原版启动条件。
- **农业自动化优先**。勾选后，只有满足运行条件、覆盖目标的农业装置才会优先接手。喷洒装置会按可用水源和下一轮时间安排浇水，作物等不到下一轮时交给农民。自动收割沿用原版可收割范围和成熟判定。自动收集器可以在自身有空间时优先收起范围内的作物，容量和收集对象沿用原版规则。施肥和播种分别还需要启用对应功能。员工已接手的工单继续执行。
- **喷洒播种与自动购种**。在管理器的「作物管理」勾选此项并应用，管理器会一并勾选自动补种。在游戏的「报告 → 政策 → 农业政策」开启「不间断种植」。把小屋和农作物喷洒装置放在种植区内并为装置接通水源。覆盖内有品种记录且同区小屋有对应种子的空地，优先交给喷洒装置。每成功播种一格消耗一粒。没有品种记录的空地会保持原样。缺种、无法喷洒或本轮未能播种时，农民可按原流程补位。已有员工接手的种植工单继续执行。
- **收割后补喷**。上述播种设置也适用于自动镰刀和移动收割装置。收获结算并清理旧苗后，供水正常的喷洒装置对覆盖内的收割格补做一次播种和浇水。成功补种每格消耗同区小屋的一粒对应种子。开启自动施肥且有政策指定的肥料时，每格再消耗一袋。供水、覆盖、库存和地块须满足原有条件。正常喷洒周期照旧。
- **自动购买种子**。在同一页拖动标尺，选择每间小屋每种 1 至 100 粒，最左端关闭采购。「种子购买频率」可选每 30 游戏分钟或每 1 至 24 个游戏小时，默认每 2 小时。每间小屋按本区现有植株、待补种记录和原版种植工单确定品种，优先补充有待补种且缺货的品种。购买量受当前剩余容量、箱位和资金限制，成功买到的种子立即计入该小屋库存。购买量、频率和库存随存档保存。
- **作物、花卉和果树损坏后自动补种**。在「报告 → 政策 → 农业政策」开启「不间断种植」。果园、花园、农田和菜园的植株失效时，补丁在清运前记下原地块和品种。农田和菜园正常收获后同样保留接续种植记录。即使缺种、缺钱或已有冲突工单，待补种记录也会随监狱存档保存。条件恢复后按原版种子采购和施工流程补种，新植株种下后清除记录。主动清除、改划区域或安排其他品种可结束该格的自动补种。更新前已失去品种记录的空地需要手动选种。
- **搜查不破坏植物**。按受到附带伤害的植物类型设置，四项分别是农田作物、菜园作物、花卉和果树。勾选的类别直接跳过搜查伤害的随机判定。警卫仍执行搜查和查扣违禁品，未保护的植物仍按原版概率受损。关闭总开关会暂停所有类别的保护，管理器会记住类别勾选。

施肥、播种和农民派工共用「自动装置频率」的喷洒周期。一台装置的覆盖范围可跨多个种植区，每格使用其所属种植区的小屋库存。一个区域缺料时，装置仍可为其他有料的区域作业。装置使用「不间断施肥」选中的肥料，缺少该类型或关闭施肥时继续喷水。启用「农业自动化优先」后，设备为下一轮符合条件的工单预留物资。已启用自动补货且尚无人接单时，预先关联了其他区域料箱的施肥工单也可用本区库存完成。断水、缺料或错过喷洒时，员工可接手。员工已经接下的工单和手动提高优先级的工单照常执行。

Save and close the game, then open the local **Prison QoL.exe**. Open **Crops** and turn on **Crop Management**, select the options you want, click **Apply**, and launch through Steam. Turning off the group deactivates its nine options and keeps your selections and capacities. Sprinkler fertilization, replanting, and search protection are on by default. Fertilizer orders, shed capacity, and auto-gatherer box slots are separate opt-ins.

- **Crop sprinkler auto-fertilization**. Zone a Farming Field or Vegetable Allotment, place a Shed and Crop Sprinkler from Objects, and connect the water supply through Utilities. Choose the fertilizer type under **Reports → Policy → Farming Policy → Continuous Fertilizer**. Use **Automatic fertilizer restocking** to supply the shed, or use native fertilizer jobs for supplies from other sources. During watering, the sprinkler fertilizes eligible crops in range, spending one bag per successfully fertilized tile from the area's shared stock. It keeps watering when the selected fertilizer runs out.
- **Adjust shed fertilizer and seed capacity**. Enter a per-type limit for fertilizer, fruit seeds, and crop seeds, from 1 to 5,000. The defaults are 2,000 bags, 200 seeds, and 500 seeds. Compost and high-quality fertilizer each get the same separate limit. Each seed variety has its own limit, and flower seeds use the crop seed setting. This option gives each shed six shared slots, enough for four seed varieties and both fertilizer types. Lower limits apply to new intake and purchases. Stock already in the shed remains usable and saves with the prison.
- **Automatic fertilizer restocking**. Enable the option in the manager, then open **Reports → Policy → Farming Policy** in the game. Select compost or high-quality fertilizer in **Continuous Fertilizer**. Drag **Fertilizer per order** to set the requested amount per shed from 100 to 2,000 bags in steps of 10. The far-left position turns it off. Each check buys for sheds in valid growing areas, within the spare capacity for that type, available box slots, and funds. With a capacity and purchase limit of 2,000 bags and 300 bags of compost in stock, that shed can buy up to 1,700 bags of compost.
- **Direct shed purchases**. Auto-bought fertilizer and seeds go directly into the purchasing shed. Only the amount successfully stored is charged. A shed that cannot take stock incurs no charge. Supplies are usable immediately, without waiting for a truck or staff hauling. Normal delivery and hauling handle other supplies.
- **Shed reserves for staff**. In **Reports → Policy → Farming Policy**, **Automatic fertilizer restocking** enables the **Manual fertilizer reserve** ruler and **Sprinkler sowing and seed orders** enables **Seed reserve per type**. Set each from 0 to 100. The defaults are 100 bags for each fertilizer type and 10 seeds for each variety at each eligible shed. Open an individual shed’s options to inherit policy or select 0, 10, 25, 50, or 100. The two shares use the same shed slots. Each staff job receives one matching unit. Issued and returning supplies count toward restocking until consumed. With expanded shed capacity enabled, hovering shows the amounts for devices, staff, and outstanding withdrawals. The prison saves settings and outstanding withdrawals.
- **When a shed has no free box slots**. Fertilizer types and seed varieties have separate quantity limits and share the shed's physical slots. New supplies need room in matching stock or a free slot. A shed filled with distinct supplies needs to free a slot before it can receive a different type.
- **Fertilizer restock frequency**. Choose every 30 in-game minutes, every 1, 2, 4, 8 or 12 in-game hours, or every 1, 2, 3, 5 or 7 in-game days. The default is every 2 hours. The amount and frequency are stored with the prison. An enabled stock threshold from an older save starts at 100 bags per order. You can set a new amount from Farming Policy.
- **Read shed stock**. Enable custom capacity and hover over a shed to see stock and capacity by fertilizer type and seed variety. Compost at 410/2000 leaves room for 1,590 bags.
- **Expand crop auto-gatherer box slots**. Basic and advanced auto-gatherers start with five slots each. Choose 2×, 3×, or 4× for 10, 15, or 20 actual box slots. Each box retains its original capacity. The stock save format records up to 20 slots. Empty the gatherers before selecting a lower multiplier if you use the box controls to retrieve items.
- **Farm automation interval**. Enable this option in the manager and open the **Automation Interval** dropdown under **Reports → Policy → Farming Policy**. Choose **Original timing**, 30 in-game minutes, or a whole-hour interval from 1 to 24 in-game hours. This setting applies to crop sprinklers, automatic harvesting equipment, and basic and advanced auto-gatherers. It is saved per prison. Devices still require their normal operating conditions.
- **Prioritize farm automation**. Machines get the first chance when they can operate and reach the target. Crop sprinklers check water supply and the next cycle before taking priority. Farmers can water crops that cannot wait. Automatic harvesting uses stock maturity and coverage rules. Auto-gatherers get first chance on eligible produce in range when they have storage space. Enable the separate sprinkler options for fertilizer and sowing. Staff continue jobs they have accepted.
- **Sprinkler sowing and seed orders**. Enable and apply this option under **Crops**. The manager also enables automatic replanting. Turn on **Continuous Planting** under **Reports → Policy → Farming Policy**. Place a Shed and a Crop Sprinkler in the growing area, then connect the water supply. Working sprinklers get priority on recorded empty tiles in range when a shed in that area has a seed of the right species. Each successful planting uses one seed. Tiles without a record stay empty. Farmers can handle eligible tiles if the sprinkler cannot reach them, runs out of seeds, or misses its cycle. Staff continue jobs they have already accepted.
- **Post-harvest sprinkler pass**. The same sowing options apply to the automatic scythe and mobile harvester. Once the harvest is complete and the old crop has been cleared, a watered sprinkler makes one extra pass to sow and water the harvested tile in range. Each successful tile uses one matching seed from a shed in the same area. It also uses one bag of the selected fertilizer when auto-fertilization is enabled and stock is available. The usual water, coverage, stock, and tile checks apply. Regular sprinkler cycles continue as before.
- **Auto-buy seeds**. On the same page, set the ruler to 1–100 seeds per variety per shed, or move it to the far left to turn off purchasing. Set **Seed purchase frequency** to 30 in-game minutes or a whole-hour interval from 1 to 24 in-game hours. The default is 2 hours. Each shed buys for planted crops, replanting records, and native planting plans in its area. Varieties awaiting replanting with no stock take priority. The amount is capped by the shed's current storage space and the prison's funds. Successful purchases go directly into that shed. The amount, frequency, and stock are saved with the prison.
- **Replant damaged crops, flowers and fruit trees**. Enable **Continuous Planting** in **Reports → Policy → Farming Policy**. When plants are lost in an orchard, flower garden, field or allotment, the patch records the tile and original species before removal. It also records the next planting after normal field and allotment harvests. Pending replacements save with the prison even when seeds, funds or a clear tile are unavailable. The pending entry stays until the replacement is planted through the stock seed and construction workflow. Clearing or rezoning a plot, or planting another species, ends its pending replacement. Plots whose former species was already lost before the update require manual planting.
- **Protect plants during searches**. Field crops, vegetable allotment crops, flowers, and fruit trees are separate choices. Protected plants skip the random damage roll. Other plants keep the original damage probability. Searches and contraband confiscation still run. Turning off protection retains the selected categories for later use.

Fertilization, planting, and farmer scheduling share the sprinkler interval. One sprinkler can cover multiple growing areas. Each tile uses the shed in its own growing area, and a shortage in one area leaves the others eligible. Sprinklers use the type selected under **Continuous Fertilizer** and keep watering when that type runs out or fertilizing is disabled. With **Prioritize farm automation** on, sprinklers reserve supplies for jobs they can finish in the next cycle. If automatic restocking is enabled, an unclaimed fertilizer job can use local stock even if the game has linked it to a crate in another area. Staff can take over if water or supplies run out or the sprinkler misses its cycle. Staff keep jobs they have accepted or that the player has prioritized.

### 自动替换已安装的旧门 / Replace Installed Doors

应用「自动替换已安装的旧门」后，选择另一种单格门或双格门，单击旧门占用的任一格。用墙替换时，选择墙壁工具后单击或拖动。双格旧门是一个物件，换成单格门或只砌一格墙时，另一格会留空。需要用墙封住整个门洞时，拖过两格。新门和墙壁仍需通过游戏的原有建造检查。公路闸门等占用两格以上的门沿用原有操作。

新门或对应墙格完工后，旧门会打包一次，供工人按原版规则搬运和重新安装。双格旧门仍只回收一件。拖建墙体时，预览会保留对可替换旧门的判定，真正阻挡施工的格子仍显示红色。

Apply **Replace Installed Doors**, choose a different one- or two-tile door, and click either tile occupied by the old door. To build wall there, select the wall tool and click or drag. Replacing a two-tile door with a one-tile door or a single wall tile leaves the other tile open. Drag the wall tool across both tiles to close the entire doorway with wall. The game still validates the new construction. Doors wider than two tiles, such as road gates, use the standard workflow.

The old door is boxed once after the new door or its wall tile is built. Workers can haul and reinstall it through the stock workflow. A two-tile door yields one boxed item. The wall preview keeps eligible old doors marked as buildable and shows genuine obstructions in red.

### 建门和墙前自动清理树木 / Clear Trees Before Building

勾选「建门和墙前自动清理树木」后，可拖墙穿过树木或树桩，也可以在这些格子安排单格门或双格门。无障碍墙格先进入施工队列，有树或树桩的格子随清理进度逐格进入。门会等到整个占地清理完再施工。需要把单格旧门换成双格门时，请确认新门的相邻一格也能施工。

With **Clear Trees Before Building** enabled, drag a wall through trees or stumps, or place a one- or two-tile door over them. Clear wall tiles enter the build queue first. The remaining tiles join the queue as workers clear them. Doors wait for their entire footprint to be clear. When replacing a one-tile door with a two-tile door, the adjacent tile must also be buildable.

重画相同材质的墙线时，已经安排的墙格会从新计划中剔除，新增部分照常计价。旧存档中尚未结算的墙体计划会在派工时扣除跳过的重复格费用，保留原报价中可核对的库存抵扣。

When you redraw a wall using the same material, tiles already scheduled are omitted from the new plan. The game prices the remaining tiles normally. For unsettled wall plans in older saves, skipped duplicate tiles are removed from the bill at dispatch while stock discounts that can be recovered from the saved quote still apply.

### 修复改造计划进度保存 / Retain Reform Program Progress

1. 退出游戏。打开 **Prison QoL.exe**，勾选「修复改造计划进度保存」并点击「应用」。此选项默认关闭。
2. 从 Steam 启动游戏，加载存档并照常开设「三振出局计划」（Second Chances DLC）或「鲜花疗法」（Going Green DLC）。原版课程没有指定供学员使用的器材，补丁会在刷新名单时采用课程定义中的额定人数。学员照常上课、积累进度并接受原版结业判定。
3. 曾手动安装工坊修复时，游戏目录的 `data/reform_programs_dlc.txt` 可能仍包含每名学员需要椅子或花卉的要求。想用回原版课程要求，可在游戏关闭时备份那份手动放入的覆盖文件，并将它移出 `data`，让游戏从 `main.dat` 读取课程定义。补丁管理器会保留现有的课程文件。

存档中仍有记录的进度可继续积累。已经被游戏清空的进度和已判定的结业结果按现有存档读取。

1. Close the game. Open **Prison QoL.exe**, check **修复改造计划进度保存** (Retain Reform Program Progress), and click **应用** (Apply). The option is off by default.
2. Start the game through Steam and schedule **Three Strikes Program** (Second Chances DLC) or **Flower Therapy** (Going Green DLC) as usual. The stock definitions specify no student equipment. The patch uses each program’s configured capacity when refreshing its roster. Students earn progress through attendance and complete the course under the original rules.
3. If you previously installed the Workshop workaround manually, `data/reform_programs_dlc.txt` in the game directory may still require chairs or flowers for participants. To use the stock requirements, close the game, back up that loose override, and move it out of `data`. The game will read its definitions from `main.dat`. The patch manager leaves any existing program files in place.

Students can build on progress still recorded in the save. Previously cleared progress and finalized course results are loaded as saved.

感谢 wackypanda 提供故障报告和可用于对照的修复。 Thanks to wackypanda for reporting the bug and providing a workaround. [Steam 创意工坊原报告 / Original Workshop report](https://steamcommunity.com/sharedfiles/filedetails/?id=3458434752)

## 作弊 / Cheats

在管理器的「作弊」页勾选「启用游戏内作弊工具」，应用后启动游戏。从地图下方中间打开「作弊」，首次进入「建造」并使用紧凑双栏。顶部分类选择器和左右箭头可访问全部 23 个分类、228 个功能入口。搜索可以定位 312 个细分名称。作弊工具首次使用时默认关闭。管理器的「全选」会一并勾选。

- **布局和导航**。默认双栏为功能列表和设置；点击右上大窗口图标手动切换为系统、功能、设置三栏。窗口不足以容纳三栏时该按钮禁用，已开启的三栏在缩小时回退双栏。切换布局保留选项、数值和草稿。各类别分别记住选中项和分页位置。顶栏搜索可跨全部功能按中英文名称或拼音查找；点击搜索框后输入，Esc 清空查询。列表上方「已启用的作弊」可独立展开、收起和翻页，不会隐藏下方普通功能。固定「开」徽标表示实际持续生效，一次性操作不列入其中。
- **监狱资金**。开启快捷金额后，功能列表底部的 `+10,000`、`−10,000` 通过游戏原生账本增减资金。进入「财政」可分别增加、减少、设定或锁定余额，以及设置余额保底；每个入口只提交自身操作，锁定和保底提供独立恢复按钮。增加和减少余额页各提供 10,000、20,000、50,000、100,000 四档；点击预设只填入金额，也可手动输入，确认提交后才记账。当前余额保留正负号和原生小数精度。
- **移动入口**。按住地图上的「作弊」按钮拖到顺手的位置，松开保存。单击按钮打开或收起面板。打开齿轮菜单，点「重置入口位置」可回到原位。
- **选择物品和数量**。点击物资、岗位、课程或事件名称打开搜索。查找「优质肥料」可输入 `优质肥料`、`youzhifeiliao` 或 `yzfl`。点击结果或按 Enter 选中，点击数量直接输入。切换功能时可保留各自的选区和输入草稿。切换分类或收起再打开时，可以接着上次的位置操作。载入监狱后请重新选取地图目标。
- **批量操作**。以「农业 → 补充小屋优质肥料」为例，输入每间 100 袋，选「框选」，在地图上圈出小屋。回到原页核对小屋数、实际可装入的袋数和跳过数，然后点击「应用」。也可直接选择「全地图」查看本次影响。切去查看门禁再回来，小屋的选区和数量仍在。若执行前小屋存量或目标发生变化，先核对更新后的数量，再决定是否应用。
- **地图选区**。点击「点选」或「框选」，在地图选好后回到面板核对预览。选「全地图」会直接预览。按 Esc 放弃当次选取并回到此前的范围。确认后点击底部「应用」。
- **需求和开关**。「员工」和「囚犯」各有满足需求和冻结需求两项。满足员工或囚犯需求时，每页只有一个「持续满足」开关和一组统一小时数。默认关闭持续，点击「应用」只满足本次勾选需求一次；开启持续后，填写 1–720 游戏小时，本次所有勾选需求共用该时长。冻结需求不需要时长。需求按三列浏览，左右按钮每次移动一列，末端保留最后一组内容。冻结需求按组提供「全选」「清空」，点击「应用」提交。「取消所选」仅解除当前选区中勾选的需求规则，未选需求和另一组保持不变。主列表可查看免费建造等开关的当前状态。
- **分栏与勾选**。「建造与拆装速度」三行各自编辑 1–10 倍率，取消某行勾选并提交会把该项恢复为 1 倍。全选、清空只编辑草稿。收入倍数（接收、出口、售电、每日补助）、生长和产量各栏独立编辑，仅提交改过的字段，未提交草稿跨分类和窗口布局保留。建筑免伤、禁用违禁品、无限使用按勾选项应用；全选、清空只改草稿。供电和供水分别开关。「取消应用」按当前选区或明确选中字段解除持续规则，不会清除其它栏。倍率和小时单位显示在输入框外。
- **外观**。点击面板右上方的齿轮，调整字号或输入六位 RGB 十六进制背景色、文字色和选中色。改动立即预览，点击「应用」保存给当前玩家，搜索弹层采用同一外观。「恢复默认」可预览默认值，应用后保存。

Enable **Enable in-game cheat tools** on the manager’s **Cheats** page, apply, and start the game. The launcher starts near the bottom center of the map. The panel initially uses the compact two-column layout in **Construction**. The category selector and its arrows reach all **23 categories and 228 entries**, with **312 searchable action names** that lead to their corresponding settings. It is off on first use; the manager’s **Select all** includes this option.

- **Layout and navigation**. Two columns show functions and settings by default. Choose the **large-window icon** to manually show systems, functions and settings; the **small-window icon** returns to compact mode. The control is disabled when three columns will not fit, and an active wide layout falls back to two columns when the window shrinks. Changing layouts keeps fields, selections and drafts. Each category remembers its selection and list page. The top search finds functions across every category by English or Chinese name and Pinyin; click it to type, and press Esc to clear it. **Enabled cheats** expands a separate list with its own pages and leaves the ordinary directory visible. A fixed **Active** badge identifies ongoing rules; one-time actions are excluded.
- **Prison funds**. The optional `+10,000` and `−10,000` shortcuts below the list immediately post a transaction. **Finance** has separate entries for adding, withdrawing, setting, locking and maintaining a minimum balance. Each entry submits its own operation, and locks and minimums have a separate restore action. Deposit and withdraw pages each offer 10,000, 20,000, 50,000 and 100,000 presets. These presets fill the amount field. You can also type a custom amount. Confirm to post the transaction. The current balance preserves its sign and native fractional precision.
- **Move the launcher**. Hold the left mouse button on **Cheats**, drag it to a convenient spot, then release to save its position. Click to open or close the panel. Choose **Reset dock** from the gear menu to return it to its original position.
- **Pick an item and quantity**. Click the item, shed supply, staff role, program or event to search. Chinese names also accept full Pinyin and initials. For example, `yzfl` finds 优质肥料 (High Quality Fertilizer) in Simplified Chinese. Click a result or press Enter, then click the number to enter a quantity. You can switch between actions without losing their pending values or map selections. Select map targets again after loading a prison.
- **Batch actions**. For example, in **Farming → Refill shed fertilizer**, enter 100 units per shed and draw an area around the sheds. The form shows how many sheds qualify, how many units will fit and how many sheds will be skipped. Click **Apply** there. You can check door controls and return to the same sheds and quantity. **Whole map** shows the totals immediately. If targets or available capacity change before you apply, review the updated totals first.
- **Map selection**. Click **Point** or **Area**, pick on the map and review the preview in the panel. **Whole map** previews immediately. Esc during selection returns to your previous scope. Click **Apply** at the bottom to commit.
- **Needs and switches**. **Staff** and **Prisoners** each have separate satisfaction and freeze controls. Staff and prisoner satisfaction pages each have one page-wide Keep satisfied switch and one shared hours field. Keep satisfied starts off: Apply satisfies checked needs once. Turn it on and enter 1–720 game hours to give all checked needs in that submission the same duration. Frozen needs have no duration field. Browse needs in three columns; arrows move one column at a time and keep the last group in view. **Select all** and **Clear** edit the current group. **Apply** commits the selection and **Cancel selected** removes rules for checked needs in the selected people, preserving other needs and the other group. Switches such as **Free construction** show their current state in the action list.
- **Fields and checkboxes**. Construction, dismantling and installation each have their own 1–10 multiplier. Unticking a speed and applying restores that rate to 1×. Select all and Clear edit the draft. Income (intake, exports, power sales and daily grants), growth and yield fields are independent and submit changed fields only. Unsubmitted drafts survive category and layout changes. Building protection, contraband blocking and unlimited use apply checked options only; Select all and Clear edit drafts. Unlimited power and water have independent switches. Cancel applied removes the selected scope or fields without clearing unrelated settings. Multiplier and hour units sit outside numeric inputs.
- **Appearance**. Use the gear to set the font size and enter six-digit RGB hex values for the background, text and selection colors. The panel previews your edits, and **Apply** saves them for your profile. Search uses the same settings. Use **Defaults** and **Apply** to restore the original settings.

### 建造、地图与公用设施示例 / Construction, map and utility examples

| 功能与操作 | Action and use |
| --- | --- |
| 选区施工立即完工。框选已通过放置检查的建造工单，预览并确认。 | Finish eligible construction orders in the selected area. Review the count before applying. |
| 一键修复设施。选择范围，预览可修理的门、家具和设备，再点击应用。 | Choose a scope and preview the damaged doors, furniture and equipment before repairing them. |
| 免费建造。开启后，新提交的建造工单免除建造费用，先前的工单保留原报价。 | Waive charges on new construction orders. Existing orders keep their quotes. |
| 无限供电免除供电连接要求；无限供水免除供水连接要求。 | Unlimited power bypasses power connection requirements; unlimited water bypasses water connection requirements. |
| 无房间面积限制。关闭最低面积检查，家具等其他房间要求照常。 | Waive minimum room area. Other requirements, including furniture, still apply. |
| 地图拓展。选择上、下、左、右其中一个方向，核对尺寸并确认。每次按当前地图尺寸调用原版逻辑向该方向拓展一块地皮。 | **Map expansion**. Choose Up, Down, Left or Right, check the dimensions and confirm. The game expands by one native parcel from the current edge on that side. |
| 立即完成研发。按前置条件顺序处理已加入队列的项目。 | Complete queued research in prerequisite order. |

### 物流与农业示例 / Logistics and farming examples

| 功能与操作 | Action and use |
| --- | --- |
| 获取指定物品。选择一种原版可装箱运送的物品，输入数量，货箱直接出现在运载区。 | Select a deliverable item and quantity. Crates appear in Deliveries. |
| 补充小屋物资。选择种子或肥料，输入每间小屋的数量，再点选、框选或选择全图。预览显示小屋数、实际可入库的件数和跳过数。满仓小屋会跳过。 | Choose a seed or fertilizer and enter the amount per shed. Select one shed, an area or the whole map. The preview shows eligible sheds, units that fit and skipped sheds. Full sheds are skipped. |
| 立即运行农业装置。点选、框选或选择全图，每台喷洒器、镰刀、收割器或收集器分别检查覆盖范围、库存和空间。结果显示实际启动和跳过的台数。收集器完成一轮或断电停止后，重新满足供电、箱位和覆盖条件即可再次应用；正在运行的装置不会被重复启动。 | Select one device, an area or the whole map. Each sprinkler, scythe, harvester or collector uses its normal coverage, supply and space checks. The result shows how many started and how many were skipped. Collectors can be applied again after a completed cycle or a power interruption once their normal power, space and coverage conditions are met; running devices are not restarted. |
| 作物立即成熟。在「农业」中点选作物、框选范围或选择全地图。核对预览中的株数，再点「应用」催熟。之后由游戏照常收获。 | **Mature crops**. Under **Farming**, select a plant, an area or the whole map. Review the number of plants and click **Apply**. Harvesting follows the usual game rules. |
| 关闭植物枯萎。框选保护区，阻止区内植株因缺水枯萎。收割和搜查照常。选「关闭／恢复」后点「应用」可清除该监狱的保护区域。 | Protect plants in the selected area from wilting due to dehydration. Harvest and searches continue normally. Select **Off / Restore** and click **Apply** to clear protected areas. |
| 立即清运指定区域。框选垃圾区或出货区的可清运货物。出口货物走原版结算，已被运输工单接手的物品照常完成。 | Remove eligible loose cargo from selected Garbage or Exports zones. Export accounting is native, and claimed hauling work continues. |

### 员工、囚犯与改造示例 / Staff, prisoner and reform examples

| 功能与操作 | Action and use |
| --- | --- |
| 满足员工需求。勾选需求后应用，默认只满足一次；本页统一开启「持续满足」并输入 1–720 游戏小时，本次所选需求共用时长。 | Check staff needs and Apply once by default. Enable the page-wide Keep satisfied switch and enter 1–720 game hours to apply one shared duration to this submission. |
| 满足囚犯需求。使用本页自己的「持续满足」开关和统一小时数，默认只满足一次；与员工页各自记住草稿。 | Prisoner needs have their own page-wide Keep satisfied switch and shared hours field, defaulting to one application. Staff and prisoner pages remember separate drafts. |
| 生成员工。选择岗位和人数，点选放置格并确认，生成后不扣款。 | Pick a staff role, quantity and placement tile. Hiring is free. |
| 生成囚犯接收。选择人数和游戏支持接收的安保类别，在运载区立即接收一批囚犯。入监后可通过「囚犯 → 安保等级」改为保护性拘禁。 | Immediately admit a selected number in a security category supported by intake. Use **Prisoners → Security category** for Protective Custody. |
| 调整囚犯。点选囚犯后，在同一表单修改总刑期、已服刑期、安保等级、特质、帮派和职级，一次应用。总刑期可设定、加刑或减刑。正常释放需另行确认。 | Pick a prisoner to edit their total sentence, time served, security category, trait, gang and rank on one form. You can set, shorten or extend the total sentence. **Apply** submits the edited settings together. Normal release has a separate confirmation. |
| 立即结算课程。选择当前具备结算条件的囚犯改造课程，按正常规则结算，或让到场学员通过。 | Choose an eligible active prisoner reform class. Settle it normally or pass attendees present in the classroom. |
| 冻结员工／囚犯需求。按组勾选需要冻结的需求，点击「应用」。勾选是本次提交目标；取消勾选不改变已生效状态。点击「取消所选」只解除当前组中本次勾选的需求，保留未选需求和另一组。 | Tick the needs to freeze for staff or prisoners and choose **Apply**. Checks select this submission; unticking does not remove a live rule. **Cancel selected** clears only checked needs in the current group and preserves unchecked needs and the other group. |

### 安保、时间、天气与事件示例 / Security, time, weather and event examples

| 功能与操作 | Action and use |
| --- | --- |
| 全图可见。临时解除战争迷雾，关闭后恢复游戏的视野设置。 | Temporarily remove fog of war. Turn off to restore normal visibility. |
| 高亮违禁品。在地图上标出已确认的随身和藏匿位置，可照常派人搜查。 | Highlight confirmed carried and hidden contraband locations; use the normal search tools. |
| 批量控制门禁。选择常开或常闭，再点选、框选或选择全图。确认点选、框选或全图范围后，选「恢复所选范围」并点击「应用」，仅还原该范围内门各自的原设置，保留范围外的门。 | Choose hold-open or hold-closed, then select a door, an area or the whole map. Confirm the point, area or whole-map scope, select **Restore selected range** and click **Apply** to restore each door in that scope while preserving other doors. |
| 指定天气。选定天气，可同时勾选锁定。也能保持当前天气。此功能需要当前监狱已启用天气。 | Choose the weather and optionally tick the box to hold it. You can also hold the current weather. The prison must have weather enabled. |
| 控制随机事件。选择暂停可阻止新的随机触发，已发生的事件继续运行。也可从当前存档加载的事件列表中手动触发。 | Pause new random events while active events continue, or manually trigger an event from the loaded list. |
| 跳到指定时刻。输入四位时分，例如 `0830`，或跳到下一次用餐、睡觉或自由活动。三个作息快捷项读取普通安保类别的时间表。 | Enter a 24-hour time such as `0830`, or jump to the next meal, sleep or free-time period in the Medium Security timetable. |

### 扩展作弊规则 / Additional cheat rules

[完整功能清单](docs/Features.zh-CN.md)列出每个分类的入口和适用范围。下表说明容易混淆的设置。

See [all features](docs/Features.en.md) for each setting and its scope. The table below compares related controls.

| 游戏内位置 / Category | 功能与用法 / What to change |
| --- | --- |
| 财政 / Finance | **监狱余额**可增加、减少或设定。可直接锁定当时余额，包括零或欠款，也可单独设置余额保底。**收入倍数**分别设置每日联邦拨款、入监补贴、货物出口收入和售电价格。 / **Prison balance** lets you add, subtract or set funds. Lock the current balance, including zero or debt, or set an independent minimum. **Income multipliers** separately affect the daily federal grant, intake payments, exports and electricity prices. |
| 建造 / Construction | **建筑免伤**分别勾选墙、门、家具和设备。墙体保护作用于火灾、雷击等环境破坏。**建造与拆装速度**分别调整工人施工、拆除和安装的实际工作进度。 / **Prevent building damage** has separate controls for walls, doors, furniture and equipment. Wall protection covers environmental damage such as fire and lightning. **Work speeds** changes workers’ construction, dismantling and installation rates independently. |
| 电力 / Power | **发电量倍数**可分别设普通、太阳能、风力、混合和备用发电。**可再生能源恒满功率**可分别选太阳能或风力。**用电需求倍数**可点选、框选或应用全图。**电容器倍数**调整电容贡献。 / **Generator output** sets the rate by generator type. **Maximum renewable output** can be enabled separately for solar and wind. **Power demand** accepts a device, an area or the whole map. **Capacitor multiplier** changes each capacitor’s contribution. |
| 电力、财政 / Power and Finance | **电池容量倍数**改变同样电量占用的容量比例。**电池电量**可一次设置、锁定或保底。**忽略电网过载**使电站在过载时继续工作。**连通供电网络**让实际接通的普通电站共同供电。**售电价格倍数**调整已售电量的收入。 / **Battery capacity** changes how much energy a full battery stores. **Battery charge** sets, locks or maintains a minimum charge. **Ignore power overload** keeps a station running. **Link power networks** pools physically connected standard stations. **Electricity sale price** changes revenue per unit actually sold. |
| 电力 · 变压器 / Power · Transformers | **传输上限**可恢复原版 5,000、输入自定义上限或解除上限。**输出增幅**调整输出倍率。**保底供电**设最低输出，可单选零输入时维持。**无线输电**依次点选发送与接收端，再填写传输配额。 / **Transformer limit** offers the stock 5,000, a custom ceiling or unlimited throughput. **Output gain** changes the output rate. **Minimum output** sets a floor, with a separate switch for zero input. For **Wireless power transfer**, pick a sender and a receiver and enter the allocation. |
| 物资、农业 / Supplies and Farming | **无限物资**可分别用于种子、堆肥、优质肥料、食材和建材，需要先有相应物资。**作物产量**按农田、菜园和果园设置。**生长速度**分别设置作物、果树和普通树木。**保持肥料效果**让所选地块享受指定肥料的生长加成，重叠处采用最后应用的设置。 / **Unlimited supplies** reuses existing seeds, compost, premium fertilizer, ingredients or building materials. **Crop yield** has separate field, allotment and orchard rates. **Growth** has separate crop, fruit-tree and ordinary-tree rates. **Keep fertilizer effect** applies the selected fertilizer bonus in an area. The most recently applied overlapping area takes precedence. |
| 员工、囚犯、医疗、帮派和改造 / Staff, Prisoners, Medical, Gangs and Reform | **人员免伤与不死**可选全体员工、全体囚犯或指定人物。不死模式仍会受伤。**移动速度**分别设工人、农民、警卫、囚犯。进入**调整囚犯**并选人后，可添加或移除**特质**、更改**帮派与职级**、填写**总刑期与已服刑期**。**课程必过**选择课程类型，学员到正常结业时通过。 / **Immunity and survival** can protect staff, prisoners or one person. Survival allows injury. **Movement speed** has four independent groups. Under **Edit prisoner**, select the prisoner to edit **traits**, **gang and rank**, or **total and served sentence**. Enable **guaranteed course passes** for a course to pass eligible attendees at normal graduation. |
| 安保 / Security | **危险等级锁定**可设最低、最高或指定值。**违禁品来源**分别控制房间、探访和围墙投掷。**搜查必定发现**在警卫实际搜查到目标时生效。**禁止挖掘地道**阻止新挖和延伸，已存在的地道保留。 / **Danger lock** accepts a minimum, maximum or custom level. **Contraband sources** controls rooms, visits and throw-ins independently. **Guaranteed discovery** acts when a guard actually searches a target. **Block tunnelling** prevents new digging and extension while preserving existing tunnels. |

## 出货调度 / Outbound Dispatch

`Prison QoL.exe` 的「出货调度」总开关控制「出货调度台」「均衡取货」和「供给货车容量」。开启后可分别设置。容量的首选方案需要出货调度台，选中时管理器会一并勾选。三个旧物流模组已停止维护，迁移步骤见发布页及随包指南。[创意工坊迁移指南](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)

取消勾选总开关后点击「应用」，管理器会停用该组的所有补丁。点击「应用」前，在同一窗口关闭再开启总开关会保留本次选择。重新打开管理器时，只要该组有已应用的功能，总开关就会显示为开启。

In `Prison QoL.exe`, **Outbound Dispatch** controls **Outbound Dispatch Console**, **Balanced Pickup**, and **Supply Truck Capacity**. Selecting the preferred capacity mode also checks the required console option. The three legacy logistics mods are deprecated. [Workshop migration guide](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)

Uncheck **Outbound Dispatch** and click **Apply** to disable the whole group. If you turn it off and back on in the same window before applying, your selections are kept. When you reopen the manager, **Outbound Dispatch** is checked if any feature in the group is applied. **Balanced Pickup** also works with the legacy **Outbound Logistics - Dispatch** mod.

### 供给货车容量 / Supply Truck Capacity

#### 简体中文

`Prison QoL.exe` 的「出货调度 → 供给货车容量」提供「首选方案」与「备选方案」，每次应用一种。未应用过容量方案时默认选中「首选方案」。已应用的固定 8、12 或 16 格选择会保留。

| 容量方案 | 适用范围 | 在哪里选容量 |
| --- | --- | --- |
| **首选方案** | 出货调度台加派的货车可选择车身和载量。游戏正常派出的送货车辆保持原版车身和 8 格容量。 | 在游戏内点击调度台的「车长」按钮，在标准 8 格、中型 12 格、加长 16 格间切换。 |
| **备选方案** | 在供给货车定义加载时强制使用选定容量，包括正常送货和调度台加派的供给货车。车身和道路占位沿用原版，画面显示前 8 个货位，完整货量可在提示中查看。 | 退出游戏，在管理器选择「游戏默认（原版 8 格）」「固定容量（12 格）」或「固定容量（16 格）」并应用。 |

##### 原生长车

1. 如已使用旧的 **Outbound Logistics - Dispatch**、12 格或 16 格容量模组，先在游戏中停用相应模组。保存并退出游戏。
2. 打开 **Prison QoL.exe**，核对检测到的游戏目录和版本。勾选「出货调度」，在「供给货车容量」选择「首选方案」，确认「出货调度台」也已勾选。需要交替处理垃圾和出口货物时，可勾选同组的「均衡取货」。
3. 点击「应用」，等待状态显示「已应用，可从 Steam 正常启动」。保留游戏目录中的 `Prison QoL Backup`，然后从 Steam 正常启动。
4. 载入监狱后，在「物件」栏搜索「出货调度台」。把这台价格为 200 的单格设备建在可施工的室内或室外格子。选中已建成的调度台，反复点击「车长：标准（8 格）」，依次切换到「车长：中型（12 格）」和「车长：加长（16 格）」。再点一次会回到标准 8 格。
5. 点击「召唤一辆货车」或「召唤两辆货车」安排手动派车。自动调度也会使用下一次发车时选中的车长。重新打开调度台菜单可查看「最近调度」结果。

12 格和 16 格表示货位数。新增货位仍按两列放置，车厢分别延长 2 格和 4 格，道路占位长度依次为 8、10、12 格。

若某次绘制暂时取不到长车的车厢坐标，超出原版 8 个挂点的货物会暂时隐藏。货物仍在车上，装载数量和卸货逻辑照常。

车长选择随监狱存档保存，用于首选方案下之后加派的货车。已生成的车保留自己的车型标记。继续使用首选方案时，游戏会按存档中的标记恢复这些车辆的车型和容量。

##### 固定容量与切换模式

1. 关闭自动调度并停止提交手动派车请求。等队列处理完、已派车辆离开地图后，保存并退出游戏。若要同时关闭「出货调度台」并继续使用这个存档，先拆除存档中的调度台再保存。
2. 如果首选方案在你的存档中无法使用，打开管理器并勾选「出货调度」。选择「备选方案」，再从下方列表选 8、12 或 16 格。游戏统一使用这个容量；调度台仍可用于手动或自动加派。
3. 点击「应用」。重新打开管理器或点「复查当前目录」，核对显示的容量方案。应用成功后再从 Steam 载入刚保存的存档。返回原生长车或原版 8 格时，也先等现有车辆离场，照此流程切换。
4. 旧存档首次载入时，游戏可能提示原先使用的 Workshop 模组已停用。先核对提示是否指向已停用的旧调度台或旧扩容模组，再检查当前管理器的选项和选中的存档。

隔离实机已核对 12 格与 16 格派车。在垃圾区和出货区同时积压的测试中，两辆 16 格车分别装满垃圾和出口货物后离场。长车保存后重载及各种道路布局下的外观仍待验证。

#### English

Under **Outbound Dispatch** (出货调度) → **Supply Truck Capacity** (供给货车容量), choose either **Preferred** (首选方案) or **Fallback** (备选方案). Preferred is selected until a capacity mode has been applied. The manager keeps any applied fixed choice of 8, 12, or 16 slots.

| Capacity mode | Which trucks it affects | Where to set it |
| --- | --- | --- |
| **Preferred** | The outbound console can dispatch trucks of different lengths and capacities. Normal delivery trucks retain their stock body and eight slots. | In the console's in-game menu, cycle **Truck length** through 8, 12, and 16 slots. |
| **Fallback** | Enforces the selected capacity when the game loads its supply truck definition. Delivery and dispatch vehicles retain the stock body and road footprint. The first eight cargo slots are visible, and the tooltip shows the full cargo count. | Close the game, choose **Game Default, 8 slots**, **Fixed Capacity, 12 slots**, or **Fixed Capacity, 16 slots** in the manager, and apply it. |

##### Native long trucks

1. If you use the older **Outbound Logistics - Dispatch**, 12-slot, or 16-slot mods, disable the corresponding mods in the game. Save and close the game.
2. Open **Prison QoL.exe** and verify the detected folder and version. Check **Outbound Dispatch**, select **Preferred**, and confirm that **Outbound Dispatch Console** is checked. Select **Balanced Pickup** in the same group to alternate garbage and export collections.
3. Click **Apply** (应用) and wait for the success message. Keep the `Prison QoL Backup` folder, then start the game normally through Steam.
4. Load your prison and search the **Objects** menu for **Outbound Dispatch Console**. Build the 200-cost unit on a single buildable indoor or outdoor tile. Select the completed console and click **Truck length: 8 slots** to cycle to **Truck length: 12 slots**, then **Truck length: 16 slots**. One more click returns to the standard eight-slot truck.
5. Click **Request 1 truck** or **Request 2 trucks** to queue a manual dispatch. Automatic dispatch uses the selection in effect when the next truck is spawned. Reopen the console menu to view the last dispatch result.

12 and 16 refer to cargo slots. The two-column bed grows by two or four ground tiles, resulting in road footprints of 8, 10, and 12 tiles.

If the renderer temporarily cannot match a truck to its extended bed, cargo beyond the eight stock anchors is hidden for that draw. It stays loaded and continues to count towards the truck's cargo and unloading.

The length selection is stored in the prison save and applies to future dispatches in Preferred mode. Trucks that have already spawned keep their own vehicle markers. With Preferred mode enabled on reload, the game uses those markers to restore the truck bodies and capacities.

##### Fixed capacity and switching modes

1. Turn automatic dispatch off and stop making manual requests. Let the queue clear and the dispatched trucks leave the map, then save and close the game. If you plan to disable **Outbound Dispatch Console** as well and keep playing the same save, dismantle the consoles before saving.
2. If Preferred is unavailable in your save, open the manager, check **Outbound Dispatch**, select **Fallback**, and choose 8, 12, or 16 slots. The game enforces that capacity for all supply trucks. The console can still dispatch trucks manually or automatically.
3. Click **Apply**. Reopen the manager or use **复查当前目录** (Refresh current folder) to verify the applied capacity mode. Start through Steam and load the save you just made. Follow the same sequence when switching back to native long trucks or the stock eight-slot mode.
4. On the first load of an older save, the game may warn that a Workshop mod formerly used by that save is disabled. Check whether the warning names the old console or capacity mod you disabled, then verify the active patch choices and the save you selected.

Isolated in-game tests confirmed 12-slot and 16-slot dispatch. With both zones backed up, two 16-slot trucks filled up with garbage and exports respectively and left the map. Reloading saved long trucks and their appearance across different road layouts still need verification.

### 出货调度台 / Outbound Dispatch Console

1. 在游戏内停用旧版 **Outbound Logistics - Dispatch** 并退出游戏。打开 **Prison QoL.exe**，勾选「出货调度」总开关及其下的「出货调度台」。需要交替回收垃圾和出货物品时，同时勾选「均衡取货」。
2. 点击「应用」，等待管理器核对文件。通过 Steam 正常启动游戏。在「物件」栏搜索「出货调度台」，花费 200 建在可施工的室内或室外格子。
3. 选中已建成的调度台。点击「召唤一辆货车」或「召唤两辆货车」将请求放入队列。最多排队 5 辆，每次加派之间至少间隔 5 个游戏分钟，入口堵塞时会等待。
4. 「自动调度」可关闭，也可设为每 15、30 或 60 游戏分钟检查一次。积压门槛可选 4、8 或 16 堆，默认为 8 堆。达到门槛时尝试加派一辆。「货车上限」可设为 1 至 5。已进场的原版供给货车计入上限。菜单底部分别显示道路停靠点关联的垃圾区和出货区积压，以及最近一次调度结果。调度台可放在区域外。
5. 同时安装「均衡取货」后，可在调度台点「均衡取货」切换。两类积压都有时，加派车辆交替专收垃圾或出口物品。单一类别积压时，加派车沿用通常的取货规则。

同一所监狱的调度台共用一套设置。调整自动调度、均衡取货、上限、门槛或车长后，用「保存监狱」保存，自动保存也会记录这些设置。读档时从空队列开始，自动调度按保存的间隔重新计时。没有设置记录的旧存档首次载入时使用默认值，可重新设置后保存。

首次迁移旧存档时，游戏可能提示存档原先使用的创意工坊模组已停用。可在「物件」栏搜索调度台。游戏为送货区、垃圾区或出货区推荐物件时，也会高亮调度台。如果要关闭调度台补丁并继续使用存档，请先拆除所有调度台并保存。

1. Disable the old **Outbound Logistics - Dispatch** mod and close the game. Open **Prison QoL.exe** and check **Outbound Dispatch** and its **Outbound Dispatch Console** option. Select **Balanced Pickup** as well if you want extra trucks to alternate between garbage and exports.
2. Click **Apply**, let the patch manager verify the file, and start the game normally through Steam. Search the **Objects** menu for **Outbound Dispatch Console**. It costs 200 and occupies one buildable tile, indoors or outdoors.
3. Select the completed console and click **Request 1 truck** or **Request 2 trucks**. Up to five requests can wait. Extra trucks are at least five game minutes apart and wait when the road entrance is blocked.
4. Set **Auto** to Off, 15, 30, or 60 game minutes. Choose a threshold of 4, 8, or 16 stacks. The default is 8. When the backlog reaches the threshold, each check can request one truck. **Limit** ranges from one to five trucks and includes existing supply trucks. The bottom of the menu shows separate backlog counts for the garbage and export zones served by road stops, along with the latest dispatch result. You can place the console outside those zones.
5. With the **Balanced Pickup** patch applied, use the console's **Balanced Pickup** control. When both kinds of backlog exist, extra trucks alternate between the two categories. If only one category is backed up, the extra trucks follow the normal pickup rules.

All consoles in a prison share one set of preferences. After changing Auto, Balanced Pickup, Limit, Backlog, or Truck Length, use **Save Prison** to keep the changes. Autosaves also record these preferences. Loading starts with an empty queue and starts the saved automatic dispatch interval again. Older saves with no preferences start at the defaults. You can set your preferences and save again.

Migrating an older save may show a warning that its original Workshop mod has been disabled. Search the Objects menu to find the console. The game also highlights it when recommending objects for Deliveries, Garbage, or Exports. Before removing the console patch from a save you intend to keep using, dismantle all consoles and save.

早期版本的实机记录（1.6.1）曾在 Tyr 1.5.0 游戏副本中用中文搜索「调度」找到设备，核对 200 元造价，在室外建成并成功加派一辆标准货车。

An earlier test used patch 1.6.1 in an isolated Tyr 1.5.0 game. The console appeared in Chinese object search, cost 200, was built outdoors, and dispatched one standard truck.

## 从 Tyr 切换员工士气衰减

管理器会核对游戏程序中的 Tyr 指令。检测到 Tyr 的同类选项时，此复选框会变灰，其他已支持的选项仍可使用。

1. 保存并退出游戏。若已经应用过本管理器的补丁，先在本管理器点「恢复原文件」，回到当时的 Tyr 底本。
2. 打开 Tyr 1.5.0 管理器，取消 **Staff death morale penalty fades** 并应用。可以保留 Tyr 的默认修复。
3. 重新打开本管理器核对状态，勾选「员工死亡士气惩罚逐渐消退」和需要的其他选项，然后点击「应用」。

兼容检测依据 Tyr 1.5.0 的公开补丁定义。 [Tyr v1.5.0 源码](https://github.com/Tyr077/tyrs-prison-architect-community-patch/blob/v1.5.0/patches/tweak-staff-death-morale-decay.patch.json)

## 安全软件提示

安装和恢复都使用 `Prison QoL.exe`。若管理器或应用后的 `Prison Architect64.exe` 触发安全提示，请暂停使用，保留告警路径、检测名称和日志，连同游戏构建号、所选补丁和复现步骤一并反馈。

## 源码和扩展

本次 GitHub 更新只含源码和必要说明。管理器源码位于 `app/`，原生功能源码位于 `features/`。1.6.22 的安装程序、图标和生成的补丁目录均由工坊管理器提供。仓库中保留的旧版资源仅适用于对应旧版，不能用于构建本版。

请按[管理器构建说明](docs/SourceBuild.md)在独立目录编译。脚本核验本机工坊文件的版本与内容，复用其原生补丁资源。修改原生功能后需要单独重新编译相应模块。运行导航兼容性测试时请使用含 `v1.6.17` 标签的完整 Git 克隆。

## 管理器全部选项与子选项索引

下面按当前管理器可见页面列出全部开关和下级设置。退出游戏后更改并点击「应用」；「详情」提供条件说明。管理器选择控制这份游戏安装，作弊持续规则则属于每所监狱。农业政策、调度台和小屋自己的设置仍在游戏内调整并随监狱保存。

| 管理器位置与项目 | 作用、子选项及游戏内入口 |
| --- | --- |
| 常用功能 → 砍树后不留树桩 | 正常拆树产木，不生成新树桩。 |
| 常用功能 → 自动替换已安装的旧门 | 选新单/双格门点旧门，或用墙点/拖；完工后打包旧门。 |
| 常用功能 → 建门和墙前自动清理树木 | 墙逐格清理派工，门等全占地；停用前完成或取消相关施工。 |
| 常用功能 → 地图物件取样 | 地图指向目标按中键；可选I/J/K/L/M/N/U/V/Y，打开对应建造栏并定位。 |
| 常用功能 → 拼音搜索 | 原版建造栏搜索支持中文、无声调全拼和首字母。 |
| 常用功能 → 右键取消选中物品 | 单击地图先处理原版工单取消，再清建造预览，保留菜单筛选。 |
| 常用功能 → 员工信息栏 | 默认关闭；顶部其他员工待命/总数，悬停分岗位状态。 |
| 常用功能 → 帮派囚犯分类 | 默认关闭；部署、自定义区域、紧急命令、定时搜查与课程调度使用帮派分类。 |
| 出货调度 → 出货调度总开关 | 控制本组，保留子项选择；游戏退出后应用。 |
| 出货调度 → 出货调度台 | 物件栏200建造；手动1/2辆、队列5辆、间隔5分钟、上限1–5；自动关闭/15/30/60分钟，门槛4/8/16堆。 |
| 出货调度 → 均衡取货 | 调度台内开启；两类积压时额外车辆交替取垃圾与出口货物。 |
| 出货调度 → 供给货车容量：首选／备选 | 首选在调度台选8/12/16格，新加派车使用；备选在管理器选原版8或固定12/16，含正常送货车。切换前清空派车队列并等车离场。 |
| 作物管理 → 作物管理总开关 | 统一开关九项农务功能，保留子项及容量草稿。 |
| 作物管理 → 损坏后自动补种 | 农业政策开启不间断种植；保存原品种记录，材料/地块条件满足后补种。 |
| 作物管理 → 搜查不破坏植物 | 农田、菜园、花卉、果树四子类独立勾选；仍搜查和没收违禁品。 |
| 作物管理 → 喷洒装置自动施肥 | 农业政策选堆肥/优质肥料；每成功格耗同区小屋一袋，缺料仍喷水。 |
| 作物管理 → 调整小屋肥料和种子容量 | 肥料/果树种子/农作物种子三独立值1–5000，默认2000/200/500；六共享箱位。 |
| 作物管理 → 肥料自动补货 | 农业政策设每次量及频率；按容量/箱位/资金成功入库才扣款；含人工肥料备用量。 |
| 作物管理 → 自动装置频率 | 农业政策选择原版、30游戏分钟或1–24游戏小时，随监狱保存。 |
| 作物管理 → 喷洒播种与自动购种 | 需要自动补种；政策1–100粒/种/屋或关闭、频率30分钟/1–24小时；同区种子每格一粒，含收割后补喷与每种种子人工备用量。 |
| 作物管理 → 农业自动化优先 | 设备能按时完成则优先；缺水、缺料或无法覆盖时员工补位，不抢已接手工单。 |
| 作物管理 → 扩充自动收集器箱位 | 初级/高级共用倍数，当前发行目录2×/3×/4×即10/15/20箱位，每箱容量不变。 |
| 性能优化 → 逻辑桥信号传播优化 | 默认关闭；大片电路传播减少重复查找，保留原版信号写入顺序。 |
| 性能优化 → 自动保存文本写入优化 | 默认关闭；合并存档格式化空格写入，游戏自动保存间隔不变。 |
| 性能优化 → 改造课程讲师查找优化 | 默认关闭；排课提前排除不匹配物件，保留原版选择顺序。 |
| 补丁修复 → 修复批量复制建造后持续掉帧 | 默认开启；施工标记绘制结束释放临时OpenGL缓冲。 |
| 补丁修复 → 修复改造计划进度保存 | 保留三振出局计划和鲜花疗法进度；照常安排课程使用。 |
| 补丁修复 → 员工死亡士气惩罚逐渐消退 | 每1440游戏分钟减轻1点；Tyr同项开启时禁用此重复选项。 |
| 作弊 → 启用游戏内作弊工具 | 默认关闭；应用后从地图作弊入口使用下列全部目录与子选项。 |

## 游戏内作弊功能索引

下表列出保留的 106 个原有字段。[新增的 206 个字段与作用](docs/engineering/cheat-expansion.md)单独列出。分组后共 228 个功能入口。设置数值、范围和选项后点击「应用」。财政页面里的金额预设只填入草稿。面板底部的快捷金额会立即记账。

| # | 分类 → 可搜索目录名称 | 作用与使用方式 |
| --- | --- | --- |
| 1 | 建造 → 选区施工立即完工 | 点选、框选或全图预览后应用，一次完成符合条件的施工。 |
| 2 | 建造 → 免费建造 | 启用后免除新建造工单费用；取消后新工单恢复收费。 |
| 3 | 建造 → 建造速度倍数 | 编辑该项独立 1–10 倍数并应用，调整工人的对应施工进度。 |
| 4 | 建造 → 拆除速度倍数 | 编辑该项独立 1–10 倍数并应用，调整工人的对应施工进度。 |
| 5 | 建造 → 安装速度倍数 | 编辑该项独立 1–10 倍数并应用，调整工人的对应施工进度。 |
| 6 | 建造 → 一键修复设施 | 选择范围后应用，一次修复可维修设施。 |
| 7 | 建造 → 墙壁免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 8 | 建造 → 门免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 9 | 建造 → 家具免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 10 | 建造 → 设备免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 11 | 建造 → 无房间面积限制 | 启用后免除房间最小面积要求，其余房间条件照常。 |
| 12 | 地图 → 地图拓展 | 选择一个方向，核对扩展后的尺寸并确认，向该侧增加一块地皮。 |
| 13 | 地图 → 全图可见 | 启用全图视野；取消后恢复正常视野判定。 |
| 14 | 财政 → 增加余额 | 输入金额或点 1 万、2 万、5 万、10 万预设。确认后向监狱账户存入一笔款项。 |
| 15 | 财政 → 减少余额 | 先解除余额锁定，再输入金额或选择预设，核对后提交一笔扣款。 |
| 16 | 财政 → 设定余额 | 输入目标余额并应用一次；不会在重载时重复设置。 |
| 17 | 财政 → 锁定当前余额 | 锁定当时的精确余额，包括零、小数或欠款；取消恢复自由变化。 |
| 18 | 财政 → 余额保底 | 输入并应用余额下限；低于下限时补至下限，不能同时使用余额锁定。 |
| 19 | 财政 → 每日补助倍数 | 在收入倍数的每日补助栏设置 1–10 倍，影响后续每日拨款。 |
| 20 | 财政 → 接收囚犯收入倍数 | 在收入倍数的接收囚犯栏设置 1–10 倍，调整以后接收囚犯时获得的补贴。 |
| 21 | 财政 → 货物出口收入倍数 | 在收入倍数的货物出口栏设置 1–10 倍，调整后续出口结算。 |
| 22 | 电力 → 变压器传输上限 | 选择变压器范围；可用原版5000、自定义或解除上限；应用后持续生效。 |
| 23 | 电力 → 变压器输出倍数 | 选择变压器范围并应用 1–10 倍输出增幅。 |
| 24 | 电力 → 变压器保底供电 | 选取变压器并设置最低输出功率。需要在零输入时继续供电，可另外开启零输入维持。 |
| 25 | 电力 → 零输入时维持输出 | 为所选变压器启用此项，允许没有输入电力时继续维持保底输出。 |
| 26 | 电力 → 无线输电 | 依次点选发送、接收变压器并填写kW配额；应用建立有向连接，不能形成循环。 |
| 27 | 电力 → 普通发电机发电倍数 | 在发电表中点「普通发电机」一行的倍率，输入 1–10 并应用，只调整这类电源的输出。 |
| 28 | 电力 → 太阳能发电倍数 | 在发电表中点「太阳能」一行的倍率，输入 1–10 并应用，只调整这类电源的输出。 |
| 29 | 电力 → 风力发电倍数 | 在发电表中点「风力」一行的倍率，输入 1–10 并应用，只调整这类电源的输出。 |
| 30 | 电力 → 风光混合发电倍数 | 在发电表中点「风光互补」一行的倍率，输入 1–10 并应用，只调整这类电源的输出。 |
| 31 | 电力 → 备用发电机发电倍数 | 在发电表中点「备用」一行的倍率，输入 1–10 并应用，只调整这类电源的输出。 |
| 32 | 电力 → 太阳能恒满功率 | 点击太阳能一行的恒满功率格，点启用后以满功率发电，不再受日照不足影响。 |
| 33 | 电力 → 风力恒满功率 | 点击风力一行的恒满功率格，点启用后以满功率发电，不再受风速不足影响。 |
| 34 | 电力 → 电容器倍数 | 应用 1–10 倍数，改变普通和大型电容器的供电贡献。 |
| 35 | 电力 → 电池容量倍数 | 应用 1–10 倍数，改变满电容量，并保持充放电与售电的容量换算一致。 |
| 36 | 电力 → 一次设置电池电量 | 选择电池范围，填 0–100% 并应用一次；重载不会再次充电。 |
| 37 | 电力 → 锁定电池电量 | 选择电池范围，填 0–100% 并应用持续锁定。 |
| 38 | 电力 → 电池最低电量 | 选择电池范围，填 0–100% 并应用最低电量。 |
| 39 | 电力 → 用电需求倍数 | 点选、框选或全图选择用电设备，应用 1–10 倍需求；保留各区域规则。 |
| 40 | 电力 → 忽略电网过载 | 启用后忽略适用电站的电网过载停机条件。 |
| 41 | 电力 → 连通供电网络 | 允许已经通过电网相连的普通电站共同供电。远距离连接请用无线输电。 |
| 42 | 财政 → 售电价格倍数 | 在收入倍数的售电栏设置 1–10 倍，只改变实际售出电量的单价。 |
| 43 | 电力 → 无限供电 | 免除适用设备的供电连接要求，其他运行条件照常检查。 |
| 44 | 供水 → 无限供水 | 免除适用设备的供水连接要求。冷热管网距离和无限热水可另行设置。 |
| 45 | 农业 → 补充小屋种子 | 选一种可入库的种子，填每间数量，核对小屋范围和余量后提交。可翻页逐间查看。 |
| 46 | 农业 → 补充小屋堆肥 | 输入每间堆肥袋数并选中小屋。按各自余量补充堆肥，满仓跳过。 |
| 47 | 农业 → 补充小屋优质肥料 | 输入每间优质肥料袋数并选中小屋。翻页用于逐间核对，提交处理选区内所有符合条件的小屋。 |
| 48 | 农业 → 立即运行喷洒装置 | 选中喷洒装置，核对覆盖、供水和忙碌状态后启动一轮。暂停时需恢复运行才能完成。 |
| 49 | 农业 → 立即运行自动镰刀 | 选中自动镰刀并应用，启动符合条件的设备收割范围内已成熟的作物。 |
| 50 | 农业 → 立即运行自动收割装置 | 选择自动收割装置，核对可运行数量后启动收割。轨道及其他运行条件仍会影响结果。 |
| 51 | 农业 → 立即运行自动收集器 | 对初级和高级自动收集器发出一次启动请求。忙碌设备不会重启，供电和箱位仍需满足要求。 |
| 52 | 农业 → 作物立即成熟 | 选择作物范围并预览、应用，一次推进到可成熟阶段。 |
| 53 | 农业 → 关闭植物枯萎 | 框选保护区域并应用；只阻止缺水枯萎，保留正常生长与收获。 |
| 54 | 农业 → 农作物生长倍数 | 分别设置该类植物 1–10 倍自然生长速度，原版季节等生长条件保留。 |
| 55 | 农业 → 果树生长倍数 | 分别设置该类植物 1–10 倍自然生长速度，原版季节等生长条件保留。 |
| 56 | 农业 → 普通树木生长倍数 | 分别设置该类植物 1–10 倍自然生长速度，原版季节等生长条件保留。 |
| 57 | 农业 → 农田产量倍数 | 分别设置该类种植区 1–10 倍产量，不与其他种植区共用倍率。 |
| 58 | 农业 → 菜园产量倍数 | 分别设置该类种植区 1–10 倍产量，不与其他种植区共用倍率。 |
| 59 | 农业 → 果园产量倍数 | 分别设置该类种植区 1–10 倍产量，不与其他种植区共用倍率。 |
| 60 | 农业 → 保持肥料效果 | 选择堆肥或优质肥料效果及点/区/全图范围；应用生长加成，重叠区域以后应用者优先。 |
| 61 | 物流 → 获取指定物品 | 搜索物品、填写数量并应用一次，将物品放入运载区。 |
| 62 | 物流 → 清运垃圾区 | 核对垃圾区范围后清走可处理的垃圾，已被搬运工单接手的物品除外。 |
| 63 | 物流 → 清运出货区 | 预览出货区可清运的货物和原价。提交后结算，实际余额变化还会受出口倍数和余额规则影响。 |
| 64 | 物资 → 种子无限使用 | 备好种子，在「无限使用」中勾选这一项并应用。现有种子可以重复使用，空库存仍需补充。 |
| 65 | 物资 → 堆肥无限使用 | 备好堆肥，在「无限使用」中勾选这一项并应用。现有堆肥可以重复使用，空库存仍需补充。 |
| 66 | 物资 → 优质肥料无限使用 | 备好优质肥料，在「无限使用」中勾选这一项并应用。现有优质肥料可以重复使用，空库存仍需补充。 |
| 67 | 物资 → 食材无限使用 | 备好食材，在「无限使用」中勾选这一项并应用。现有食材可以重复使用，空库存仍需补充。 |
| 68 | 物资 → 建材无限使用 | 备好建材，在「无限使用」中勾选这一项并应用。现有建材可以重复使用，空库存仍需补充。 |
| 69 | 员工 → 生成员工 | 搜索岗位、填写数量、选择生成位置后应用，免费生成对应员工。 |
| 70 | 囚犯 → 立即接收囚犯 | 选择囚犯类别和人数后应用，按正常入监流程登记到达。 |
| 71 | 员工 → 满足员工需求 | 选择员工和需求。持续满足默认关闭，只处理一次；开启后填写 1–720 游戏小时。取消所选只移除所选需求规则。 |
| 72 | 囚犯 → 满足囚犯需求 | 选择囚犯和需求。持续满足默认关闭，只处理一次；开启后填写 1–720 游戏小时。取消所选不影响员工或其他需求。 |
| 73 | 员工 → 冻结员工需求 | 选择该组人员与需求并应用，无时长输入；取消所选只解除相应需求的冻结。 |
| 74 | 囚犯 → 冻结囚犯需求 | 选择该组人员与需求并应用，无时长输入；取消所选只解除相应需求的冻结。 |
| 75 | 员工 → 员工免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 76 | 囚犯 → 囚犯免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 77 | 医疗 → 指定人员免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 78 | 员工 → 工人移动速度 | 分别设置该组人员 1–10 倍移动速度。 |
| 79 | 员工 → 农民移动速度 | 分别设置该组人员 1–10 倍移动速度。 |
| 80 | 员工 → 警卫移动速度 | 分别设置该组人员 1–10 倍移动速度。 |
| 81 | 囚犯 → 囚犯移动速度 | 分别设置该组人员 1–10 倍移动速度。 |
| 82 | 囚犯 → 总刑期 | 选中囚犯后设定总刑期，也可延长或缩短。可连同已服刑期和安保等级一起提交。 |
| 83 | 囚犯 → 已服刑期 | 选中囚犯，填写已服刑期并核对剩余刑期。可与总刑期一起提交。 |
| 84 | 囚犯 → 安保等级 | 选择囚犯，设置安保等级并应用；可与其他已编辑人员字段联合提交。 |
| 85 | 囚犯 → 编辑囚犯特质 | 先选择囚犯，再勾选要编辑的特质和添加/移除方式，应用修改。 |
| 86 | 帮派 → 编辑帮派与职级 | 先选择囚犯，再选择帮派与职级并应用。 |
| 87 | 囚犯 → 正常释放囚犯 | 选择囚犯并走正常释放流程，不直接删除人物。 |
| 88 | 研发 → 立即完成研发 | 先查看研发队列，确认后完成当前能够结算的排队项目。 |
| 89 | 研发 → 解锁所有研发 | 启用后持续免除研发前置要求。取消后恢复要求，已经完成的研发保留。 |
| 90 | 研发 → 解锁并完成所有研发 | 核对列表并确认，一次解锁和完成当前可处理的研发，已完成项目保留。 |
| 91 | 改造 → 按正常规则立即结算 | 选择当前在办课程并应用一次，不建立持续必过规则。 |
| 92 | 改造 → 让在场学员立即通过 | 选择当前课程，一次让符合条件的在场学员通过。 |
| 93 | 改造 → 指定课程必通过 | 搜索并选择课程类型后应用；该类型符合条件的在场学员到正常结业时通过。 |
| 94 | 安保 → 高亮违禁品 | 启用后在地图标出违禁品位置；不会自动搜查或没收。 |
| 95 | 安保 → 批量控制门禁 | 选门后可持续锁开或锁闭，也可仅打开或关闭一次。取消持续控制只恢复选区内仍适用的门。 |
| 96 | 安保 → 封锁违禁品房间取得 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 97 | 安保 → 封锁违禁品探访带入 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 98 | 安保 → 封锁违禁品外部投掷 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 99 | 安保 → 搜查必发现违禁品 | 启用后在警卫实际搜查目标时保证发现藏匿违禁品。 |
| 100 | 安保 → 锁定监狱危险度 | 选择最低、最高或自定义0–100并应用锁定；取消后恢复启用前的危险度。 |
| 101 | 安保 → 禁止挖掘及延伸地道 | 启用后阻止地道新挖与延伸，保留已存在地道。 |
| 102 | 时间 → 跳到指定时刻 | 输入四位时分，例如 0830，或选普通安保作息表中的下次用餐、睡觉或自由活动，向前跳转一次。 |
| 103 | 天气 → 指定天气 | 监狱启用天气后，选择一种天气并提交，执行一次切换。 |
| 104 | 天气 → 锁定当前天气 | 启用后阻止天气自动更替；取消后恢复正常天气变化。 |
| 105 | 事件 → 暂停随机事件 | 启用后暂停随机事件自动开始，已经运行的事件继续处理。 |
| 106 | 事件 → 手动触发事件 | 搜索事件并应用触发一次，仍须符合事件条件。 |

## 面板操作与细项选择补充

- **入口与布局**：地图下方「作弊」单击开关，按住拖动保存位置，齿轮菜单可重置位置；默认双栏，大窗口图标切三栏、小窗口图标返回，窄窗口自动回双栏。分类箭头、列表翻页和顶栏中英/拼音搜索访问同一目录；「已启用的作弊」独立展开和分页。
- **数值与提交**：各倍率各自保存草稿，整倍数1–10；电池0–100%，功率kW。输入框外显示单位。全选/清空只改草稿，提交前核对各行的变更提示。地图点选/框选先回到面板预览；全图直接预览，Esc返回原范围；目标或容量改变时先复核新预览。
- **资金**：底部+10,000/−10,000每点一次进行一笔原生交易；加款/扣款页各有10,000、20,000、50,000、100,000预设与自定义金额。预设只填入草稿，点提交按钮才会记账。余额锁定时先取消锁定再加减款；保底下的操作仍须满足保底约束。
- **人员需求清单**：员工为排尿、排便、食物、安全、娱乐、舒适、环境、休息、保暖；囚犯为排尿、排便、睡眠、食物、安全、卫生、锻炼、家庭、娱乐、舒适、环境、保暖、隐私、自由、衣物、毒品、酒精、精神寄托、识字、奢侈品。满足页每页一个持续开关和统一 1–720 游戏小时，默认一次；冻结页没有时长。三列横向翻页，全选/清空修改当前组，取消所选移除目标人员中勾选需求的规则。
- **人员保护与编辑**：员工/囚犯/指定人物可选免伤、不死或两者组合。不死允许受伤。安保类别为轻刑、普通、重刑、超重刑、死刑、精神病犯、保护性拘禁。选人后可联合提交总刑期、已服刑期、安保、特质添加/移除、帮派及职级。人员、课程、事件与物品搜索列出当前游戏实际可用项，中文支持拼音和首字母。
- **门禁**：持续常开、持续常闭、仅打开一次、仅关闭一次；恢复/取消持续覆盖时还原符合条件的原门状态。仅开/关一次不建立持续规则。
- **天气与时间**：天气细项为保持当前天气、晴朗、下雨、下雪、阴天、热浪、暴雨、严寒、雷暴、极端热浪；时间细项为指定时刻、下一次用餐、下一次睡觉、下一次自由活动，指定时刻采用24小时制HHMM。指定天气可一次执行，保持天气阻止后续自动更替。
- **电力与农业**：变压器传输上限选择原版5000、自定义或解除；保底功率与零输入维持分别应用。无线按发送端→接收端及配额建立有向关系。电池一次设置、锁定、最低电量分别选择。肥效选堆肥/优质肥料并保留区域优先顺序；无限物资先要有对应库存。
- **外观**：齿轮设置字号以及背景、文字、选中颜色的六位RGB十六进制值；预览后应用，默认值再应用可还原。外观和入口位置属于玩家配置，持续规则属于监狱存档。
