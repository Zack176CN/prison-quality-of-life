# 生活与质量更新 · Prison Quality of Life

适用于 Windows Steam x64 版 **10630057**，支持原版、Tyr 1.5.0 的默认修复配置，以及该配置加上 Tyr 士气衰减的版本。

## 1.6.17：自动保存已启用的作弊功能

沿用游戏的手动保存和自动保存时机，本版自动把已经应用的持续作弊规则写入当前 `.prison`：资金模式与原数额、独立倍率、逐类开关、人物与电力对象目标、限时需求及农业区域均随这所监狱恢复。正常保存后退出，再加载即可继续；不必先打开作弊面板。切换监狱或新建监狱会清除上一所的规则。人物、门禁、电池、变压器与无线连接按对象身份恢复；已拆除、缺失或类型不符的电力目标在加载就绪后剔除，不占用规则名额。

限时满足按存档中的游戏时间计算到期，不因重载重新计时。取消已应用／取消所选只移除所选字段、范围或需求，其他规则保留；保存后取消结果也会保存。选数值、勾选、全选、清空和地图预览只是草稿，仍需点「应用」。草稿及编辑选区不作为已启用规则恢复；要修改某对象规则时重新选择对象。

加款、扣款、一次设置余额／电池电量、补仓、收获和人物编辑只执行一次，重载不重放；已经发生的结果仍按正常游戏存档保存。没有新规则记录的旧档从关闭／原版倍率开始，已有研发前置豁免记录继续兼容。更新需退出游戏、保留 `Prison QoL Backup`，在新版管理器复核选项并点击「应用」；这是可恢复的游戏补丁版。

## 1.6.17: Automatically save enabled cheats

The game’s normal manual saves and autosaves now automatically include applied ongoing cheats in the current `.prison`: balance mode and exact target, independent multipliers, category switches, actor and electrical-object targets, timed needs and agricultural regions. Save normally, quit and reload to continue; opening the cheat panel first is unnecessary. Switching or creating prisons clears the previous prison’s rules. Actor, door, battery, transformer and wireless rules use object identity. Removed, missing or wrong-type power targets are discarded after loading is ready and no longer occupy rule slots.

Timed satisfaction expires against saved in-game time instead of restarting its duration on reload. Cancel applied / Cancel selected removes only the indicated fields, scope or needs; unrelated rules remain. Save again to retain a cancellation. Numeric edits, checkboxes, Select all, Clear and map previews are drafts until Apply. Drafts and editor selections are not restored as enabled rules; pick an object again to edit its rule.

Deposits, withdrawals, one-time balance or battery settings, refills, harvests and prisoner edits execute once and are not replayed on reload. Their completed results are saved through normal game data. Older prisons without rule records begin with cheats off and stock multipliers; existing research-waiver records remain compatible. To upgrade, quit the game, keep `Prison QoL Backup`, review the options in the new manager and click Apply. This remains a reversible game-executable patch.

## 应用和恢复 / Apply and Restore

### 获取管理器 / Get the manager

- **Steam 创意工坊**。订阅条目后启动游戏一次，等模组下载完毕，再保存并退出。在资源管理器地址栏粘贴 `%LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol`，找到 **Prison QoL.exe**。[订阅页面](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)
- **GitHub**。在发布页的 **Assets** 下载 `Prison-QoL-1.6.17-Windows-x64.zip`，完整解压后找到 **Prison QoL.exe**。工坊目录未出现时也可以使用这个下载包。[GitHub 1.6.17 发布页](https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.17)
- **Steam Workshop**. Subscribe, start the game once, wait for the mod to download, then save and quit. Paste `%LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol` into the File Explorer address bar to find **Prison QoL.exe**. [Workshop page](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)
- **GitHub**. Download `Prison-QoL-1.6.17-Windows-x64.zip` from **Assets** and extract the entire archive to find **Prison QoL.exe**. Use this download if the Workshop folder is missing. [GitHub release 1.6.17](https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.17)

### 安装、升级和恢复 / Install, upgrade, and restore

本地管理器右上角可切换简体中文和 English，下次打开时会沿用选择。点「安装说明」查看完整操作步骤，或点各项旁的「详情」查看条件和游戏内设置位置。

Use the button in the top right to switch the manager between Simplified Chinese and English. The manager remembers your selection. Use **Setup guide** for installation steps and **Details** beside an option for its requirements and in-game settings.

1. 保存并退出游戏。双击 **Prison QoL.exe**。
2. 等待程序检测 Steam 库并核对游戏版本。窗口会显示选中的目录、识别到的版本和已启用的补丁。游戏换了安装盘时，可点「自动检测」重新搜索。
3. 用左侧导航切换「常用功能」「出货调度」「作物管理」「性能优化」「补丁修复」和「作弊」。「全选」可勾选各分类中兼容的功能，供给货车容量保持当前方案。性能选项默认关闭。首次使用时，默认勾选「出货调度」「出货调度台」和「均衡取货」，并选中容量的「首选方案」。首次进入游戏时，调度台仍从标准 8 格开始。已有配置时，窗口读取已应用的选择。确认后点「应用」，成功后可关闭管理器，从 Steam 正常启动游戏。
4. 更改选项时，退出游戏后再次打开应用。点「恢复原文件」可恢复首次应用时使用的原版或 Tyr 文件。

Steam 有多个库时，程序优先检查已登记的安装，并选择第一个通过版本校验的目录。要指定另一份安装，可以点「选择目录」，或把游戏文件夹或其中的 `Prison Architect64.exe` 拖进窗口。「复查当前目录」只重新读取窗口中这份安装的版本和补丁状态。

应用会先校验游戏版本，并把应用前的可执行文件保存到游戏目录内的 `Prison QoL Backup`。每次应用都从校验过的备份生成所选组合。发现未知版本或外部修改时，应用会拒绝写入。Steam 更新或验证游戏文件后，可打开应用重新确认当前状态。

升级时请保留游戏目录中的 `Prison QoL Backup`。看到「检测到旧版补丁」后，核对预选项目并点击「应用」。新版沿用仍可用的勾选，并用原始备份重新生成游戏程序，移除已停用的优化。

1. Save and close the game, then open **Prison QoL.exe**.
2. Verify the detected Steam installation. Use **自动检测** (Auto-detect) to scan again or **选择目录** (Choose folder) to select another installation. You can also drag the game folder or its `Prison Architect64.exe` into the window.
3. Use the left navigation to switch among **General**, **Dispatch**, **Crops**, **Performance**, **Bug fixes**, and **Cheats**. **Select all** checks compatible options across categories and keeps the current truck capacity mode. Performance options are off by default. On first use, **Outbound Dispatch**, **Outbound Dispatch Console**, and **Balanced pickups** are checked, with the **Preferred** capacity mode selected. The console starts with the standard eight-slot truck. The manager reads any previously applied choices. Confirm your choices and click **Apply**. After it succeeds, you can close the manager and start the game normally through Steam.
4. To change settings, close the game and reopen the manager. **恢复原文件** (Restore original file) restores the stock or Tyr executable from before the manager was applied. Keep the `Prison QoL Backup` folder when upgrading.

If the manager detects an older patch, review the preselected options and click **应用** (Apply). It rebuilds the game executable from the verified backup, carries over available selections and removes retired optimizations.

## 功能

