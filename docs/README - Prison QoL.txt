生活与质量更新 · Prison Quality of Life 1.6.17
适用于《监狱建筑师》Windows Steam x64 构建 10630057。支持原版和已识别的 Tyr 1.5.0 配置。通过独立管理器 Prison QoL.exe 应用补丁，再从 Steam 正常启动。
本版主要新增持续作弊规则随监狱保存、重载恢复、取消结果保存及旧档缺失记录回退。原有15分类作弊、农业、调度和安装操作保留。

下载、安装与升级
1. 任选一种方式获取管理器。
   • Steam 创意工坊。点击「订阅」，启动游戏，等待模组下载完成，再保存退出。在资源管理器地址栏粘贴下方路径。
     %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
   • GitHub。在 https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.17 的 Assets 下载 Prison-QoL-1.6.17-Windows-x64.zip，完整解压。订阅目录未出现时也可用此法。
2. 保存并完全退出游戏，再双击对应目录里的 Prison QoL.exe。
3. 管理器右上角可切换简体中文和 English。点「安装说明」可查看安装步骤，点各选项旁的「详情」可查看使用条件和游戏内设置位置。
4. 核对自动识别的安装路径和版本。点「自动检测」可重新搜索，或点「选择目录…」指定含 Prison Architect64.exe 的文件夹。在 Steam 库右键《监狱建筑师》，点「管理 → 浏览本地文件」即可找到。
5. 用左侧菜单切换「常用功能」「出货调度」「作物管理」「性能优化」「补丁修复」和「作弊」，勾选所需选项。「全选」勾选各分类的兼容功能，已有的容量方案和取样快捷键继续沿用。性能选项默认关闭。核对后点「应用」，成功后从 Steam 启动。
6. 首次使用时默认勾选出货调度、调度台和均衡取货，容量采用首选方案。已有出货调度配置时，均衡取货沿用已应用的选择。已恢复原文件或只应用过其他功能时，均衡取货显示为预选项，开启「出货调度」后才能应用。
7. 升级时请保留游戏目录中的 Prison QoL Backup。打开新版管理器，核对读到的选项，再次点「应用」。首次应用时，管理器会把应用前的原版或 Tyr 游戏文件存入该目录。需要恢复时，先退出游戏，再点击「恢复原文件」。

建造交互
• 建门和墙前自动清理树木。墙线可直接拖过树木或树桩，无障碍的墙格先派工，受阻的墙格清理后各自派工。门会等整个占地清理完。同种墙线重复规划时只提交新增格。旧存档中尚未结算的计划也会扣除跳过的重复格费用。
• 地图物件取样。勾选并应用后，将光标指向已放置的物件、门、墙壁、围栏或地板，按鼠标中键，或使用管理器中自选的快捷键。游戏打开对应的物品、墙壁和门、地板或公用设施栏，滚到所选条目并高亮。选项会沿用原版的内容和研究限制。物件与地板重叠时优先取样物件。
• 取样后的菜单。如果目标被当前筛选隐藏，会先调整相关的物件类型或内容包筛选。目标仍被搜索词隐藏时才清空搜索词。自选快捷键在搜索框内可照常输入。
• 拼音搜索。启用并应用后，在物品、房间、墙壁和门、地板或快速建造的原版搜索框输入中文名、无声调全拼或首字母。例如 guidian 和 gd 都可查找「跪垫」，jiaoshi 和 js 可查找「教室」。支持大小写，ü 可写成 v。首字母可能匹配多个项目，游戏原有分类和内容限制照常生效。
• 右键取消选中物品。启用并应用后，从建造栏或用地图取样选中物品，然后在地图上右键单击。游戏先按原版规则处理该次右键的工单取消，再清除建造预览及高亮，保留建造栏、标签页和搜索词。墙壁、门、地板和普通公用设施也可这样取消。按住右键拖动、搬动物件和设施连线沿用原版操作。

游戏内作弊需求与数值
• 满足员工或囚犯需求：每页共用一个「持续满足」开关和一组小时数。默认只满足一次；开启持续并填写 1–720 游戏小时，本次勾选需求统一使用该时长。需求按三列浏览，左右按钮每次移动一列，末端保留最后一组内容。全选、清空只改待提交目标。
• 建造与拆装、收入、生长和产量等数值分栏分别编辑、保留自己的草稿，不使用共用倍率。

作物管理与农业政策
1. 退出游戏，打开管理器，在「体验优化」打开「作物管理」总开关，勾选需要的子项，点击「应用」，再从 Steam 启动。关闭总开关后，九项子功能停用，保留原有选择。
2. 喷洒播种与自动购种。勾选时会一并启用自动补种。在「报告 → 政策 → 农业政策」开启「不间断种植」。在种植区建小屋并给喷洒装置接通供水。装置按覆盖内空地的品种记录补种，每格消耗该地块所属区小屋的一粒对应种子。同一台装置覆盖多个种植区时，每个区各用自己的库存。无品种记录的地块需要先手动选种。
3. 自动购买种子。在同一页把标尺设为每种每单 1–100 粒，拨到最左端可关闭采购。「种子购买频率」可选 30 游戏分钟或 1–24 游戏小时，默认 2 小时。品种由小屋所在种植区的植株、待补种记录和种植工单决定。
4. 喷洒施肥和肥料自动补货。先在「不间断施肥」选堆肥或优质肥料，再设置购肥量与频率。每成功施肥一格从地块所属区的小屋取一袋。一区缺少所选肥料时，仍可喷水，覆盖的其他区有料就照常施肥。自动采购直接入下单的小屋，按该品种余量、可用箱位和资金限制数量，入库后才扣款。开启自定义小屋容量会把货位从 5 增为 6，给同时保留常见四种种子和两种肥料留出空间。肥料、果实种子和农作物种子仍逐品种计数，默认 2,000 袋、200 粒和 500 粒，各可设 1–5,000。
5. 农业自动化优先。可运行且覆盖目标的设备优先。喷洒装置可接手只绑定闲置物资的种植和施肥工单，包括闲置货箱原先绑定在其他小屋的情况。设备按目标格所属区取货，已经派人、正在执行、提高优先级或占用整箱搬运的工作照常。设备无法完成时可由员工补位。启用「自动装置频率」后，可在农业政策选原版、30 游戏分钟或 1–24 游戏小时。
6. 待补种记录与搜查保护。农田、菜园、花园、果园的原品种记录随监狱保存。农田和菜园收获后也可按记录接续种植。按类勾选搜查保护后，警卫仍会搜查及没收违禁品。自动收集器扩容提高箱位数，每箱容量沿用原版。
7. 收割后补喷。沿用「喷洒播种与自动购种」和「不间断种植」。自动镰刀或移动收割装置收完且旧苗已清理时，供水正常的喷洒装置为覆盖内的收割格补种、浇水，每格取同区小屋一粒对应种子。启用自动施肥且有政策指定的肥料时，每格再取一袋。正常喷洒周期照旧。收割过程中重载存档时，该次仍走原有补种流程。
8. 人工备用量。在农业政策里，开启肥料自动补货可调「小屋肥料人工备用量」，开启喷洒播种与自动购种可调「每种种子人工备用量」。均可设 0–100，各小屋按品种独立计算，默认每种肥料 100 袋、每种种子 10 粒。打开小屋选项，可让本屋依次选跟随政策、0、10、25、50 或 100。人工每单只领一份，已领取或待退回的物资仍计入补货库存。启用小屋扩容后，悬停可查看设备、人工和已领取的数量。相关设置与领用记录随存档保存。

帮派、员工栏与性能修复
• 在管理器开启「帮派囚犯分类」。解锁部署后，用各帮派或「全部帮派」图标给区域分配范围。牢房和食堂分配沿用正常规则及原有条件。紧急命令、定时搜查和课程筛选也可选择帮派范围。
• 「员工信息栏」显示除警卫和囚犯以外的员工可用／总人数。悬停查看各岗位需要休息、休息中和待命的人数。
• 「修复批量复制建造后持续掉帧」默认开启。大型存档写入和改造课程讲师查找是独立的性能选项，默认关闭。适用场景和基准记录可在源码页查看。

使用出货调度台、自动派车和均衡取货
1. 从独立的旧物流模组迁移时，先在「保存监狱」另存一份备份。若使用旧模组的调度台，关闭自动调度和均衡取货，停止手动派车，等额外车驶离，再拆除旧调度台并保存迁移用存档。在「附加功能 → 模组」停用旧 12 格、16 格和 Outbound Logistics - Dispatch，完全退出。应用新版后直接从 Steam 启动，停用旧 Start Balanced Logistics.cmd。首次重载若提示缺少模组，请核对是否为刚停用的旧模组。确认存档使用新版功能后，可在 Steam 的对应旧条目退订。
2. 在管理器勾选「出货调度」及其下的「出货调度台」。想轮流清运垃圾和出口货物时，同时勾选「均衡取货」。点击「应用」，从 Steam 启动并载入监狱。
3. 在「物件」栏搜索「出货调度台」，也可在送货区、垃圾区或出货区的推荐物件中找到它。造价 200，占一格，可建在室内、室外或区域外。建成后选中设备。
4. 点击「召唤一辆货车」或「召唤两辆货车」。队列最多等待 5 辆，每次加派至少间隔 5 个游戏分钟。「货车上限」可设为 1–5，已进场的供给货车也会计入。道路入口被占用时，请等现有车辆通过。
5. 反复点击「自动调度」在关闭和每 15、30、60 游戏分钟检查之间切换。点击「积压门槛」选择 4、8 或 16 堆（默认 8 堆）。达到门槛时每次尝试加派一辆。保持停靠点和垃圾区、出货区可用。
6. 看菜单底部的「垃圾积压」「出货积压」和「最近调度」。积压统计覆盖停靠点服务的区域。加载后暂时显示「待统计」时，让游戏时间推进。「最近调度」可看到请求入队、发车、等待间隔、入口被占用、达到上限或未达门槛等结果。
7. 在设备菜单启用「均衡取货」。两类都有积压时，加派车交替专收垃圾或出口货物。只有一类积压时，车辆按通常规则取货。
8. 同一座监狱的各台共用设置。用「保存监狱」保存自动调度、均衡取货、货车上限、积压门槛和首选方案的车长，再次载入时会读回。排队等待发出的手动请求在重新载入时清空，需要时重新下单。
9. 升级后可保留旧档内已建好的原生调度台。没有调度记录的监狱从原默认设置开始，选定设置后保存一次即可。

选择 8、12 或 16 格货车
• 首选方案在管理器启用后，选中已建成的调度台，点击「车长」在标准 8 格、中型 12 格、加长 16 格间循环。新加派的车辆使用所选车型。车长随监狱保存，重载后仍用于新派车辆。正常送货车保持原版 8 格。
• 备选方案在管理器设置。退出游戏，在「出货调度 → 供给货车容量」选「备选方案」，再选「游戏默认（原版 8 格）」「固定容量（12 格）」或「固定容量（16 格）」。固定容量也用于正常送货车。车身沿用原版，车上画面只显示前 8 个货位，可用车辆提示核对货量。
• 切换方案前，关闭自动调度，停止添加请求，等队列处理完并让现有车辆离场，再保存退出。要在同一存档里关闭调度台补丁，请先拆除全部调度台并存档。