| 开关 | 使用方法 |
| --- | --- |
| **移除树木不留树根** | 用游戏自带的方式安排拆树。工人砍完后照常产出木材，该位置不会生成新树桩。存档里已有的树桩照常拆除。 |
| **自动替换已安装的旧门** | 选择新门或墙壁，单击已安装的单格门或双格门实际占用的任一格。墙壁工具也支持拖动。游戏安排工人施工，新门或墙体成功建成后才移除旧门。 |
| **建门和墙前自动清理树木** | 墙线可直接拖过树木。无障碍墙格可先施工，门在整个占地清理后施工。同种墙体计划重叠时只提交新增格。 |
| **地图物件取样** | 在管理器勾选并应用。把光标移到地图上已放置的可建造物件上，按鼠标中键进入该物件的建造预览。 |
| **均衡取货** | 在管理器的「出货调度」下勾选此项并应用，然后在出货调度台里打开「均衡取货」。垃圾和出货物品都有积压时，加派车交替取货。此选项也兼容独立的 **Outbound Logistics - Dispatch** 模组。 |
| **员工死亡士气惩罚逐渐消退** | 从首次产生尚未消退的惩罚开始，每过 1,440 个游戏分钟减轻 1 点。衰减状态随当前游戏世界重置，员工死亡统计、无事故计时和奖励沿用原版逻辑。 |
| **修复改造计划进度保存** | 让「三振出局计划」和「鲜花疗法」沿用课程额定人数，避免课程刷新名单时清空已报名学员的进度。 |
| **修复批量复制建造后持续掉帧** | 本地管理器的「补丁修复」选项，默认开启。应用后自动释放复制建造施工标记用过的 OpenGL 缓冲。 |
| **农作物喷洒装置自动施肥** | 默认开启。在「体验优化 → 作物管理」设置。喷洒装置浇水时使用同一区域小屋里的肥料，每施肥一格用掉一袋。 |
| **喷洒播种与自动购种** | 在「体验优化 → 作物管理」开启。喷洒装置按地块记录补种，消耗同一区域小屋里的对应种子。按农业政策自动购买的种子直接计入该小屋库存。 |
| **调整小屋肥料和种子容量** | 在「体验优化 → 作物管理」开启。肥料、果实种子和农作物种子分别设置每种物资在一座小屋内的上限。 |
| **肥料自动补货** | 在「体验优化 → 作物管理」单独开启，再到「报告 → 政策 → 农业政策」设置肥料类型、每次购买量和补货频率。肥料直接计入小屋库存，成功后才扣款。 |
| **自动装置频率** | 在「体验优化 → 作物管理」开启，再到「报告 → 政策 → 农业政策」选择原版、30 游戏分钟或 1 至 24 游戏小时。 |
| **农业自动化优先** | 在「体验优化 → 作物管理」开启。优先使用满足运行条件、能处理目标的农业装置，保留人工补位。 |
| **花卉和果树损坏后自动补种** | 默认开启。游戏的「不间断种植」开启时，在有效花园或果园按原品种排补种工单。 |
| **搜查不破坏植物** | 默认开启，农田、菜园、花卉和果树分别可选。被保护的类别免受搜查附带伤害，搜查仍照常执行。 |
| **逻辑桥信号传播优化** | 本地版本已提供，默认关闭。退出游戏，在管理器独立勾选后点击「应用」，再从 Steam 启动。传播遍历较大电路时按格查询已访问位置，沿用原版邻格顺序和存档格式。 |

关闭施工补丁或恢复应用前版本前，请先完成或取消相关施工任务。继续进行跨存档的施工时，请保持相应补丁开启。

### 地图物件取样 / Pick Map Object

此选项默认关闭。退出游戏，在管理器勾选「地图物件取样」，按需在下方选择鼠标中键或 `I`、`J`、`K`、`L`、`M`、`N`、`U`、`V`、`Y`，点击「应用」后从 Steam 启动。

将光标移到地图上已放好的床、门等物件，或已建成的墙壁、地板上，按快捷键。即使当前在地基、员工等其他建造栏，或建造栏已关闭，游戏也会打开目标所属的「物品」「墙壁和门」「地板」或「公用设施」栏并选中目标。物件与地板重叠时，优先取样可建造的物件。将光标移到可放置的地块即可查看预览，再用原版操作旋转和放置。取样沿用原版的研究解锁和内容限制。光标下没有可取样的目标时，中键继续执行游戏原有操作。

取样后，建造栏会滚动到所选条目并高亮显示。筛选条件与目标冲突时，先调整物件类型或内容包筛选，目标仍被搜索词隐藏时再清空搜索词。使用自定义键时，在搜索框里输入文字仍按原来的方式操作。

**Pick Map Object** is off by default. With the game closed, enable it in the manager and choose Middle Mouse or `I`, `J`, `K`, `L`, `M`, `N`, `U`, `V`, or `Y`. Click Apply, then start the game through Steam.

Point at a placed object, finished wall, or floor tile and press the shortcut. The game selects it and opens Objects, Walls & Doors, Flooring, or Utilities, even from another menu such as Foundations or Staff or with all build menus closed. A buildable object under the pointer takes precedence over the floor. Move to a valid tile to see the preview, then rotate and place it with the stock controls. The game's research unlocks and content restrictions still apply. Middle Mouse retains its stock action where there is no eligible target.

The build menu scrolls to and highlights the selected entry. It adjusts incompatible object-type or content-pack filters first and clears the search only if the entry is still hidden. Custom keys still type normally in the search box.

### 右键取消选中物品 / Right-click to Deselect Build Item

退出游戏，在管理器的「体验优化」中勾选「右键取消选中物品」并点击「应用」。在建造栏选中物品或使用地图取样后，在地图上右键单击即可取消预览和高亮。原版同一次右键触发的任务取消先执行，随后清除建造选中。当前建造栏、标签页和搜索条件会保留。墙壁、门、地板和普通公用设施也可以这样取消。按住右键拖动、搬动物件和公用设施连线工具仍按原版操作。

Close the game, enable **Right-click to deselect build item** under **Quality of life**, and click **Apply**. After selecting an item in a build menu or picking one from the map, right-click the map to clear its preview and highlight. Any stock task cancellation triggered by the click runs first. The build menu, tab, and search stay open. This also works for walls, doors, flooring, and ordinary utilities. Right-button dragging, moving objects, and utilities connection tools keep their stock controls.

### 拼音搜索 / Pinyin Search

退出游戏，在管理器勾选「拼音搜索」并点击「应用」。从 Steam 启动后，在物品、房间、墙壁、地板或快速建造栏的原版搜索框里输入中文名称、无声调拼音或拼音首字母。用 `guidian` 或 `gd` 可以找到「跪垫」，用 `xing xing shi` 或 `xxs` 可以找到「行刑室」。拼音不区分大小写，`ü` 也可以写成 `v`。首字母可能匹配多个条目，原版分类筛选、研究和 DLC 限制照常生效。

Close the game, enable **Pinyin search** in the manager, and click **Apply**. Launch through Steam and use the existing search box in Objects, Rooms, Walls, Flooring, or Quick Builds. Search by the displayed name, toneless Pinyin, or Pinyin initials. For example, `guidian` or `gd` finds 跪垫 (Prayer Mat), and `xing xing shi` or `xxs` finds 行刑室 (Execution). Matching ignores case, and `v` can stand for `ü`. Initials may match several entries. The game's category filters, research requirements, and DLC restrictions still apply.

拼音数据随补丁离线提供，采用 Unicode 17.0.0 Unihan。 / The patch bundles offline pronunciation data from Unicode 17.0.0 Unihan. [Unicode license](features/pinyin_search/LICENSE-UNICODE.txt)

### 帮派囚犯分类 / Prisoner Gang Categories

退出游戏，在管理器的「体验优化」中勾选「帮派囚犯分类」并应用。经典模式显示红帮、绿帮和蓝帮。新版帮派模式显示毒蛇帮、碎骨帮和豺狼帮。两种模式都可选择「所有帮派」，涵盖三个帮派的成员。

- **部署分区**。解锁部署后，在原版囚犯分类旁选择帮派图标，再左键点击目标分区来设置通行范围。右键点击分区清除帮派限制。刑级和帮派限制分别保存。巡逻页使用原版巡逻工具。
- **自定义区块**。在「部署 → 自定义区块」里同时选择允许通行的刑级和帮派，再点击地图区块。两组条件都设定时，进入的囚犯需要同时符合。勾选「所有帮派」会选中三个帮派。
- **牢房分配**。游戏在原版牢房复核时检查已有的帮派分区。有符合刑级、房型、容量和通行条件的帮派牢房时，现有住户也可换房，狱警按原版押送工单接手。
- **食堂分配**。自动食堂分配会检查候选食堂能否接纳监区允许的全部帮派，共享食堂仍可作候选。厨房的供餐连线、洗衣配送和手动指定的后勤连线沿用原版。
- **紧急命令**。自由开火、搜查、防范禁闭、点名和上锁囚禁的区块选项使用与部署相同的帮派徽记。先在部署划定帮派区块，自由开火按目标囚犯所在的区块判断，防范禁闭关闭所选区块内的门。搜查、点名和上锁囚禁按帮派身份筛选囚犯。
- **定时搜查**。在支持定时搜查的搜查命令里，点「自定义日程表」，用「目标区域」选择一个帮派或「所有帮派」，再设开始时间和频率并保存。监狱存档会保留这些日程。
- **改造方案日程表**。从报告打开方案调度器，在原版分区下拉框内按帮派分区查看课程。选「所有帮派」时，共属多个帮派的房间只列一次。

Close the game, enable **Prisoner gang categories** under **Quality of life**, and apply the patch. Legacy mode shows Red, Green and Blue. Enhanced modes show the Vipers, the Bone Breakers and the Jackals. Both modes include **All Gangs**, which targets members of all three.