逻辑桥信号传播优化
• 默认关闭。频繁向大片连线传播时适合常驻，保留原版信号值与传播顺序。低负载收益尚无实测，建议保持关闭。
• 同一大型电路存档的两轮原版 10 倍速对照中，实际模拟推进提高 27.45%–34.81%，FPS 提高 38.32%–46.93%。p95 帧时间缩短 7.52–9.15 ms，p99 缩短 8.74–9.53 ms。

施工、课程与恢复
• 「砍树后不留树桩」保留工人砍伐和木材产出，砍完时不再生成新树桩。
• 「自动替换已安装的旧门」支持单格和双格门。选另一种门后单击旧门占用格，或选墙壁工具点按或拖过旧门。旧门在新门或墙体完工后打包。要封住整个双格门洞，用墙工具拖过两格。新门的相邻占用格仍须可施工。
• 开启「建门和墙前自动清理树木」后，可将门或墙安排在有树木或树桩的格子。无障碍墙格可先施工，其余墙格清理后逐格进队列。门会等到整个占地清理完。同种墙重复规划只提交新增格。关闭施工补丁前先完成或取消相关任务。
• 「修复改造计划进度保存」在刷新名单时采用课程额定人数，适用于三振出局计划（Second Chances）和鲜花疗法（Going Green）。应用后在游戏中照常开课，可继续积累存档中已有的进度。曾手动覆盖 data/reform_programs_dlc.txt 的玩家可备份并移出覆盖文件以使用原版器材要求。
• 「员工死亡士气惩罚逐渐消退」每过 1,440 游戏分钟减轻 1 点，沿用原版死亡统计和无事故奖励。识别到 Tyr 的对应选项时本项会变灰。若要改用本补丁，先退出游戏并恢复应用前的 Tyr 文件，在 Tyr 关闭 Staff death morale penalty fades，再回到本管理器应用。
• 需要停用所有补丁时，完全退出游戏后打开管理器点「恢复原文件」。完成后可退订。每次 Steam 校验或更新游戏文件后，都可以重新打开管理器核对状态。

English · Prison Quality of Life 1.6.17
For Windows Steam x64 build 10630057, stock and supported Tyr 1.5.0 profiles. Apply your choices in Prison QoL.exe, then launch through Steam.
This release mainly adds ongoing cheat rules saved with each prison, restored on reload, saved cancellations and old-save fallback. Existing cheats, farming, dispatch and installation controls remain.

Download, install or upgrade
1. Get the manager either way.
   • Steam Workshop. Subscribe, start the game, wait for the mod to download, then save and quit. Paste this path into the File Explorer address bar.
     %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
   • GitHub. Download Prison-QoL-1.6.17-Windows-x64.zip from Assets at https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.17 and extract the entire archive. Use this option if the Workshop folder is missing.
2. Save and fully exit the game, then open Prison QoL.exe from the corresponding folder.
3. Use the language switch in the top right to choose Simplified Chinese or English. Open Setup guide for installation steps or Details beside an option for requirements and in-game settings.
4. Verify the folder and version. Click 自动检测 (Auto-detect) to scan again or 选择目录… (Choose folder) to select the folder containing Prison Architect64.exe. In Steam Library, right-click Prison Architect and choose Manage → Browse local files to locate it.
5. Use the left navigation for General, Dispatch, Crops, Performance, Bug fixes, and Cheats. Select all checks compatible options across categories and keeps the capacity mode and picker shortcut. Performance options start off. Review your choices and click Apply, then launch through Steam.
6. On first use, Outbound Dispatch, Outbound Dispatch Console and Balanced pickups are checked, and the capacity mode is Preferred. Existing dispatch settings keep the previously applied Balanced Pickup choice. After restoring the game executable or applying only other features, Balanced pickups remains preselected within the disabled group. Turn on Outbound Dispatch to apply it.
7. Keep Prison QoL Backup in the game folder when upgrading. Open the newer manager, review the imported options, and click Apply. On first application the manager saves the original or Tyr executable to that folder. To restore it, close the game and choose 恢复原文件 (Restore original).

Building controls
• Clear trees before building. Drag a wall through trees or stumps. Clear cells enter the build queue first, and blocked cells join as workers clear them. Doors wait for their entire footprint to clear. Overlapping walls of the same material only add new tiles. Unsettled plans from older saves also omit skipped duplicate tiles when charged.
• Map object picker. Point to a placed object, door, wall, fence, or floor, then press Middle Mouse or the shortcut you chose in the manager. The game opens Objects, Walls & Doors, Flooring or Utilities, scrolls the entry into view and highlights it. The usual research and content rules apply. A buildable object takes precedence when it overlaps a floor.
• Menu filters after picking. The picker adjusts any object-type or content-pack filter that hides the selected item. It clears the search only when the item remains hidden. Custom shortcuts still type normally in a search field.
• Pinyin search. After applying the option, use the existing search box in Objects, Rooms, Walls & Doors, Flooring or Quick Builds. Search by displayed name, toneless Pinyin, or initials. Try guidian or gd for 跪垫 (Prayer Mat), or jiaoshi or js for 教室 (Classroom). Matching ignores case, and v can stand for ü. A set of initials can match more than one entry. The game's category and content rules still apply.
• Right-click to deselect build item. Apply the option, select a build item, or pick it from the map, then right-click the map. Any stock job cancellation triggered by that click runs first. The preview and highlight clear while the build menu, tab and search stay open. This covers walls, doors, flooring and ordinary utilities. Right-button dragging, moving objects, and utility connection tools retain their stock controls.

In-game cheat needs and numeric fields
• Staff and prisoner needs each have one page-wide Keep satisfied switch and shared hours field. Apply satisfies checked needs once by default. Enable Keep satisfied and enter 1–720 game hours for the checked needs in that submission. Browse needs in three columns; arrows move one column at a time and keep the last group in view. Select all and Clear edit draft targets only.
• Construction, dismantling, installation, income, growth and yield numeric columns retain independent values and drafts.