- **Deployment sectors**. With Deployment unlocked, choose a gang icon beside the standard prisoner categories and left-click a sector to assign access. Right-click to clear the gang restriction. The prison keeps security designations and gang access separately. Patrol uses the stock patrol tools.
- **Custom Sector**. Under **Deployment → Custom Sector**, select the allowed security levels and gangs, then click a sector. When both filters are set, prisoners must meet both. All Gangs selects all three gangs.
- **Cell allocation**. The game's normal housing review checks existing gang designations. Current occupants can move to suitable gang cells subject to the stock security, room, capacity, and access checks. Guards use the normal escort jobs.
- **Canteen allocation**. Automatic links require a canteen to admit every gang permitted in the cell block. Shared canteens remain eligible. Kitchen supply, laundry delivery, and manual logistics links use the stock systems.
- **Emergency commands**. Freefire, searches, Lockdown, Roll Call, and Bangup use the same gang emblems as Deployment. Mark gang sectors in Deployment before issuing a scoped Freefire or Lockdown order. Freefire checks the target prisoner's current sector, and Lockdown closes doors in the selected sectors. Searches, Roll Call, and Bangup target gang members.
- **Scheduled searches**. Open the custom schedule from a search command that supports scheduling. Choose a gang or All Gangs under **Targeted Area**, set the start time and frequency, and save. These schedules are stored in the prison save.
- **Program Scheduler**. Open the Scheduler under Reports and use its sector dropdown to filter programs by gang sector. All Gangs lists rooms shared by multiple gangs once.

### 逻辑桥信号传播优化 / Logic Bridge Signal Propagation

这项优化适用于使用逻辑桥连接较长线路或大片连通电路的监狱。每次传播达到 32 个已访问格后，才尝试为本次调用启用位图。地图超过 262,144 格、无法分配位图或尺寸不符时沿用原版查找。勾选和取消都应在游戏退出后点击「应用」。

The local build includes this option, off by default. Close the game, select **逻辑桥信号传播优化** (Logic Bridge Signal Propagation), click Apply, and start through Steam. The per-call bitmap becomes eligible after the first 32 visited tiles. Maps above 262,144 tiles and calls with an unavailable bitmap use the stock lookup. The option preserves the signal write order and the save format.

[隔离存档测试结果 / Isolated-save test results](性能分析/10630057/logic-bridge-live-ab.md)

[性能复核与开关调整 / Performance review](性能分析/10630057/performance-review.md)

### 自动保存、课程重排与员工栏 / Autosave, Reform Scheduling, and Staff Overview

这三项由当前工作区构建的 **Prison QoL.exe** 提供。保存并退出游戏，打开管理器，在「体验优化」勾选项目，点击「应用」，再正常启动游戏。

- **自动保存文本写入优化**位于「性能优化」，默认关闭。它合并存档格式化时重复写出的空格，缩短大型存档保存时的卡顿。启用后，自动保存仍沿用游戏设置中的间隔。
- **改造课程讲师查找优化**位于「性能优化」，默认关闭。排课时提前排除类型不匹配的物件，保留原版讲师选择。收益集中在大型监狱重排课程的那几帧。
- **员工信息栏**默认关闭。进入存档后，在顶部警卫与囚犯计数之间查看其他员工的「待命人数／总人数」。悬停可查看整体状态，以及各岗位的总数、忙碌、需要休息、休息中和待命人数。处理工单和定点安排均计入忙碌。「需要休息」可与忙碌或待命重叠。

The **Prison QoL.exe** built from this workspace includes these options. Save and exit the game, open the manager, select the desired options under **Quality of life**, click **Apply**, then start the game normally.

- **Autosave text writing optimization** is under **Performance** and off by default. It batches repeated padding written during save formatting to shorten the stall on large saves. The game keeps its configured autosave interval.
- **Reform program instructor lookup optimization** is under **Performance** and off by default. It skips unrelated object types early and preserves stock instructor choices. The benefit is concentrated in frames where a large prison reschedules its programs.
- **Staff overview** is off by default. The counter between guards and prisoners shows other employees on standby and the total employed. Hover for overall totals and each role’s busy, break needed, resting, and standby counts. Busy includes current jobs and area assignments. Staff who need a break can also be busy or on standby.

### 修复批量复制建造后持续掉帧 / Fix Sustained FPS Loss After Bulk Cloning

保存并退出游戏，打开本地 **Prison QoL.exe**，在「补丁修复」中确认该项已勾选，然后点「应用」，从 Steam 启动。启用后，游戏每次绘制复制建造的施工标记都会释放用过的 OpenGL 缓冲。原有存档可以继续玩。取消勾选并应用后，管理器会记住关闭设置。

Save and close the game, then open the local **Prison QoL.exe**. Under **Bug fixes**, leave **Fix sustained FPS loss after bulk cloning** checked, click **Apply**, and start the game through Steam. The fix releases temporary OpenGL buffers after drawing Clone construction markers. Existing saves remain usable. To turn it off, uncheck the option and click **Apply**. The manager remembers this choice.

[3× 隔离长测与施工复核 / 3× isolated run and construction checks](性能分析/10630057/construction-marker-buffer-cleanup-3x-20261125.md)

### 作物管理 / Crop Management

保存并退出游戏，打开本地 **Prison QoL.exe**。在「体验优化」打开「作物管理」总开关，再勾选所需子项，点击「应用」，从 Steam 启动。关闭总开关会停用全部九项子功能，并记住勾选和容量设置。自动施肥、自动补种和搜查保护默认勾选。肥料订购、小屋容量和自动收集器箱位扩容默认关闭。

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
- **喷洒播种与自动购种**。在管理器的「体验优化 → 作物管理」勾选此项并应用，管理器会一并勾选自动补种。在游戏的「报告 → 政策 → 农业政策」开启「不间断种植」。把小屋和农作物喷洒装置放在种植区内并为装置接通水源。覆盖内有品种记录且同区小屋有对应种子的空地，优先交给喷洒装置。每成功播种一格消耗一粒。没有品种记录的空地会保持原样。缺种、无法喷洒或本轮未能播种时，农民可按原流程补位。已有员工接手的种植工单继续执行。
- **收割后补喷**。上述播种设置也适用于自动镰刀和移动收割装置。收获结算并清理旧苗后，供水正常的喷洒装置对覆盖内的收割格补做一次播种和浇水。成功补种每格消耗同区小屋的一粒对应种子。开启自动施肥且有政策指定的肥料时，每格再消耗一袋。供水、覆盖、库存和地块须满足原有条件。正常喷洒周期照旧。
- **自动购买种子**。在同一页拖动标尺，选择每间小屋每种 1 至 100 粒，最左端关闭采购。「种子购买频率」可选每 30 游戏分钟或每 1 至 24 个游戏小时，默认每 2 小时。每间小屋按本区现有植株、待补种记录和原版种植工单确定品种，优先补充有待补种且缺货的品种。购买量受当前剩余容量、箱位和资金限制，成功买到的种子立即计入该小屋库存。购买量、频率和库存随存档保存。
- **作物、花卉和果树损坏后自动补种**。在「报告 → 政策 → 农业政策」开启「不间断种植」。果园、花园、农田和菜园的植株失效时，补丁在清运前记下原地块和品种。农田和菜园正常收获后同样保留接续种植记录。即使缺种、缺钱或已有冲突工单，待补种记录也会随监狱存档保存。条件恢复后按原版种子采购和施工流程补种，新植株种下后清除记录。主动清除、改划区域或安排其他品种可结束该格的自动补种。更新前已失去品种记录的空地需要手动选种。
- **搜查不破坏植物**。按受到附带伤害的植物类型设置，四项分别是农田作物、菜园作物、花卉和果树。勾选的类别直接跳过搜查伤害的随机判定。警卫仍执行搜查和查扣违禁品，未保护的植物仍按原版概率受损。关闭总开关会暂停所有类别的保护，管理器会记住类别勾选。

施肥、播种和农民派工共用「自动装置频率」的喷洒周期。一台装置的覆盖范围可跨多个种植区，每格使用其所属种植区的小屋库存。一个区域缺料时，装置仍可为其他有料的区域作业。装置使用「不间断施肥」选中的肥料，缺少该类型或关闭施肥时继续喷水。启用「农业自动化优先」后，设备为下一轮符合条件的工单预留物资。已启用自动补货且尚无人接单时，预先关联了其他区域料箱的施肥工单也可用本区库存完成。断水、缺料或错过喷洒时，员工可接手。员工已经接下的工单和手动提高优先级的工单照常执行。