Crop management and Farming Policy
1. Close the game, open the manager and turn on Crop Management under Quality of life. Choose the options you want, click Apply and launch from Steam. Turning off Crop Management disables all nine options and keeps your choices.
2. Sprinkler sowing and seed orders also enables automatic replanting. Turn on Continuous Planting under Reports → Policy → Farming Policy. Build sheds in your growing areas and connect the sprinkler to water. Sprinklers replant recorded species in range, taking one matching seed per tile from the shed in that tile's own growing area. One sprinkler can serve tiles in different areas. Plant manually to establish a species on an unrecorded plot.
3. Auto-buy seeds. On the same page, choose 1–100 seeds per species per order. The far-left position disables orders. Choose 30 in-game minutes or 1–24 hours under Seed purchase frequency. The default is 2 hours. Sheds buy varieties used by nearby crops, pending replant records, and planting jobs in their own growing area.
4. Sprinkler fertilization and automatic fertilizer restocking. Select compost or high-quality fertilizer under Continuous Fertilizer, then set the quantity and interval. Each application takes one bag from the target area's shed. If an area runs out of the selected fertilizer, the sprinkler still waters it and fertilizes any other covered area with stock. Automatic purchases go straight into the ordering shed. Orders are limited by spare capacity for that type, open slots, and funds. The game charges after storing the supplies. Custom shed capacity expands five slots to six, enough for four seed types and both fertilizers. Limits are per type. Fertilizer, fruit seeds, and crop seeds default to 2,000, 200, and 500 respectively, and each accepts 1–5,000.
5. Prioritize farm automation gives ready sprinklers, harvesters and gatherers the first chance to handle targets in range. A sprinkler may complete an unassigned sowing or fertilizing job whose crate is sitting idle, including a crate bound at another shed. The sprinkler takes supplies from the target area's shed. Jobs with assigned staff, work in progress, player priority, or a whole-crate move continue as usual. Staff can fill in when a device cannot finish. Farm automation interval offers stock timing, 30 in-game minutes, and 1–24 hours under Farming Policy.
6. The prison save keeps pending replanting records for fields, allotments, flower gardens and orchards. Field and allotment crops can be replanted after harvest. Crop-specific search protection keeps searches and confiscation active. The optional auto-gatherer expansion adds box slots using the original capacity per box.
7. Post-harvest sprinkler pass. Use the existing Sprinkler sowing and seed orders option with Continuous Planting. Once an automatic scythe or mobile harvester finishes and the old crop has been cleared, a watered sprinkler replants and waters the harvested tile in range. Each tile uses one matching seed from a shed in the same area. Enable sprinkler auto-fertilization to use one bag of the fertilizer selected in Farming Policy when it is in stock. Regular schedules continue as before. Reloading during a harvest leaves that cut on the usual replanting path.
8. Staff reserves. In Farming Policy, Automatic fertilizer restocking enables Manual fertilizer reserve, and Sprinkler sowing and seed orders enables Seed reserve per type. The range is 0–100 per type and shed. Defaults are 100 bags of each fertilizer and 10 seeds of each variety. Use a shed's options to cycle through its policy setting or 0, 10, 25, 50, and 100. Each staff job withdraws one unit. Issued and returning supplies count toward restocking. With expanded shed capacity enabled, hover over a shed to see stock for devices, staff, and outstanding withdrawals. Settings and withdrawals are saved.

Gang categories, staff, and performance fixes
• Enable Prisoner gang categories in the manager. After unlocking Deployment, select a gang icon or All Gangs to assign sectors. Housing and canteen allocation use the usual rules and access checks. Emergency commands, scheduled searches and program filters can also target gangs.
• Staff overview adds an available/total count for other staff beside guards and prisoners. Hover for the breakdown by role, including staff needing rest, resting and available.
• Fix sustained FPS loss after bulk cloning is on by default. Save writing and reform instructor lookup are separate opt-in performance options. The source repository includes the tested workloads and measurements.

Use the console, automatic dispatch and balanced pickup
1. When moving from the standalone legacy mods, use Save Prison to make a backup. For a console from the old mod, turn off Auto and Balanced Pickup, stop manual requests, wait for extra trucks to leave, then dismantle old consoles and save the copy you will migrate. In Extras > Mods, disable the legacy 12-slot, 16-slot and Outbound Logistics - Dispatch items, then exit completely. After applying this patch, launch through Steam and retire Start Balanced Logistics.cmd. If a missing-mod warning appears, check that it names the old mods you disabled. Once the migrated save works, you can unsubscribe from the legacy items.
2. Check 出货调度 (Outbound Dispatch) and 出货调度台 (console), plus 均衡取货 (Balanced Pickup) if desired. Apply and launch through Steam.
3. Find Outbound Dispatch Console in Objects or in Deliveries, Garbage and Exports recommendations. It costs 200 and fits on one buildable tile indoors or outdoors, inside or outside the zones. Select it when built.
4. Click Request 1 truck or Request 2 trucks. Up to five requests can wait, with at least five in-game minutes between extra trucks. Set Limit from one to five trucks. Existing supply trucks count toward the limit. Dispatch waits if the road entrance is occupied.
5. Click Auto to cycle Off, 15, 30 or 60 game minutes. Use Backlog to set 4, 8 or 16 stacks (default 8). Each check can send one extra truck when the threshold is met. Keep the road stops and the Garbage and Exports zones accessible.
6. Waste and Exports show counts for zones linked to road stops. Let game time advance while they read “counting.” Last shows the latest attempt or request.
7. Turn on Balanced Pickup in the console. Extra trucks alternate garbage-only and exports-only pickups when both have a backlog. With one category backed up, usual rules apply.
8. Consoles in the same prison share settings. Use Save Prison to store Auto, Balanced Pickup, Limit, Backlog and the Preferred truck length. Reopening the save restores them. Pending manual requests clear on reload. Request more trucks when needed.
9. Keep the built-in console when updating an older prison. An older save without stored settings starts with the original defaults. Set the options and save once to keep them in that prison file.