Save and close the game, then open the local **Prison QoL.exe**. Turn on **Crop Management** under **Quality of life**, select the options you want, click **Apply**, and launch through Steam. Turning off the group deactivates its nine options and keeps your selections and capacities. Sprinkler fertilization, replanting, and search protection are on by default. Fertilizer orders, shed capacity, and auto-gatherer box slots are separate opt-ins.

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
- **Sprinkler sowing and seed orders**. Enable and apply this option under **Quality of life → Crop Management**. The manager also enables automatic replanting. Turn on **Continuous Planting** under **Reports → Policy → Farming Policy**. Place a Shed and a Crop Sprinkler in the growing area, then connect the water supply. Working sprinklers get priority on recorded empty tiles in range when a shed in that area has a seed of the right species. Each successful planting uses one seed. Tiles without a record stay empty. Farmers can handle eligible tiles if the sprinkler cannot reach them, runs out of seeds, or misses its cycle. Staff continue jobs they have already accepted.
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

在管理器的「作弊」页勾选「启用游戏内作弊工具」，应用后启动游戏。从地图下方中间打开「作弊」，首次进入「建造」并使用紧凑双栏。顶部分类选择器和左右箭头可访问全部 15 类、89 个普通功能入口；106 个原有和新增细分名称仍可通过搜索直达相应设置。首次使用默认关闭，点击管理器的「全选」会一并勾选。

- **布局和导航**。默认双栏为功能列表和设置；点击右上大窗口图标手动切换为系统、功能、设置三栏。窗口不足以容纳三栏时该按钮禁用，已开启的三栏在缩小时回退双栏。切换布局保留选项、数值和草稿。各类别分别记住选中项和分页位置。顶栏搜索可跨全部功能按中英文名称或拼音查找；点击搜索框后输入，Esc 清空查询。列表上方「已启用的作弊」可独立展开、收起和翻页，不会隐藏下方普通功能。固定「开」徽标表示实际持续生效，一次性操作不列入其中。
- **监狱资金**。任意分类列表底部的 `+10,000`、`−10,000` 通过游戏原生账本增减资金。进入「财政」可分别增加、减少、设定或锁定余额，以及设置余额保底；每个入口只提交自身操作，锁定和保底提供独立恢复按钮。增加和减少余额页各提供 10,000、20,000、50,000、100,000 四档；每次点击只记一笔，保留自定义金额和原有底部快捷按钮。当前余额保留正负号和原生小数精度。
- **移动入口**。按住地图上的「作弊」按钮拖到顺手的位置，松开保存。单击按钮打开或收起面板。点击面板左下角的「重置入口位置」可回到原位。
- **选择物品和数量**。点击物资、岗位、课程或事件名称打开搜索。查找「优质肥料」可输入 `优质肥料`、`youzhifeiliao` 或 `yzfl`。点击结果或按 Enter 选中，点击数量直接输入。每项功能分别记住本次游戏中的选区、填写内容和搜索条件。切换分类或收起再打开时，可以接着上次的位置操作。载入监狱后请重新选取地图目标。
- **批量操作**。以「农业 → 补充优质肥料」为例，输入每间 100 袋，选「框选」，在地图上圈出小屋。回到原页核对小屋数、实际可装入的袋数和跳过数，然后点击「应用」。也可直接选择「全地图」查看本次影响。切去查看门禁再回来，小屋的选区和数量仍在。若执行前小屋存量或目标发生变化，先核对更新后的数量，再决定是否应用。
- **地图选区**。点击「点选」或「框选」，在地图选好后回到面板核对预览。选「全地图」会直接预览。按 Esc 放弃当次选取并回到此前的范围。确认后点击底部「应用」。
- **需求和开关**。「人员」分别提供员工需求、囚犯需求、冻结员工需求和冻结囚犯需求。满足员工或囚犯需求时，每页只有一个「持续满足」开关和一组统一小时数。默认关闭持续，点击「应用」只满足本次勾选需求一次；开启持续后，填写 1–720 游戏小时，本次所有勾选需求共用该时长。冻结需求不需要时长。需求按三列浏览，左右按钮每次移动一列，末端保留最后一组内容。冻结需求按组提供「全选」「清空」，点击「应用」提交。「取消所选」仅解除当前选区中勾选的需求规则，未选需求和另一组保持不变。主列表可查看免费建造等开关的当前状态。
- **分栏与勾选**。「建造与拆装速度」三行各自编辑 1–10 倍率，勾选只决定本次提交或取消的目标；全选、清空均不改数值。收入倍数（接收、出口、售电）、生长和产量各栏独立编辑，仅提交改过的字段，未提交草稿跨分类和窗口布局保留。建筑免伤、禁用违禁品、无限使用按勾选项应用；全选、清空只改草稿。供电和供水分别开关。「取消应用」按当前选区或明确选中字段解除持续规则，不会清除其它栏。倍率和小时单位显示在输入框外。
- **外观**。点击面板右上方的齿轮，调整字号或输入六位 RGB 十六进制背景色、文字色和选中色。改动立即预览，点击「应用」保存给当前玩家，搜索弹层采用同一外观。「恢复默认」可预览默认值，应用后保存。

Enable **In-game cheat tools** on the manager’s **Cheats** page, apply, and start the game. The launcher starts near the bottom center of the map. The panel initially uses the compact two-column layout in **Construction**. The category selector and its arrows reach all **15 categories and 89 ordinary entries**, with **106 searchable action names** that lead to their corresponding settings. It is off on first use; the manager’s **Select all** includes this option.

- **Layout and navigation**. Two columns show functions and settings by default. Choose the **large-window icon** to manually show systems, functions and settings; the **small-window icon** returns to compact mode. The control is disabled when three columns will not fit, and an active wide layout falls back to two columns when the window shrinks. Changing layouts keeps fields, selections and drafts. Each category remembers its selection and list page. The top search finds functions across every category by English or Chinese name and Pinyin; click it to type, and press Esc to clear it. **Enabled cheats** expands a separate list with its own pages and leaves the ordinary directory visible. A fixed **Active** badge identifies ongoing rules; one-time actions are excluded.
- **Prison funds**. The `+10,000` and `−10,000` shortcuts below every category use the native ledger. **Finance** has separate entries for adding, withdrawing, setting, locking and maintaining a minimum balance. Each entry submits its own operation, and locks and minimums have a separate restore action. Deposit and withdraw pages each offer 10,000, 20,000, 50,000 and 100,000 presets. Each click makes one transaction; custom amounts and the original bottom shortcuts remain available. The current balance preserves its sign and native fractional precision.
- **Move the launcher**. Hold the left mouse button on **Cheats**, drag it to a convenient spot, then release to save its position. Click to open or close the panel. Click **Reset entry position** at the bottom of the action list to return it to its original position.
- **Pick an item and quantity**. Click the item, shed supply, staff role, program or event to search. Chinese names also accept full Pinyin and initials. For example, `yzfl` finds 优质肥料 (High Quality Fertilizer) in Simplified Chinese. Click a result or press Enter, then click the number to enter a quantity. Each action remembers its own search, fields and map selection while the prison is open, including when you close and reopen the panel. Select map targets again after loading a prison.
- **Batch actions**. For example, in **Farming → Refill high-quality fertilizer**, enter 100 units per shed and draw an area around the sheds. The form shows how many sheds qualify, how many units will fit and how many sheds will be skipped. Click **Apply** there. You can check door controls and return to the same sheds and quantity. **Whole map** shows the totals immediately. If targets or available capacity change before you apply, review the updated totals first.
- **Map selection**. Click **Point** or **Area**, pick on the map and review the preview in the panel. **Whole map** previews immediately. Esc during selection returns to your previous scope. Click **Apply** at the bottom to commit.
- **Needs and switches**. **People** has separate staff, prisoner, staff-freeze and prisoner-freeze entries. Staff and prisoner satisfaction pages each have one page-wide Keep satisfied switch and one shared hours field. Keep satisfied starts off: Apply satisfies checked needs once. Turn it on and enter 1–720 game hours to give all checked needs in that submission the same duration. Frozen needs have no duration field. Browse needs in three columns; arrows move one column at a time and keep the last group in view. **Select all** and **Clear** edit the current group. **Apply** commits the selection and **Cancel selected** removes rules for checked needs in the selected people, preserving other needs and the other group. Switches such as **Free construction** show their current state in the action list.
- **Fields and checkboxes**. Construction, dismantling and installation each have their own 1–10 multiplier. Checkboxes select the fields to apply or cancel; Select all and Clear never change their numbers. Income (intake, exports, power sales), growth and yield fields are independent and submit changed fields only. Unsubmitted drafts survive category and layout changes. Building protection, contraband blocking and unlimited use apply checked options only; Select all and Clear edit drafts. Unlimited power and water have independent switches. Cancel applied removes the selected scope or fields without clearing unrelated settings. Multiplier and hour units sit outside numeric inputs.
- **Appearance**. Use the gear to set the font size and enter six-digit RGB hex values for the background, text and selection colors. The panel previews your edits, and **Apply** saves them for your profile. Search uses the same settings. Use **Defaults** and **Apply** to restore the original settings.