Choose 8, 12 or 16 slots
• Preferred (首选方案) adds the in-game Truck length control. Choose 8, 12 or 16 slots for newly dispatched trucks. The saved choice applies to new dispatches after reload. Ordinary supply deliveries keep the stock 8 slots.
• Fallback (备选方案) sets a fixed capacity of 8, 12 or 16 in the manager for normal supply trucks and extra dispatches. Trucks keep the stock body. The first eight slots are drawn, and the truck tooltip shows its complete load.
• To change modes, turn off Auto, stop requesting trucks and wait for queued or active trucks to finish and leave. Save and exit before changing modes. Before disabling the console patch for an existing prison, dismantle its consoles and save.

Logic bridge signal propagation optimization
• Off by default. Useful for regular play with large circuits that broadcast frequently. Preserves the original signal values and propagation order. Gains at low load are unmeasured, so leave it off in light circuits.
• In two stock 10× runs on the same large-circuit save, simulation advanced 27.45%–34.81% faster and FPS rose 38.32%–46.93%. p95 frame time fell by 7.52–9.15 ms and p99 by 8.74–9.53 ms.

Construction, programs and restore
• No new stumps keeps ordinary tree removal and log production. Workers leave no new stump after felling a tree.
• Replace installed doors supports one- and two-tile doors. Select a different door and click a tile occupied by the old door, or click or drag with the wall tool. The old door is boxed after its replacement is built. Drag a wall across both tiles to close a two-tile doorway. Other tiles occupied by the new door must still be buildable.
• Clear trees before building lets clear wall tiles start first and queues blocked tiles as workers remove their trees or stumps. Doors wait for their entire footprint to be clear. Redrawing a wall with the same material only submits new tiles. Finish or cancel affected jobs before disabling construction patches.
• Retain reform program progress uses the normal roster capacity for Three Strikes Program (Second Chances) and Flower Therapy (Going Green). Schedule classes as usual. Students can build on progress still in the save. If you manually installed a loose data/reform_programs_dlc.txt override, back up and move that override out of the game folder to return to stock equipment requirements.
• Fading staff death morale penalty removes one point per 1,440 game minutes and preserves stock death statistics and incident-free rewards. To switch from Tyr's equivalent, close the game, restore the previous Tyr executable, turn off Staff death morale penalty fades in Tyr, then apply this option here.
• To remove all patches, close the game and click 恢复原文件 (Restore original file) before unsubscribing. Recheck the manager after Steam validates or updates the game files.

Steam 创意工坊 / Steam Workshop
https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843

项目源码 / Project source
https://github.com/Zack176CN/prison-quality-of-life

兼容性签名来源 / Compatibility signature source
Tyr, Prison Architect Community Patch v1.5.0.
https://github.com/Tyr077/tyrs-prison-architect-community-patch/tree/v1.5.0

MIT License

Copyright (c) 2026 Tyr

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

拼音数据 / Pinyin data
Unicode 17.0.0 Unihan
https://www.unicode.org/Public/17.0.0/ucd/Unihan.zip

UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder.


## 1.6.17：自动保存已启用的作弊功能

沿用游戏的手动保存和自动保存时机，本版自动把已经应用的持续作弊规则写入当前 `.prison`：资金模式与原数额、独立倍率、逐类开关、人物与电力对象目标、限时需求及农业区域均随这所监狱恢复。正常保存后退出，再加载即可继续；不必先打开作弊面板。切换监狱或新建监狱会清除上一所的规则。人物、门禁、电池、变压器与无线连接按对象身份恢复；已拆除、缺失或类型不符的电力目标在加载就绪后剔除，不占用规则名额。

限时满足按存档中的游戏时间计算到期，不因重载重新计时。取消已应用／取消所选只移除所选字段、范围或需求，其他规则保留；保存后取消结果也会保存。选数值、勾选、全选、清空和地图预览只是草稿，仍需点「应用」。草稿及编辑选区不作为已启用规则恢复；要修改某对象规则时重新选择对象。

加款、扣款、一次设置余额／电池电量、补仓、收获和人物编辑只执行一次，重载不重放；已经发生的结果仍按正常游戏存档保存。没有新规则记录的旧档从关闭／原版倍率开始，已有研发前置豁免记录继续兼容。更新需退出游戏、保留 `Prison QoL Backup`，在新版管理器复核选项并点击「应用」；这是可恢复的游戏补丁版。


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


## 1.6.17: Automatically save enabled cheats

The game’s normal manual saves and autosaves now automatically include applied ongoing cheats in the current `.prison`: balance mode and exact target, independent multipliers, category switches, actor and electrical-object targets, timed needs and agricultural regions. Save normally, quit and reload to continue; opening the cheat panel first is unnecessary. Switching or creating prisons clears the previous prison’s rules. Actor, door, battery, transformer and wireless rules use object identity. Removed, missing or wrong-type power targets are discarded after loading is ready and no longer occupy rule slots.

Timed satisfaction expires against saved in-game time instead of restarting its duration on reload. Cancel applied / Cancel selected removes only the indicated fields, scope or needs; unrelated rules remain. Save again to retain a cancellation. Numeric edits, checkboxes, Select all, Clear and map previews are drafts until Apply. Drafts and editor selections are not restored as enabled rules; pick an object again to edit its rule.