### 建造与设施 / Construction & Facilities

| 功能与操作 | Action and use |
| --- | --- |
| 选区施工立即完工。框选已通过放置检查的建造工单，预览并确认。 | Finish eligible construction orders in the selected area. Review the count before applying. |
| 一键修复设施。选择范围，预览可修理的门、家具和设备，再点击应用。 | Choose a scope and preview the damaged doors, furniture and equipment before repairing them. |
| 免费建造。开启后，新提交的建造工单免除建造费用，先前的工单保留原报价。 | Waive charges on new construction orders. Existing orders keep their quotes. |
| 无限供电免除供电连接要求；无限供水免除供水连接要求。 | Unlimited power bypasses power connection requirements; unlimited water bypasses water connection requirements. |
| 无房间面积限制。关闭最低面积检查，家具等其他房间要求照常。 | Waive minimum room area. Other requirements, including furniture, still apply. |
| 地图拓展。选择上、下、左、右其中一个方向，再点击「应用」。每次按当前地图尺寸调用原版逻辑向该方向拓展一块地皮。 | **Map expansion**. Choose Up, Down, Left or Right, then click **Apply**. The game expands by one native parcel from the current edge on that side. |
| 立即完成研发。按前置条件顺序处理已加入队列的项目。 | Complete queued research in prerequisite order. |

### 物流与农业 / Logistics & Farming

| 功能与操作 | Action and use |
| --- | --- |
| 获取指定物品。选择一种原版可装箱运送的物品，输入数量，货箱直接出现在运载区。 | Select a deliverable item and quantity. Crates appear in Deliveries. |
| 补充小屋物资。选择种子或肥料，输入每间小屋的数量，再点选、框选或选择全图。预览显示小屋数、实际可入库的件数和跳过数。满仓小屋会跳过。 | Choose a seed or fertilizer and enter the amount per shed. Select one shed, an area or the whole map. The preview shows eligible sheds, units that fit and skipped sheds. Full sheds are skipped. |
| 立即运行农业装置。点选、框选或选择全图，每台喷洒器、镰刀、收割器或收集器分别检查覆盖范围、库存和空间。结果显示实际启动和跳过的台数。收集器完成一轮或断电停止后，重新满足供电、箱位和覆盖条件即可再次应用；正在运行的装置不会被重复启动。 | Select one device, an area or the whole map. Each sprinkler, scythe, harvester or collector uses its normal coverage, supply and space checks. The result shows how many started and how many were skipped. Collectors can be applied again after a completed cycle or a power interruption once their normal power, space and coverage conditions are met; running devices are not restarted. |
| 关闭植物枯萎。框选保护区，阻止区内植株因缺水枯萎。正常收割和搜索照常。选「关闭／恢复」后点「应用」可清除该监狱的保护区域。 | Protect plants in the selected area from wilting due to dehydration. Harvest and searches continue normally. Select **Off / Restore** and click **Apply** to clear protected areas. |
| 立即清运指定区域。框选垃圾区或出货区的可清运货物。出口货物走原版结算，已被运输工单接手的物品照常完成。 | Remove eligible loose cargo from selected Garbage or Exports zones. Export accounting is native, and claimed hauling work continues. |

### 人员与课程 / People & Programs

| 功能与操作 | Action and use |
| --- | --- |
| 满足员工需求。勾选需求后应用，默认只满足一次；本页统一开启「持续满足」并输入 1–720 游戏小时，本次所选需求共用时长。 | Check staff needs and Apply once by default. Enable the page-wide Keep satisfied switch and enter 1–720 game hours to apply one shared duration to this submission. |
| 满足囚犯需求。使用本页自己的「持续满足」开关和统一小时数，默认只满足一次；与员工页各自记住草稿。 | Prisoner needs have their own page-wide Keep satisfied switch and shared hours field, defaulting to one application. Staff and prisoner pages remember separate drafts. |
| 生成员工。选择岗位和人数，点选放置格并确认，生成后不扣款。 | Pick a staff role, quantity and placement tile. Hiring is free. |
| 生成囚犯接收。选择人数和游戏支持接收的安保类别，在运载区立即接收一批囚犯。保护性拘禁可通过第 17 项调整。 | Immediately admit a selected number in a security category supported by intake. Use action 17 for Protective Custody. |
| 调整囚犯。点选囚犯后，在同一表单修改总刑期、已服刑期、安保等级、特质、帮派和职级，一次应用。总刑期可设定、加刑或减刑。正常释放需另行确认。 | Pick a prisoner to edit their total sentence, time served, security category, trait, gang and rank on one form. You can set, shorten or extend the total sentence. **Apply** submits the edited settings together. Normal release has a separate confirmation. |
| 立即结算课程。选择当前具备结算条件的囚犯改造课程，按正常规则结算，或让到场学员通过。 | Choose an eligible active prisoner reform class. Settle it normally or pass attendees present in the classroom. |
| 冻结员工／囚犯需求。按组勾选需要冻结的需求，点击「应用」。勾选是本次提交目标；取消勾选不改变已生效状态。点击「取消应用」只解除当前组中本次勾选的需求，保留未选需求和另一组。 | Tick the needs to freeze for staff or prisoners and choose **Apply**. Checks select this submission; unticking does not remove a live rule. **Cancel applied** clears only checked needs in the current group and preserves unchecked needs and the other group. |

### 安保、时间与环境 / Security, Time & Environment

| 功能与操作 | Action and use |
| --- | --- |
| 全图可见。临时解除战争迷雾，关闭后恢复游戏的视野设置。 | Temporarily remove fog of war. Turn off to restore normal visibility. |
| 高亮违禁品。在地图上标出已确认的随身和藏匿位置，可照常派人搜查。 | Highlight confirmed carried and hidden contraband locations; use the normal search tools. |
| 批量控制门禁。选择常开或常闭，再点选、框选或选择全图。确认点选、框选或全图范围后，选「恢复所选范围」并点击「应用」，仅还原该范围内门各自的原设置，保留范围外的门。 | Choose hold-open or hold-closed, then select a door, an area or the whole map. Confirm the point, area or whole-map scope, select **Restore selected range** and click **Apply** to restore each door in that scope while preserving other doors. |
| 指定天气。选定天气，可同时勾选锁定。也能保持当前天气。此功能需要当前监狱已启用天气。 | Choose the weather and optionally tick the box to hold it. You can also hold the current weather. The prison must have weather enabled. |
| 控制随机事件。选择暂停可阻止新的随机触发，已发生的事件继续运行。也可从当前存档加载的事件列表中手动触发。 | Pause new random events while active events continue, or manually trigger an event from the loaded list. |
| 跳到指定时刻。输入四位时分，例如 `0830`，或跳到下一次用餐、睡觉或自由活动。三个作息快捷项读取普通安保类别的时间表。 | Enter a 24-hour time such as `0830`, or jump to the next meal, sleep or free-time period in the Medium Security timetable. |
| 作物立即成熟。在「安保、时间与环境」中点选作物、框选范围或选择全地图。核对预览中的株数，再点「应用」催熟。之后由游戏照常收获。 | **Mature crops**. Under **Security, Time & Environment**, select a plant, an area or the whole map. Review the number of plants and click **Apply**. Harvesting follows the usual game rules. |

### 扩展作弊规则 / Additional cheat rules

打开「作弊」，选择分类，再用列表下方的箭头翻页。每个独立入口连接对应的真实字段或原生操作；右侧分别显示「当前生效」和「待应用」数值。输入数值或选取地图目标，然后点底部「应用」。电池、变压器、补货、农机和清运分别保留自身的点选或框选；预览与执行使用同一类型筛选。电力的「无限供电」和供水的「无限供水」各自独立。倍率输入整数 1 至 10，`1` 是原版速度或数量。电池电量使用百分比，功率使用 kW。持续规则可逐项恢复。1.6.17 会把已应用的持续规则随当前 `.prison` 保存，包括建设与独立水电、经济、人员、环境、电力设备规则及农业区域规则；重新加载时恢复实际生效状态，未应用的输入和地图选区仍需重新选择。没有规则记录的旧存档按关闭状态开始，切换监狱不会继承上一所监狱的规则；原有研发前置豁免记录继续兼容。已结算的资金、收获或人物修改会随正常保存写入存档。