Deposits, withdrawals, one-time balance or battery settings, refills, harvests and prisoner edits execute once and are not replayed on reload. Their completed results are saved through normal game data. Older prisons without rule records begin with cheats off and stock multipliers; existing research-waiver records remain compatible. To upgrade, quit the game, keep `Prison QoL Backup`, review the options in the new manager and click Apply. This remains a reversible game-executable patch.


## Complete manager option and sub-option index

This lists the current visible manager pages, toggles and subordinate settings. Close the game before changing them and click Apply; Details explains requirements. Manager choices control the game installation, while ongoing cheat rules belong to each prison. Farming Policy, console and shed settings remain in-game controls saved with the prison.

| Manager location and option | Effect, subordinate controls and in-game entry |
| --- | --- |
| General → Remove tree stumps | Use normal tree dismantling; wood remains, new stumps do not. |
| General → Replace installed doors | Click an old door with a new one/two-tile door, or click/drag a wall; box the old door after completion. |
| General → Clear trees before building | Clear wall cells incrementally and entire door footprints; finish or cancel related construction before disabling. |
| General → Pick map object | Point at a map target and press Middle Mouse, or I/J/K/L/M/N/U/V/Y; opens and locates the matching build entry. |
| General → Pinyin search | Use Chinese, toneless Pinyin or initials in native build-menu search. |
| General → Right-click deselect | A map right-click processes native cancellation, then clears the build preview while retaining menus and filters. |
| General → Staff overview | Off initially; top HUD shows other staff standby/total, with role status on hover. |
| General → Gang deployment categories | Off initially; gang scopes appear in Deployment, Custom Sector, emergency commands, scheduled searches and Program Scheduler. |
| Dispatch → Outbound Dispatch group | Controls this group and retains subordinate choices; Apply with the game closed. |
| Dispatch → Outbound Dispatch Console | Build for 200 in Objects; queue 1/2 trucks, five queued, five-minute separation, limit 1–5; automatic off/15/30/60 minutes, backlog 4/8/16 stacks. |
| Dispatch → Balanced pickups | Enable on the console; extra trucks alternate waste and exports while both are backed up. |
| Dispatch → Supply truck capacity: Preferred / Fallback | Preferred selects 8/12/16 slots on the console for new dispatched trucks. Fallback selects stock 8 or fixed 12/16 in the manager for all supply trucks. Drain requests and let trucks leave before switching. |
| Crops → Crop Management group | Controls nine farming options while retaining their choices and capacities. |
| Crops → Automatic replanting | Enable Continuous Planting in Farming Policy; records species and replants when plot and stock conditions permit. |
| Crops → Plant search protection | Four independent subcategories: field crops, allotment crops, flowers and fruit trees; searches and confiscation continue. |
| Crops → Sprinkler automatic fertilizing | Choose compost/premium fertilizer in Farming Policy; one matching bag per successful tile from its area’s shed, with watering retained when stock is absent. |
| Crops → Custom shed capacities | Three independent 1–5000 limits, default fertilizer/fruit seeds/crop seeds 2000/200/500; six shared box slots. |
| Crops → Automatic fertilizer purchases | Set quantity/frequency in Farming Policy; successful shed intake charges cash subject to capacity, box slots and funds; includes manual fertilizer reserve. |
| Crops → Farm equipment interval | In Farming Policy choose native, 30 game minutes or 1–24 game hours; saved with the prison. |
| Crops → Sprinkler sowing and seed purchases | Requires replanting; policy sets off or 1–100 seeds per type/shed and 30-minute/1–24-hour frequency; uses one matching-area seed per tile, with post-harvest watering and manual per-type seed reserve. |
| Crops → Prioritize farm automation | Eligible machines act first when they can finish on time; staff cover unavailable water, stock or coverage without taking over claimed work. |
| Crops → Expand collector box slots | Basic/advanced collectors share the multiplier; current release offers 2×/3×/4×, or 10/15/20 box slots, without changing each box’s capacity. |
| Performance → Logic bridge propagation | Off initially; reduces repeated lookups during broad circuit propagation, preserving native signal-write order. |
| Performance → Autosave text writing | Off initially; batches save-format padding writes and retains the native autosave interval. |
| Performance → Reform instructor lookup | Off initially; filters unrelated objects early while retaining native instructor selection order. |
| Bug fixes → Fix FPS loss after bulk cloning | On initially; releases temporary OpenGL buffers after construction-marker drawing. |
| Bug fixes → Retain reform program progress | Retains Second Chances and Going Green course progress; schedule courses normally. |
| Bug fixes → Gradual staff-death morale recovery | Reduces the penalty by one per 1440 game minutes; unavailable when Tyr already enables its counterpart. |
| Cheats → Enable in-game cheat tools | Off initially; Apply, then open the map Cheats launcher for the directory and subordinate controls below. |

## All 106 searchable in-game catalog records

These are 106 searchable records across 15 categories, not 106 unrelated systems. The normal list groups related fields into 89 entries; search still reaches each named detail. Normally use Apply to commit values, scope and checkboxes; a Finance deposit/withdraw preset button immediately submits one transaction. Multipliers are whole numbers 1–10, batteries use 0–100%, and power allocations use kW. Sub-options and entry points follow the actual panel.

| # | Category → searchable catalog name | Effect and controls |
| --- | --- | --- |
| 1 | Construction → Finish selected construction | Select a point, area or whole map, review the preview and Apply to finish eligible construction once. |
| 2 | Construction → Free construction | Enable to waive costs for new construction orders; cancel to restore charges for later orders. |
| 3 | Construction → Construction speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 4 | Construction → Dismantling speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 5 | Construction → Installation speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 6 | Construction → Repair facilities | Select the scope and Apply to repair eligible facilities once. |
| 7 | Construction → Protect Walls | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 8 | Construction → Protect Doors | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 9 | Construction → Protect Furniture | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 10 | Construction → Protect Equipment | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 11 | Construction → Remove room size limits | Enable to waive minimum room size; other room requirements still apply. |
| 12 | Map → Expand map | Choose Up, Down, Left or Right and Apply to expand by one native land parcel. |
| 13 | Map → Reveal whole map | Enable whole-map visibility; cancel to restore normal visibility checks. |
| 14 | Finance → Deposit funds | Enter an amount or click a 10k/20k/50k/100k preset for one native-ledger deposit. |
| 15 | Finance → Withdraw funds | Enter an amount or click a preset for one withdrawal; release a balance lock first. |
| 16 | Finance → Set balance | Enter a target balance and Apply once; loading does not repeat the operation. |
| 17 | Finance → Lock balance | Lock the exact current balance, including zero, fractions or debt; cancel to allow normal changes. |
| 18 | Finance → Minimum balance | Apply a balance floor; raise a lower balance to it. This is mutually exclusive with balance lock. |
| 19 | Finance → Daily grant multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 20 | Finance → Intake income multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 21 | Finance → Export income multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 22 | Power → Transformer limit | Choose transformer scope and select stock 5000, a custom ceiling or unlimited throughput, then Apply. |
| 23 | Power → Transformer output multiplier | Select transformer scope and Apply a 1–10 output multiplier. |
| 24 | Power → Transformer minimum output | Select transformer scope and Apply; minimum power and zero-input sustain are independent settings. |
| 25 | Power → Sustain zero-input output | Select transformer scope and Apply; minimum power and zero-input sustain are independent settings. |
| 26 | Power → Wireless transfer | Pick sending and receiving transformers, enter a kW allocation and Apply a directed link; cycles are rejected. |
| 27 | Power → Generator output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 28 | Power → Solar output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 29 | Power → Wind output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 30 | Power → Hybrid output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 31 | Power → Backup output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 32 | Power → Maximum solar output | Enable the always-maximum condition override independently for this renewable source. |
| 33 | Power → Maximum wind output | Enable the always-maximum condition override independently for this renewable source. |
| 34 | Power → Capacitor multiplier | Apply a 1–10 multiplier to regular and large capacitor contributions. |
| 35 | Power → Battery capacity multiplier | Apply a 1–10 capacity multiplier with matching charge, discharge and sale-unit conversion. |
| 36 | Power → Set battery charge once | Select battery scope and Apply 0–100% charge once; loading does not charge again. |
| 37 | Power → Lock battery charge | Select battery scope and Apply a continuing 0–100% charge lock. |
| 38 | Power → Minimum battery charge | Select battery scope and Apply a continuing 0–100% minimum charge. |
| 39 | Power → Power demand multiplier | Choose a device, area or whole map and Apply a 1–10 demand multiplier; scoped rules remain independent. |
| 40 | Power → Ignore power overload | Enable to bypass eligible stations’ overload shutdown condition. |
| 41 | Power → Link power networks | Enable combined supply from physically connected standard stations; use Wireless transfer for remote links. |
| 42 | Finance → Electricity sale multiplier | Apply an independent 1–10 multiplier to the price of electricity actually sold. |
| 43 | Power → Unlimited power | Enable this independent utility override to run eligible equipment without its normal supply. |
| 44 | Water → Unlimited water | Enable this independent utility override to run eligible equipment without its normal supply. |
| 45 | Farming → Refill shed seeds | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 46 | Farming → Refill shed compost | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 47 | Farming → Refill shed fertilizer | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 48 | Farming → Run sprinkler | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 49 | Farming → Run scythe | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 50 | Farming → Run harvester | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 51 | Farming → Run collector | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 52 | Farming → Mature crops | Choose a crop scope, review the preview and Apply a one-time advance to maturity. |
| 53 | Farming → Prevent plant wilting | Select an area and Apply protection against water-deprivation wilting; normal growth and harvest continue. |
| 54 | Farming → Crops growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 55 | Farming → Fruit trees growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 56 | Farming → Other trees growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 57 | Farming → Fields yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 58 | Farming → Allotments yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 59 | Farming → Orchards yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 60 | Farming → Keep fertilizer effect | Select compost or premium fertilizer effect and a point, area or whole map; later overlapping rules take precedence. |
| 61 | Logistics → Obtain item | Search for an item, enter its quantity and Apply once to place the items in a Deliveries zone. |
| 62 | Logistics → Clear garbage zone | Preview a scope to remove eligible unclaimed cargo in the matching zone; exported goods use native proceeds. |
| 63 | Logistics → Clear exports zone | Preview a scope to remove eligible unclaimed cargo in the matching zone; exported goods use native proceeds. |
| 64 | Supplies → Unlimited Seeds | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 65 | Supplies → Unlimited Compost | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 66 | Supplies → Unlimited Fertilizer | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 67 | Supplies → Unlimited Food | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 68 | Supplies → Unlimited Building materials | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 69 | People → Spawn staff | Search for a staff role, enter the count, choose placement and Apply to spawn staff at no cost. |
| 70 | People → Receive prisoners | Select intake category and count, then Apply through the native arrival-registration path. |
| 71 | People → Satisfy staff needs | Select staff and needs. Keep satisfied is off by default for one-time satisfaction; enable it for 1–720 game hours. Cancel selected removes only checked need rules. |
| 72 | People → Satisfy prisoner needs | Select prisoners and needs. Keep satisfied is off by default; enable it for 1–720 game hours. Cancel selected preserves staff and other needs. |
| 73 | People → Freeze staff needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 74 | People → Freeze prisoner needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 75 | People → Protect Staff | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 76 | People → Protect Prisoners | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 77 | People → Protect Selected person | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 78 | People → Workers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 79 | People → Farmers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 80 | People → Guards movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 81 | People → Prisoners movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 82 | People → Total sentence | Select a prisoner and edit total or served sentence; submit together with other edited prisoner fields. |
| 83 | People → Time served | Select a prisoner and edit total or served sentence; submit together with other edited prisoner fields. |
| 84 | People → Security category | Select a prisoner, choose security category and Apply, optionally with other edited prisoner fields. |
| 85 | People → Edit prisoner traits | Select a prisoner, choose traits and add/remove operations, then Apply the edits. |
| 86 | People → Edit gang and rank | Select a prisoner, choose gang membership and rank, then Apply. |
| 87 | People → Release prisoner | Select a prisoner and use the normal release process rather than deleting the actor. |
| 88 | Research → Complete queued research | Complete currently queued research once. |
| 89 | Research → Unlock all research | Enable the ongoing research-prerequisite waiver; cancel separately. This is distinct from completing all research. |
| 90 | Research → Unlock and complete all research | Unlock and complete all research once. |
| 91 | Reform → Settle course normally | Select a running course and Apply once; this does not establish an ongoing guaranteed-pass rule. |
| 92 | Reform → Pass course attendees | Select the current course and pass eligible attendees once. |
| 93 | Reform → Always pass selected course | Search and select a course type, then Apply; eligible attendees pass at normal graduation. |
| 94 | Security → Highlight contraband | Enable map highlights for contraband locations; this does not search or confiscate items. |
| 95 | Security → Control doors | Choose point, area or whole map and preview lock-open, lock-closed or restore; cancel restores eligible doors in the selected scope. |
| 96 | Security → Block contraband from rooms | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 97 | Security → Block contraband from visits | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 98 | Security → Block contraband from throws | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 99 | Security → Guaranteed search discovery | Enable guaranteed discovery when a guard actually searches a target. |
| 100 | Security → Lock prison danger | Choose minimum, maximum or a custom 0–100 danger value and Apply the lock; cancel restores the prior danger value. |
| 101 | Security → Prevent escape tunnels | Enable to block new tunnelling and extension while retaining existing tunnels. |
| 102 | Time → Jump to time | Enter a time of day or choose the next regime activity, then Apply a one-time forward jump. |
| 103 | Weather → Set weather | Choose weather and Apply once. |
| 104 | Weather → Hold current weather | Enable to stop automatic weather changes; cancel to resume native changes. |
| 105 | Events → Pause random events | Enable to pause random event starts; events already running continue. |
| 106 | Events → Trigger selected event | Search for an event and Apply one trigger, subject to its event conditions. |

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