Open **Cheats**, choose a category, and use the arrows below the list to change pages. Each entry routes to its real field or native operation. **Live** and **Draft** separate the current reading from the value awaiting submission. Enter a value or pick a map target, then use **Apply** at the bottom. Batteries, transformers, shed supplies, farm equipment and cargo keep independent selections, with the same type filter used for preview and execution. **Unlimited power** in Power and **Unlimited water** in Water are independent. Multipliers take a whole number from 1 to 10, with `1` equal to the stock rate. Battery charge uses percent and power uses kW. You can restore individual ongoing rules. Version 1.6.17 saves applied ongoing rules in the current `.prison`, including construction and independent utilities, economy, people, environment, electrical equipment and agricultural area rules. Reloading restores the applied state; draft inputs and map selections must be selected again. Older saves without rule records start with the rules off, and switching prisons does not inherit the previous prison's rules. Existing research prerequisite waiver records remain compatible. Completed transactions, harvests and changes to prisoners are saved normally.

| 游戏内位置 / Category | 功能与用法 / What to change |
| --- | --- |
| 建造与设施 · 财政 / Construction & Facilities · Finance | **监狱余额**可增加、减少或设定。可直接锁定当时余额，包括零或欠款，也可单独设置余额保底。**收入倍数**分别设置每日联邦拨款、新囚犯入监补贴和货物出口收入。 / **Prison balance** lets you add, subtract or set funds. Lock the current balance, including zero or debt, or set an independent minimum. **Income multipliers** separately affect the daily federal grant, intake payments and exported goods. |
| 建造与设施 · 建造 / Construction | **建筑免伤**分别勾选墙、门、家具和设备。墙体保护作用于火灾、雷击等环境破坏。**施工与拆装速度**分别调整工人施工、拆除和安装的实际工作进度。 / **Prevent building damage** has separate controls for walls, doors, furniture and equipment. Wall protection covers environmental damage such as fire and lightning. **Work speeds** changes workers’ construction, dismantling and installation rates independently. |
| 建造与设施 · 发电与用电 / Generation and demand | **发电量倍数**可分别设普通、太阳能、风力、混合和备用发电。**可再生能源恒满功率**可分别选太阳能或风力。**用电需求倍数**可点选、框选或应用全图。**电容器倍数**调整电容贡献。 / **Generator output** sets the rate by generator type. **Maximum renewable output** can be enabled separately for solar and wind. **Power demand** accepts a device, an area or the whole map. **Capacitor multiplier** changes each capacitor’s contribution. |
| 建造与设施 · 储能与电网 / Storage and networks | **电池容量倍数**改变同样电量占用的容量比例。**电池电量**可一次设置、锁定或保底。**忽略电网过载**使电站在过载时继续工作。**连通供电网络**让实际接通的普通电站共同供电。**售电价格倍数**调整已售电量的收入。 / **Battery capacity** changes how much energy a full battery stores. **Battery charge** sets, locks or maintains a minimum charge. **Ignore power overload** keeps a station running. **Link power networks** pools physically connected standard stations. **Electricity sale price** changes revenue per unit actually sold. |
| 建造与设施 · 变压器 / Transformers | **传输上限**可恢复原版 5,000、输入自定义上限或解除上限。**输出增幅**调整输出倍率。**保底供电**设最低输出，可单选零输入时维持。**无线输电**依次点选发送与接收端，再填写传输配额。 / **Transformer limit** offers the stock 5,000, a custom ceiling or unlimited throughput. **Output gain** changes the output rate. **Minimum output** sets a floor, with a separate switch for zero input. For **Wireless power transfer**, pick a sender and a receiver and enter the allocation. |
| 物流与农业 / Logistics & Agriculture | **无限物资**可分别用于种子、堆肥、优质肥料、食材和建材，需要先有相应物资。**作物产量**按农田、菜园和果园设置。**生长速度**分别设置作物、果树和普通树木。**保持肥料效果**让所选地块享受指定肥料的生长加成，重叠处采用最后应用的设置。 / **Unlimited supplies** reuses existing seeds, compost, premium fertilizer, ingredients or building materials. **Crop yield** has separate field, allotment and orchard rates. **Growth** has separate crop, fruit-tree and ordinary-tree rates. **Keep fertilizer effect** applies the selected fertilizer bonus in an area. The most recently applied overlapping area takes precedence. |
| 人员与课程 / Personnel & Programs | **人员免伤与不死**可选全体员工、全体囚犯或指定人物。不死模式仍会受伤。**移动速度**分别设工人、农民、警卫、囚犯。进入**调整囚犯**并选人后，可添加或移除**特质**、更改**帮派与职级**、填写**总刑期与已服刑期**。**课程必过**选中在办课程，学员到正常结业时通过。 / **Immunity and survival** can protect staff, prisoners or one person. Survival allows injury. **Movement speed** has four independent groups. Under **Edit prisoner**, select the prisoner to edit **traits**, **gang and rank**, or **total and served sentence**. Enable **guaranteed course passes** for a course to pass eligible attendees at normal graduation. |
| 安保、时间与环境 / Security, Time & Environment | **危险等级锁定**可设最低、最高或指定值。**违禁品来源**分别控制房间、探访和围墙投掷。**搜查必定发现**在警卫实际搜查到目标时生效。**禁止挖掘地道**阻止新挖和延伸，已存在的地道保留。 / **Danger lock** accepts a minimum, maximum or custom level. **Contraband sources** controls rooms, visits and throw-ins independently. **Guaranteed discovery** acts when a guard actually searches a target. **Block tunnelling** prevents new digging and extension while preserving existing tunnels. |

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

1.6.1 已在隔离的 Tyr 1.5.0 游戏中用中文搜索「调度」找到设备，核对 200 元造价，在室外建成并成功加派一辆标准货车。

Version 1.6.1 was tested in an isolated Tyr 1.5.0 game. The console appeared in Chinese object search, cost 200, was built outdoors, and dispatched one standard truck.

## 从 Tyr 切换员工士气衰减

管理器会核对游戏程序中的 Tyr 指令。检测到 Tyr 的同类选项时，此复选框会变灰，其他已支持的选项仍可使用。

1. 保存并退出游戏。若已经应用过本管理器的补丁，先在本管理器点「恢复原文件」，回到当时的 Tyr 底本。
2. 打开 Tyr 1.5.0 管理器，取消 **Staff death morale penalty fades** 并应用。可以保留 Tyr 的默认修复。
3. 重新打开本管理器核对状态，勾选「员工死亡士气惩罚逐渐消退」和需要的其他选项，然后点击「应用」。

兼容检测依据 Tyr 1.5.0 的公开补丁定义。 [Tyr v1.5.0 源码](https://github.com/Tyr077/tyrs-prison-architect-community-patch/blob/v1.5.0/patches/tweak-staff-death-morale-decay.patch.json)

## 安全软件提示

正式安装和恢复都从 `Prison QoL.exe` 操作。1.0.0 版曾在火绒实时防护开启时，用 Tyr 1.5.0 副本验证同时应用三项功能、核对生成文件并恢复。该次火绒自定义扫描报告 0 项风险。

此前被隔离的 `ApplyInstalled.exe` 是已停用的临时测试工具。请保留其隔离状态。如果新提示指向正式应用或应用后的 `Prison Architect64.exe`，请暂停使用，并保留告警路径、检测名称和日志以便复查。

## 源码和扩展

用户只需 `Prison QoL.exe`。补丁数据已嵌入，无需 Python 或 PowerShell。

- `features/` 保存各项原生补丁的源码和模块数据。
- `catalog/legacy/` 保存旧版布局和输出哈希，供管理器识别、升级和恢复旧补丁配置。
- `catalog/patches.json` 保留完整补丁数据与升级历史，由 `build_patch_catalog.py` 根据受支持的 Windows 游戏文件生成。构建需 Python 3 和 Windows .NET Framework 4.x，运行 `app/Build-App.ps1` 会无损打包为同名单文件 `Prison QoL.exe`，玩家仍只需该 EXE。
- The catalog includes all current patches and upgrade history. Building with `app/Build-App.ps1` requires Python 3 and Windows .NET Framework 4.x and losslessly packages the data into the same single `Prison QoL.exe` that players use.

均衡取货的原生规则随源码提供，仍识别旧调度台的取货标记。

已确认的游戏调用链、对照测试与性能分析入口见 [游戏底层笔记](游戏底层笔记.md)。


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

## 游戏内106条可搜索目录逐项说明

以下是15分类下的106条可搜索目录记录，不代表106套互不相关的系统；普通列表把关联字段合并为89个入口，搜索仍能直达细项。通常用「应用」提交该行的数额、范围和勾选；财政加减款预设按钮点击即提交一次交易。倍率为整数1–10，电池用0–100%，电力配额用kW。子选项与入口按实际面板列出。

| # | 分类 → 可搜索目录名称 | 作用与使用方式 |
| --- | --- | --- |
| 1 | 建造 → 选区施工立即完工 | 点选、框选或全图预览后应用，一次完成符合条件的施工。 |
| 2 | 建造 → 免费建造 | 启用后免除新建造工单费用；取消后新工单恢复收费。 |
| 3 | 建造 → 建造速度倍数 | 编辑该项独立1–10倍数并应用，调整工人的对应施工进度。 |
| 4 | 建造 → 拆除速度倍数 | 编辑该项独立1–10倍数并应用，调整工人的对应施工进度。 |
| 5 | 建造 → 安装速度倍数 | 编辑该项独立1–10倍数并应用，调整工人的对应施工进度。 |
| 6 | 建造 → 一键修复设施 | 选择范围后应用，一次修复可维修设施。 |
| 7 | 建造 → 墙壁免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 8 | 建造 → 门免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 9 | 建造 → 家具免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 10 | 建造 → 设备免伤 | 勾选该类后应用，阻止对应设施伤害；可按类取消。 |
| 11 | 建造 → 无房间面积限制 | 启用后免除房间最小面积要求，其余房间条件照常。 |
| 12 | 地图 → 地图拓展 | 选择上、下、左或右方向后应用，一次拓展一块原版地皮。 |
| 13 | 地图 → 全图可见 | 启用全图视野；取消后恢复正常视野判定。 |
| 14 | 财政 → 增加余额 | 输入金额，或点1万/2万/5万/10万预设，一次加款并正常入账。 |
| 15 | 财政 → 减少余额 | 输入金额或点预设，一次扣款；余额锁定时须先解除锁定。 |
| 16 | 财政 → 设定余额 | 输入目标余额并应用一次；不会在重载时重复设置。 |
| 17 | 财政 → 锁定当前余额 | 锁定当时的精确余额，包括零、小数或欠款；取消恢复自由变化。 |
| 18 | 财政 → 余额保底 | 输入并应用余额下限；低于下限时补至下限，不能同时使用余额锁定。 |
| 19 | 财政 → 每日补助倍数 | 编辑该项独立1–10倍数并应用，只影响对应收入来源。 |
| 20 | 财政 → 接收囚犯收入倍数 | 编辑该项独立1–10倍数并应用，只影响对应收入来源。 |
| 21 | 财政 → 货物出口收入倍数 | 编辑该项独立1–10倍数并应用，只影响对应收入来源。 |
| 22 | 电力 → 变压器传输上限 | 选择变压器范围；可用原版5000、自定义或解除上限；应用后持续生效。 |
| 23 | 电力 → 变压器输出倍数 | 选择变压器范围并应用1–10倍输出增幅。 |
| 24 | 电力 → 变压器保底供电 | 选择变压器范围并应用；保底功率与零输入维持是独立设置。 |
| 25 | 电力 → 零输入时维持输出 | 选择变压器范围并应用；保底功率与零输入维持是独立设置。 |
| 26 | 电力 → 无线输电 | 依次点选发送、接收变压器并填写kW配额；应用建立有向连接，不能形成循环。 |
| 27 | 电力 → 普通发电机发电倍数 | 编辑该类发电设备的独立1–10倍数并应用。 |
| 28 | 电力 → 太阳能发电倍数 | 编辑该类发电设备的独立1–10倍数并应用。 |
| 29 | 电力 → 风力发电倍数 | 编辑该类发电设备的独立1–10倍数并应用。 |
| 30 | 电力 → 风光混合发电倍数 | 编辑该类发电设备的独立1–10倍数并应用。 |
| 31 | 电力 → 备用发电机发电倍数 | 编辑该类发电设备的独立1–10倍数并应用。 |
| 32 | 电力 → 太阳能恒满功率 | 独立启用该类可再生能源的恒满功率条件。 |
| 33 | 电力 → 风力恒满功率 | 独立启用该类可再生能源的恒满功率条件。 |
| 34 | 电力 → 电容器倍数 | 应用1–10倍数，改变普通和大型电容器的供电贡献。 |
| 35 | 电力 → 电池容量倍数 | 应用1–10倍数，改变满电容量，并保持充放电与售电的容量换算一致。 |
| 36 | 电力 → 一次设置电池电量 | 选择电池范围，填0–100%并应用一次；重载不会再次充电。 |
| 37 | 电力 → 锁定电池电量 | 选择电池范围，填0–100%并应用持续锁定。 |
| 38 | 电力 → 电池最低电量 | 选择电池范围，填0–100%并应用最低电量。 |
| 39 | 电力 → 用电需求倍数 | 点选、框选或全图选择用电设备，应用1–10倍需求；保留各区域规则。 |
| 40 | 电力 → 忽略电网过载 | 启用后忽略适用电站的电网过载停机条件。 |
| 41 | 电力 → 连通供电网络 | 启用后让实际连接在一起的普通电站共同供电；不是远程无线连接。 |
| 42 | 财政 → 售电价格倍数 | 应用独立1–10倍数，只改变实际售出电量的价格。 |
| 43 | 电力 → 无限供电 | 独立启用本项，无需对应水源或电源即可运行适用设备。 |
| 44 | 供水 → 无限供水 | 独立启用本项，无需对应水源或电源即可运行适用设备。 |
| 45 | 农业 → 补充小屋种子 | 选择种子品种或对应肥料、每屋数量与小屋范围；只补可容纳的数量。 |
| 46 | 农业 → 补充小屋堆肥 | 选择种子品种或对应肥料、每屋数量与小屋范围；只补可容纳的数量。 |
| 47 | 农业 → 补充小屋优质肥料 | 选择种子品种或对应肥料、每屋数量与小屋范围；只补可容纳的数量。 |
| 48 | 农业 → 立即运行喷洒装置 | 选择该类已建成设备后应用；仍检查电力、供水、空间或路线条件。 |
| 49 | 农业 → 立即运行自动镰刀 | 选择该类已建成设备后应用；仍检查电力、供水、空间或路线条件。 |
| 50 | 农业 → 立即运行自动收割装置 | 选择该类已建成设备后应用；仍检查电力、供水、空间或路线条件。 |
| 51 | 农业 → 立即运行自动收集器 | 选择该类已建成设备后应用；仍检查电力、供水、空间或路线条件。 |
| 52 | 农业 → 作物立即成熟 | 选择作物范围并预览、应用，一次推进到可成熟阶段。 |
| 53 | 农业 → 关闭植物枯萎 | 框选保护区域并应用；只阻止缺水枯萎，保留正常生长与收获。 |
| 54 | 农业 → 农作物生长倍数 | 分别设置该类植物1–10倍自然生长速度，原版季节等生长条件保留。 |
| 55 | 农业 → 果树生长倍数 | 分别设置该类植物1–10倍自然生长速度，原版季节等生长条件保留。 |
| 56 | 农业 → 普通树木生长倍数 | 分别设置该类植物1–10倍自然生长速度，原版季节等生长条件保留。 |
| 57 | 农业 → 农田产量倍数 | 分别设置该类种植区1–10倍产量，不与其他种植区共用倍率。 |
| 58 | 农业 → 菜园产量倍数 | 分别设置该类种植区1–10倍产量，不与其他种植区共用倍率。 |
| 59 | 农业 → 果园产量倍数 | 分别设置该类种植区1–10倍产量，不与其他种植区共用倍率。 |
| 60 | 农业 → 保持肥料效果 | 选择堆肥或优质肥料效果及点/区/全图范围；应用生长加成，重叠区域以后应用者优先。 |
| 61 | 物流 → 获取指定物品 | 搜索物品、填写数量并应用一次，将物品放入运载区。 |
| 62 | 物流 → 清运垃圾区 | 选择区域并预览；只清理对应垃圾/出货区中符合条件、未被领取的货物，出口收入按正常规则入账。 |
| 63 | 物流 → 清运出货区 | 选择区域并预览；只清理对应垃圾/出货区中符合条件、未被领取的货物，出口收入按正常规则入账。 |
| 64 | 物资 → 种子无限使用 | 先准备对应物资，勾选并应用后重复使用现有库存；不会自动生成该物资。 |
| 65 | 物资 → 堆肥无限使用 | 先准备对应物资，勾选并应用后重复使用现有库存；不会自动生成该物资。 |
| 66 | 物资 → 优质肥料无限使用 | 先准备对应物资，勾选并应用后重复使用现有库存；不会自动生成该物资。 |
| 67 | 物资 → 食材无限使用 | 先准备对应物资，勾选并应用后重复使用现有库存；不会自动生成该物资。 |
| 68 | 物资 → 建材无限使用 | 先准备对应物资，勾选并应用后重复使用现有库存；不会自动生成该物资。 |
| 69 | 人员 → 生成员工 | 搜索岗位、填写数量、选择生成位置后应用，免费生成对应员工。 |
| 70 | 人员 → 立即接收囚犯 | 选择囚犯类别和人数后应用，按正常入监流程登记到达。 |
| 71 | 人员 → 满足员工需求 | 选择员工和需求。持续满足默认关闭，只处理一次；开启后填写1–720游戏小时。取消所选只移除所选需求规则。 |
| 72 | 人员 → 满足囚犯需求 | 选择囚犯和需求。持续满足默认关闭，只处理一次；开启后填写1–720游戏小时。取消所选不影响员工或其他需求。 |
| 73 | 人员 → 冻结员工需求 | 选择该组人员与需求并应用，无时长输入；取消所选只解除相应需求的冻结。 |
| 74 | 人员 → 冻结囚犯需求 | 选择该组人员与需求并应用，无时长输入；取消所选只解除相应需求的冻结。 |
| 75 | 人员 → 员工免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 76 | 人员 → 囚犯免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 77 | 人员 → 指定人员免伤与无敌 | 选免伤、不死或组合模式并应用；不死仍可受伤。指定人员需重新点选目标后操作。 |
| 78 | 人员 → 工人移动速度 | 分别设置该组人员1–10倍移动速度。 |
| 79 | 人员 → 农民移动速度 | 分别设置该组人员1–10倍移动速度。 |
| 80 | 人员 → 警卫移动速度 | 分别设置该组人员1–10倍移动速度。 |
| 81 | 人员 → 囚犯移动速度 | 分别设置该组人员1–10倍移动速度。 |
| 82 | 人员 → 总刑期 | 先选择囚犯；编辑总刑期或已服刑期，可与其他已编辑人员字段一起提交。 |
| 83 | 人员 → 已服刑期 | 先选择囚犯；编辑总刑期或已服刑期，可与其他已编辑人员字段一起提交。 |
| 84 | 人员 → 安保等级 | 选择囚犯，设置安保等级并应用；可与其他已编辑人员字段联合提交。 |
| 85 | 人员 → 编辑囚犯特质 | 先选择囚犯，再勾选要编辑的特质和添加/移除方式，应用修改。 |
| 86 | 人员 → 编辑帮派与职级 | 先选择囚犯，再选择帮派与职级并应用。 |
| 87 | 人员 → 正常释放囚犯 | 选择囚犯并走正常释放流程，不直接删除人物。 |
| 88 | 研发 → 立即完成研发 | 一次完成当前已排队研发。 |
| 89 | 研发 → 解锁所有研发 | 启用持续研发前置豁免；可取消，不代替一次完成全部研发。 |
| 90 | 研发 → 解锁并完成所有研发 | 一次解锁并完成全部研发。 |
| 91 | 改造 → 按正常规则立即结算 | 选择当前在办课程并应用一次，不建立持续必过规则。 |
| 92 | 改造 → 让在场学员立即通过 | 选择当前课程，一次让符合条件的在场学员通过。 |
| 93 | 改造 → 指定课程必通过 | 搜索并选择课程类型后应用；该类型符合条件的在场学员到正常结业时通过。 |
| 94 | 安保 → 高亮违禁品 | 启用后在地图标出违禁品位置；不会自动搜查或没收。 |
| 95 | 安保 → 批量控制门禁 | 点选、框选或全图预览，选择锁开、锁闭或恢复；取消只恢复所选覆盖中仍符合条件的门。 |
| 96 | 安保 → 封锁违禁品房间取得 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 97 | 安保 → 封锁违禁品探访带入 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 98 | 安保 → 封锁违禁品外部投掷 | 勾选该来源并应用，仅阻止对应途径产生或带入违禁品。 |
| 99 | 安保 → 搜查必发现违禁品 | 启用后在警卫实际搜查目标时保证发现藏匿违禁品。 |
| 100 | 安保 → 锁定监狱危险度 | 选择最低、最高或自定义0–100并应用锁定；取消后恢复启用前的危险度。 |
| 101 | 安保 → 禁止挖掘及延伸地道 | 启用后阻止地道新挖与延伸，保留已存在地道。 |
| 102 | 时间 → 跳到指定时刻 | 输入一天中的目标时间，或选择下一作息活动后应用；一次向前跳转。 |
| 103 | 天气 → 指定天气 | 指定天气并应用一次。 |
| 104 | 天气 → 锁定当前天气 | 启用后阻止天气自动更替；取消后恢复正常天气变化。 |
| 105 | 事件 → 暂停随机事件 | 启用后暂停随机事件自动开始，已经运行的事件继续处理。 |
| 106 | 事件 → 手动触发事件 | 搜索事件并应用触发一次，仍须符合事件条件。 |

## 面板操作与细项选择补充

- **入口与布局**：地图下方「作弊」单击开关，按住拖动保存位置，面板底部可重置位置；默认双栏，大窗口图标切三栏、小窗口图标返回，窄窗口自动回双栏。分类箭头、列表翻页和顶栏中英/拼音搜索访问同一目录；「已启用的作弊」独立展开和分页。
- **数值与提交**：各倍率各自保存草稿，整倍数1–10；电池0–100%，功率kW。输入框外显示单位。全选/清空只改草稿，勾选只决定本次要应用或取消的字段。地图点选/框选先回到面板预览；全图直接预览，Esc返回原范围；目标或容量改变时先复核新预览。
- **资金**：底部+10,000/−10,000每点一次进行一笔原生交易；加款/扣款页各有10,000、20,000、50,000、100,000预设与自定义金额。点击预设即执行一次。余额锁定时先取消锁定再加减款；保底下的操作仍须满足保底约束。
- **人员需求清单**：员工为排尿、排便、食物、安全、娱乐、舒适、环境、休息、保暖；囚犯为排尿、排便、睡眠、食物、安全、卫生、锻炼、家庭、娱乐、舒适、环境、保暖、隐私、自由、衣物、毒品、酒精、精神寄托、识字、奢侈品。满足页每页一个持续开关和统一1–720游戏小时，默认一次；冻结页没有时长。三列横向翻页，全选/清空修改当前组，取消所选移除目标人员中勾选需求的规则。
- **人员保护与编辑**：员工/囚犯/指定人物可选免伤、不死或两者组合。不死允许受伤。安保类别为轻刑、普通、重刑、超重刑、死刑、精神病犯、保护性拘禁。选人后可联合提交总刑期、已服刑期、安保、特质添加/移除、帮派及职级。人员、课程、事件与物品搜索列出当前游戏实际可用项，中文支持拼音和首字母。
- **门禁**：持续常开、持续常闭、仅打开一次、仅关闭一次；恢复/取消持续覆盖时还原符合条件的原门状态。仅开/关一次不建立持续规则。
- **天气与时间**：天气细项为保持当前天气、晴朗、下雨、下雪、阴天、热浪、暴雨、严寒、雷暴、极端热浪；时间细项为指定时刻、下一次用餐、下一次睡觉、下一次自由活动，指定时刻采用24小时制HHMM。指定天气可一次执行，保持天气阻止后续自动更替。
- **电力与农业**：变压器传输上限选择原版5000、自定义或解除；保底功率与零输入维持分别应用。无线按发送端→接收端及配额建立有向关系。电池一次设置、锁定、最低电量分别选择。肥效选堆肥/优质肥料并保留区域优先顺序；无限物资先要有对应库存。
- **外观**：齿轮设置字号以及背景、文字、选中颜色的六位RGB十六进制值；预览后应用，默认值再应用可还原。外观和入口位置属于玩家配置，持续规则属于监狱存档。

## 复现本次发布

完整补丁目录和兼容历史保存在 `catalog/releases/v1.6.17.qcp`.

```powershell
powershell -NoProfile -File .\tools\Restore-ReleaseCatalog.ps1
python .\tools\verify_release_source.py
powershell -NoProfile -File .\app\Build-App.ps1 -CatalogPath .\catalog\patches.json -OutputPath '.\build\Prison QoL.exe'
```