## Panel controls and subordinate choices

- **Launcher and layout**: click Cheats at the bottom of the map to open/close; drag to save its position, or reset it at the bottom of the list. Compact mode has two columns; large/small window icons switch to/from three columns, with automatic compact fallback on narrow windows. Category arrows, pages and English/Chinese/Pinyin search reach the same catalog. Enabled cheats has its own expandable pages.
- **Values and submission**: independent multiplier drafts accept whole numbers 1–10; batteries use 0–100%, power uses kW, with units outside inputs. Select all/Clear edit drafts; checked fields select what this submission applies or cancels. Point/Area returns to panel preview, Whole map previews immediately, and Esc retains the previous scope. Review again if targets or capacity change.
- **Funds**: each bottom +10,000/−10,000 click makes one native transaction. Deposit and withdraw pages each offer 10,000/20,000/50,000/100,000 presets plus custom amounts; a preset click submits immediately. Cancel a balance lock before deposits/withdrawals; changes under a minimum must still respect its floor.
- **Need checklists**: staff choices are Bladder, Bowels, Food, Safety, Recreation, Comfort, Environment, Rest, Warmth; prisoner choices are Bladder, Bowels, Sleep, Food, Safety, Hygiene, Exercise, Family, Recreation, Comfort, Environment, Warmth, Privacy, Freedom, Clothing, Drugs, Alcohol, Spirituality, Literacy, Luxuries. Satisfaction pages each have one Keep satisfied switch and shared 1–720 game-hour input, defaulting to one-time action. Freeze has no duration. Three-column paging, Select all/Clear and Cancel selected operate on the current group and checked needs in the selected people.
- **Protection and prisoner edits**: staff, prisoners or a selected person can use immunity, survival or both. Survival permits injury. Security categories are Minimum Security, Medium Security, Maximum Security, Supermax, Death Row, Criminally Insane, Protective Custody. After selecting a prisoner, submit edited total/served sentence, security, trait add/remove, gang and rank fields together. People, courses, events and items list the current game’s available choices, with Chinese Pinyin/initial search.
- **Doors**: Hold open, Hold closed, Open once, Close once. Restore/cancel ongoing overrides restores eligible prior door modes. One-time open/close creates no continuing rule.
- **Weather and time**: weather choices are Hold current weather, Clear, Rain, Snow, Overcast, Heatwave, Torrential Rain, Deep Freeze, Lightning Storm, Extreme Heatwave; time choices are Specific time, Next meal, Next sleep, Next free time, using 24-hour HHMM for a specific time. Set weather can act once; Hold stops subsequent automatic changes.
- **Power and farming**: transformer ceilings offer stock 5000, custom or unlimited. Minimum power and zero-input sustain are applied separately. Wireless uses sender → receiver and allocation. Battery set-once, lock and minimum modes are distinct. Fertilizer effect offers compost/premium with ordered area precedence; unlimited supplies require matching stock first.
- **Appearance**: the gear sets font size and six-digit RGB hex background, text and selection colors. Preview then Apply; Defaults then Apply restores them. Appearance and launcher position belong to the player profile; ongoing rules belong to the prison save.
