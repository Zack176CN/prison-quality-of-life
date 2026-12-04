namespace PrisonQoL
{
    internal static class FeatureHelp
    {
        internal const string Install = "install";
        internal const string SelectAll = "selectAll";
        internal const string Restore = "restore";
        internal const string DispatchGroup = "dispatchGroup";
        internal const string CropManagementGroup = "cropManagementGroup";
        internal const string TruckCapacity = "truckCapacity";
        internal const string TruckCapacityPreferred = "truckCapacityPreferred";
        internal const string TruckCapacityFallback = "truckCapacityFallback";
        internal const string MapObjectPickerShortcut = "mapObjectPickerShortcut";
        internal const string GathererMultiplier = "gathererMultiplier";
        internal const string ShedCapacityFertilizer = "shedCapacityFertilizer";
        internal const string ShedCapacityFruitSeeds = "shedCapacityFruitSeeds";
        internal const string ShedCapacityCropSeeds = "shedCapacityCropSeeds";

        private const string Paragraph = "\r\n\r\n";

        internal static string Get(string key, bool english)
        {
            if (PlantOptions.IsGathererMode(key))
                return Get(GathererMultiplier, english);

            switch (key)
            {
                case Install:
                    return english
                        ? "Save and close the game. Open Prison QoL.exe and check the detected installation. Use Auto-detect to scan Steam libraries again, or Choose folder to select the folder that contains Prison Architect64.exe. You can also drag the folder or the executable into the manager." + Paragraph +
                          "Select the features you want, click Apply, and wait for the success message. Start the game as usual from Steam. The manager supports Windows Steam x64 build 10630057 and supported Tyr 1.5.0 configurations. It validates the game executable and keeps its original copy in Prison QoL Backup inside the game folder. Keep that folder when updating."
                        : "保存并退出游戏，打开 Prison QoL.exe，核对检测到的安装目录。可用「自动检测」重新扫描 Steam 库，或用「选择目录」选中含 Prison Architect64.exe 的文件夹。也可以把该目录或游戏程序拖入窗口。" + Paragraph +
                          "勾选所需功能，点击「应用」。看到成功提示后，从 Steam 正常启动。管理器支持 Windows Steam x64 版 10630057 和可识别的 Tyr 1.5.0 配置。每次应用前会校验游戏程序，初次应用前的文件保存在游戏目录的 Prison QoL Backup 中。升级时请保留该目录。";
                case SelectAll:
                    return english
                        ? "Checks all compatible patches, including Cheats, and opens the Outbound Dispatch and Crop Management groups. The current truck capacity mode, gatherer multiplier, and custom settings stay selected. Review the checkboxes before you click Apply."
                        : "勾选当前版本兼容的各项补丁，包括「作弊」，并打开「出货调度」和「作物管理」总开关。货车容量方案、收集器倍数和各项输入值沿用当前选择。核对勾选后再点击「应用」。";
                case PatchCatalog.CheatsPanel:
                    return english
                        ? "Save and quit. Enable this option and click Apply. Load your prison and open Cheats. Use the 15 categories and page arrows, or search English, Chinese or Pinyin. Finance, Power, Map and Farming have their own categories. Enter whole multipliers from 1× to 10×; each numeric column keeps its own value and draft. Battery charge uses percent and power uses kW." + Paragraph +
                          "Staff and prisoner satisfaction pages each have one Keep satisfied switch and one shared hours field. Keep satisfied starts off, so Apply satisfies checked needs once. Turn it on and enter 1–720 game hours for all checked needs in this submission. Browse needs in three columns; arrows move one column at a time and keep the last group in view. Select all and Clear change draft targets only. Staff and prisoner pages remember separate settings." + Paragraph +
                          "Click a point or area to select targets, or use Whole map to preview immediately. Esc keeps the previous scope. Review the preview, then Apply. Select prisoners to edit their sentence, time served, security, traits or gang together. Drag Cheats to move its launcher, or use the gear to save profile font and colors."
                        : "保存退出后，勾选此项并点击「应用」。载入监狱后打开「作弊」，使用 15 个分类和列表翻页，或按中文、英文、拼音搜索。财政、电力、地图与农业各有独立分类。倍率输入 1 至 10 的整数，各数值分栏分别保留数值和草稿；电池电量按百分比填写，功率用 kW。" + Paragraph +
                          "满足员工或囚犯需求时，每页只有一个「持续满足」开关和一组统一小时数。默认关闭持续，应用后只满足本次勾选需求一次；开启持续并填写 1–720 游戏小时，本次所选需求共用该时长。需求按三列浏览，左右按钮每次移动一列，末端保留最后一组内容。全选和清空只改草稿中的目标，员工页与囚犯页分别记住设置。" + Paragraph +
                          "点选或框选只取范围，「全地图」直接预览。按 Esc 可回到原范围，核对预览后点击「应用」。选择囚犯后，可联合提交刑期、已服刑期、安保等级、特质或帮派等已编辑字段。拖动「作弊」按钮可换位，打开齿轮可保存当前玩家的字号与颜色。";
                case Restore:
                    return english
                        ? "Restores the verified game executable saved before the manager was first applied. This may be a stock or supported Tyr executable. If you plan to keep playing the same prison, finish or cancel patched construction, let dispatched trucks leave, and dismantle any QoL dispatch consoles. Then save and close the game before restoring."
                        : "恢复首次应用前保留并校验过的游戏程序，可能是原版或受支持的 Tyr 底本。若要继续使用当前监狱，请完成或取消相关施工、等加派货车离场并拆除补丁调度台。随后保存并退出游戏，再恢复文件。";
                case "removeTreeStumps":
                    return english
                        ? "Use the normal dismantle tool on a tree. Workers complete the job and produce wood as usual. They do not leave a new stump to clear. Use the stock dismantle tool to remove stumps already present in an existing save."
                        : "照常为树木安排拆除。工人砍完后仍会产出木材，该格不会生成需要再拆一次的新树桩。存档里已有的树桩仍可用原版拆除工具处理。";
                case "doubleClickDoorReplacement":
                    return english
                        ? "Select a different one- or two-tile door and click either tile of the old door. To replace it with a wall, click or drag with the wall tool. A one-tile replacement leaves the unused half of a two-tile doorway open. Drag across both tiles to close the whole doorway." + Paragraph +
                          "The game still checks the new footprint. The old door stays in place until the replacement is built, then it is boxed once for normal hauling and reuse. Doors wider than two tiles, including road gates, use the standard workflow. Finish or cancel pending replacements before disabling this option."
                        : "选择另一种单格门或双格门，单击旧门占用的任一格。用墙替换时，可单击或拖过旧门。只建一格墙或换成单格门时，双格门洞的另一格会留空。要封住整个门洞，可拖过两格。" + Paragraph +
                          "新门仍须通过原版占地检查。旧门会保留到新门或墙格完工，再打包一次供工人搬运和重新安装。公路闸门等超过两格的门沿用原版操作。停用前请完成或取消尚未结算的替换。";
                case "clearTreesForConstruction":
                    return english
                        ? "Use the wall tool across trees or stumps, or place a one- or two-tile door over them. Open wall tiles enter the build queue first. Blocked tiles join as workers clear them. Doors wait until their full footprint is clear." + Paragraph +
                          "Redrawing the same wall material submits and charges only new tiles. Unsettled older plans also drop duplicate tile charges at dispatch where the saved quote permits it. Finish or cancel pending clearance work before turning the option off."
                        : "拖墙时可穿过树木和树桩，也可以直接规划单格门或双格门。无障碍墙格先进入施工队列，受阻格随工人清理逐格加入。门在整个占地清理后施工。" + Paragraph +
                          "重画同种墙时，只提交和计价新增格。旧存档中尚未结算的计划也会在派工时扣除跳过的重复格费用，并保留可以核对的库存抵扣。停用前请完成或取消相关施工。";
                case PatchCatalog.MapObjectPicker:
                    return english
                        ? "Point at a placed object, wall, door, or floor and press Middle Mouse or the configured shortcut. The relevant build menu opens even from another menu or when construction is closed. It scrolls to and highlights the item, then sets up placement. An eligible object takes precedence over its floor tile." + Paragraph +
                          "The menu adjusts incompatible filters and clears search only if necessary to reveal the item. Stock research and content requirements still apply. Move to a buildable tile to see the preview, then use the usual rotate and place controls. Middle Mouse keeps its usual game action when there is no eligible target."
                        : "指向已放置的物件、墙、门或地板，按鼠标中键或自定义快捷键。即使当前停在地基、员工等其他栏位，或没有打开建造栏，游戏也会切换到相应建造栏、滚动到条目并高亮选中。物件和地板重叠时优先取样可建造的物件。" + Paragraph +
                          "原有筛选遮住目标时会适当调整，目标仍不可见时才清除搜索词。研究和内容包限制照常生效。移到可施工的格子后，可用原版操作旋转和放置。光标下无可取样目标时，中键沿用原版操作。";
                case MapObjectPickerShortcut:
                    return english
                        ? "Enable Pick Map Object and choose Middle Mouse (default), I, J, K, L, M, N, U, V, or Y. Click Apply with the game closed, then press the key over the map. Letter shortcuts still type normally in a focused search field."
                        : "勾选「地图物件取样」后，可选默认的鼠标中键或 I、J、K、L、M、N、U、V、Y。退出游戏后点击「应用」，进档后在地图上使用。光标在搜索框内时，字母键照常输入文字。";
                case "pinyinSearch":
                    return english
                        ? "Use the existing search box in Objects, Rooms, Walls, Flooring, or Quick Builds. Enter a Chinese name, toneless Pinyin, or initials. For example, guidian or gd finds 跪垫 (Prayer Mat), and xing xing shi or xxs finds 行刑室 (Execution)." + Paragraph +
                          "Matching ignores case. Use v for ü if preferred. Initials can match several entries. Research, DLC, and the current menu filters still determine which entries are available."
                        : "打开物品、房间、墙壁、地板或快速建造，在原版搜索框输入中文、无声调全拼或首字母。例如 guidian 或 gd 可查「跪垫」，xing xing shi 或 xxs 可查「行刑室」。" + Paragraph +
                          "拼音不区分大小写，ü 也可写成 v。首字母可能匹配多个条目。研究、DLC 和当前栏位的筛选条件仍会影响结果。";
                case "rightClickDeselect":
                    return english
                        ? "With a build item selected, right-click once on the map to clear its preview and highlight. The game handles any stock job cancellation for that click first. The build menu, tab, and search stay open." + Paragraph +
                          "This also works for walls, doors, flooring, and ordinary utilities. Right-button dragging, moving objects, and tools for connecting utilities keep their usual controls."
                        : "选中建造物件后，在地图上右键单击即可清除预览和高亮。同一次点击触发的原版工单取消会优先处理。当前建造栏、标签页和搜索条件保留。" + Paragraph +
                          "墙、门、地板和普通公用设施也可以这样取消。右键拖动、搬动物件和公用设施连线沿用原版操作。";
                case PatchCatalog.StaffOverview:
                    return english
                        ? "Find the worker icon between the guard and prisoner counters. Its number shows other employees on standby and the total employed. Hover for overall totals and a breakdown by job role." + Paragraph +
                          "Busy includes current work and assigned duties. The tooltip also shows staff who need a break, are resting, or are on standby. Staff who need a break can still be busy or on standby."
                        : "在顶部警卫和囚犯计数之间找到工人图标。它显示其他员工的待命人数／总人数。悬停可查看所有员工和各岗位的分项信息。" + Paragraph +
                          "忙碌包括处理工单和定点安排。提示还会列出需要休息、休息中和待命的人数。需要休息的员工也可能在忙碌或待命。";
                case PatchCatalog.GangDeploymentCategories:
                    return english
                        ? "Unlock Deployment and use the gang icons beside the stock security categories. Select a gang and click a sector to set access, or right-click the sector to clear the restriction. All Gangs includes the three gangs. Custom Sector can require both a security category and gang membership." + Paragraph +
                          "Normal housing and canteen allocation account for gang restrictions. Compatible cells, space, and access still matter. Freefire, searches, Lockdown, Roll Call, Bangup, scheduled searches, and the Program Scheduler also have gang choices with the same emblems. Patrol continues to use the original tools."
                        : "解锁「部署」后，在原版刑级旁选帮派图标并点击分区，右键点分区可清除帮派限制。「所有帮派」覆盖三个帮派。「自定义区块」同时设置刑级和帮派时，囚犯须符合两组条件。" + Paragraph +
                          "原版牢房复核和自动食堂分配会考虑帮派限制，仍需满足房型、容量及通行条件。自由开火、搜查、防范禁闭、点名、上锁囚禁、定时搜查和改造方案调度器也提供同一套帮派徽记。巡逻页沿用原版工具。";
                case "logicBridgeSignalOptimization":
                    return english
                        ? "Off by default. Most useful as an always-on option in prisons that frequently send Logic Bridge signals through long wires or large circuits. A per-call bitmap can take over after 32 visited tiles. Larger maps beyond 262,144 tiles or calls that cannot use it fall back to the stock lookup. Signal output and write order are preserved." + Paragraph +
                          "Two 10× runs of one large-circuit save measured 27.45–34.81% faster simulation and 38.32–46.93% higher FPS. The p95 and p99 frame times fell by 7.52–9.15 ms and 8.74–9.53 ms. Low-load gains have not been measured."
                        : "默认关闭。逻辑桥经常向长线路或大型电路传播信号时适合常驻。传播访问满 32 格后，本次调用可使用位图。超过 262,144 格的地图及无法使用位图的调用沿用原版查找。信号输出和写入顺序保持原样。" + Paragraph +
                          "同一大型电路档的两轮原版 10 倍速测试中，实际模拟推进提高 27.45%–34.81%，FPS 提高 38.32%–46.93%，p95 和 p99 帧时间分别缩短 7.52–9.15 和 8.74–9.53 毫秒。低负载收益尚无实测。";
                case PatchCatalog.AutosaveTextPadding:
                    return english
                        ? "Off by default. Batches the repeated spacing written by the native save writer. Useful if automatic saves cause a visible pause in a large prison. Save format and autosave timing stay the same." + Paragraph +
                          "In a 214-prisoner isolated save, the frame spanning autosave was about 48–52 ms shorter and text output about 54–57 ms faster. Serialization and thumbnail capture still take time. The measured benefit was confined to saving."
                        : "默认关闭。把原版存档写入器重复输出的空格合并写入。大型监狱自动保存时有明显停顿，可尝试启用。存档格式和自动保存间隔沿用原版。" + Paragraph +
                          "214 人隔离档中，横跨自动保存的整帧缩短约 48–52 毫秒，文本写入缩短约 54–57 毫秒。存档序列化和缩略图仍耗时。实测收益集中在保存瞬间。";
                case PatchCatalog.ReformTeacherScan:
                    return english
                        ? "Off by default. During program scheduling, the game skips unrelated object types earlier and keeps its usual instructor order and eligibility checks. Useful when rescheduling courses causes a spike in large prisons." + Paragraph +
                          "In the isolated large construction test, instructor lookup fell by about 26–28 ms and the worst frame by about 30–35 ms. The median over the sampled 30 frames changed little. This is a rescheduling improvement."
                        : "默认关闭。重排课程时提前跳过类型不符的物件，讲师资格和选择顺序沿用原版。适合课程重排会明显卡顿的大型监狱。" + Paragraph +
                          "大型施工档中，讲师查找少约 26–28 毫秒，重排峰值整帧少约 30–35 毫秒。采样的 30 帧中位数变化很小，实测收益集中在课程重排时。";
                case "reformProgramProgress":
                    return english
                        ? "Once applied, schedule Three Strikes Program (Second Chances) or Flower Therapy (Going Green) as usual. When the game refreshes either roster, it uses the course capacity from the native definition so saved progress can continue. The patch cannot recover progress the game already cleared." + Paragraph +
                          "If you installed an old Workshop workaround, a loose data/reform_programs_dlc.txt can still impose its own equipment requirements. With the game closed, back up and move that file out of data to use the stock definitions again."
                        : "应用后照常开设「三振出局计划」（Second Chances）或「鲜花疗法」（Going Green）。游戏刷新学员名单时使用原版课程额定人数，学员可继续积累存档中已有的进度。游戏已经清空的进度无法找回。" + Paragraph +
                          "若曾手动安装旧工坊修复，游戏目录的 data/reform_programs_dlc.txt 可能还要求额外器材。要沿用原版课程定义，请退出游戏、备份该覆盖文件并将它移出 data。";
                case PatchCatalog.StaffMoraleFeature:
                    return english
                        ? "Reduces an outstanding staff-death morale penalty by one point after each full in-game day. The first day is counted from when an outstanding penalty begins. Stock staff-death statistics, no-incident streaks, and rewards still react to incidents." + Paragraph +
                          "If the manager detects Tyr's equivalent option, restore the previous executable here if needed. Then open Tyr 1.5.0, turn off Staff death morale penalty fades, and apply there. Reopen this manager, select this option, and apply."
                        : "从首次产生尚未消退的员工死亡惩罚起，每过一个完整游戏日减轻 1 点。员工死亡统计、无事故天数和奖励照常响应事件。" + Paragraph +
                          "检测到 Tyr 同类选项时，如已应用本补丁，先在这里恢复应用前文件。打开 Tyr 1.5.0，取消 Staff death morale penalty fades 并应用，再回本管理器勾选此项并应用。";
                case PatchCatalog.ConstructionMarkerBufferCleanup:
                    return english
                        ? "On by default. Releases temporary OpenGL buffers after drawing Clone construction markers. It addresses FPS that keeps falling after repeated large clones. Preview, markers, and construction jobs use the usual gameplay rules." + Paragraph +
                          "At the end of a 13-minute isolated 3× run, displayed FPS was 4.27 without the fix and 26.23 with it. Simulation advanced 9.65 versus 44.76 in-game minutes per real minute. The brief cost of creating many jobs at once is a separate workload."
                        : "默认开启。每次绘制「复制建造」施工标记后，释放用过的 OpenGL 缓冲，修复大量复制后运行越久帧率越低的问题。建造预览、标记和工单仍按原版方式处理。" + Paragraph +
                          "13 分钟隔离 3 倍速长测末段，未修复组显示 4.27 FPS，修复组为 26.23 FPS。每现实分钟推进从 9.65 增至 44.76 游戏分钟。一次性提交大量工单的短时开销是另一项负载。";
                case DispatchGroup:
                    return english
                        ? "Controls the Outbound Dispatch Console, Balanced Pickup, and supply truck capacity. Choose the options below and click Apply. Switching the group off before applying keeps your selections in this window. Before disabling it in a prison you plan to keep, stop extra dispatches, let the trucks leave, and dismantle the console before saving."
                        : "控制下方的出货调度台、均衡取货和供给货车容量。开启后选好子项，再点击「应用」。应用前在同一窗口关闭再打开，会保留当前选择。继续使用当前监狱并停用此组前，请停止加派、等货车离场，拆除调度台后保存。";
                case PatchCatalog.NativeRoadDispatch:
                    return english
                        ? "Disable the old Outbound Logistics - Dispatch mod, apply this option, then search Objects for Outbound Dispatch Console. Build it on a single indoor or outdoor tile for 200. It can be outside the pickup zones." + Paragraph +
                          "Click the built console to queue one or two trucks. The queue holds up to five, with at least five game minutes between departures. Auto can check every 15, 30, or 60 game minutes at a threshold of 4, 8, or 16 stacks. The limit is 1–5 trucks and includes supply trucks already on the map. Check both backlogs and the latest dispatch result in the menu. Save the prison after changing preferences. The pending dispatch queue starts fresh after loading."
                        : "停用旧版 Outbound Logistics - Dispatch 后应用此项。在游戏「物件」栏搜索「出货调度台」，花费 200 建在可施工的一格室内或室外地块，可放在区域外。" + Paragraph +
                          "选中建好的调度台，可手动排队一辆或两辆，最多排队五辆，发车至少相隔五游戏分钟。自动调度可选每 15、30 或 60 游戏分钟检查，积压门槛为 4、8 或 16 堆。货车上限为 1–5 辆，计入已入场供给货车。菜单可查看两区积压和最近调度结果。调整后保存监狱，读档时待发队列重新开始。";
                case "balancedPickups":
                    return english
                        ? "Apply this option in Outbound Dispatch, then turn on Balanced Pickup in the in-game console. When Garbage and Exports both have backlog, extra dispatched trucks alternate between them. When only one is backed up, extra trucks follow normal pickup rules. It also works with the legacy Dispatch console."
                        : "在「出货调度」下勾选并应用，再到游戏内出货调度台开启「均衡取货」。垃圾和出口货物同时积压时，加派货车交替处理两类。仅一类积压时沿用通常的取货规则。也兼容旧版 Dispatch 调度台。";
                case TruckCapacity:
                    return english
                        ? "Choose one mode. Preferred lets the in-game dispatch console select the body and capacity for extra trucks. Fallback sets one fixed capacity across all supply trucks. Before switching modes, stop auto dispatch, let queued and active trucks clear, then save and close the game. Disable legacy 12-slot and 16-slot mods before applying."
                        : "两种容量方案二选一。首选方案在游戏内为加派车选择车身和载量。备选方案给所有供给货车使用同一个固定容量。切换前关闭自动调度、等待待发和在场货车处理完，保存并退出。应用前请停用旧版 12 格和 16 格容量模组。";
                case TruckCapacityPreferred:
                case PatchCatalog.LongTruckFleet:
                    return english
                        ? "This is the initial choice and requires the Outbound Dispatch Console. Build the console, then click Truck Length to cycle through 8, 12, and 16 cargo slots. Subsequent manual and automatic dispatches use the saved choice. Regular delivery trucks keep the standard eight-slot body. The three truck types occupy 8, 10, and 12 road tiles."
                        : "首次使用默认选此方案，管理器会同时勾选出货调度台。建好调度台后，点击「车长」在 8、12、16 个货位之间切换。手动和自动加派的新车使用已保存的选择。常规送货仍用原版 8 格车。三种车型的道路占位长分别为 8、10、12 格。";
                case TruckCapacityFallback:
                    return english
                        ? "With the game closed, choose a fixed capacity of 8, 12, or 16 slots and apply. The game uses it for all supply trucks, including regular deliveries and console dispatches. The body and road footprint stay standard. The first eight cargo positions remain visible, and the truck tooltip shows its full load."
                        : "退出游戏后在下拉框选固定 8、12 或 16 格并应用。常规送货和调度台加派的供给货车都使用这个容量。车身和道路占位沿用原版。车上仍显示前 8 个货位，完整载货量可在提示中查看。";
                case PatchCatalog.TruckCapacity8:
                    return english
                        ? "Uses the standard eight-slot capacity for all supply trucks. Select Preferred instead when you want to set the length of extra dispatch trucks in the game."
                        : "所有供给货车使用原版 8 格容量。若要在游戏内调整加派车的长度，可切换到首选方案。";
                case PatchCatalog.TruckCapacity12:
                    return english
                        ? "Enforces 12 cargo slots for all supply trucks. Uses the standard body and eight visible anchors. Hover over a truck to see its full load."
                        : "所有供给货车固定 12 个货位。沿用原版车身和 8 个可见货位，悬停货车可看完整载货数量。";
                case PatchCatalog.TruckCapacity16:
                    return english
                        ? "Enforces 16 cargo slots for all supply trucks. Uses the standard body and eight visible anchors. Hover over a truck to see its full load."
                        : "所有供给货车固定 16 个货位。沿用原版车身和 8 个可见货位，悬停货车可看完整载货数量。";
                case CropManagementGroup:
                    return english
                        ? "Turns the nine farming options below on or off together. The manager keeps your selections and capacity settings. In the game, open Reports → Policy → Farming Policy for planting, fertilizer, purchase amounts, and equipment intervals. Save the prison after changing its policies."
                        : "统一控制下方九项农务功能，并保留各项勾选和容量设置。进入监狱后，从「报告 → 政策 → 农业政策」调整种植、施肥、购买量和设备间隔。更改政策后请保存监狱。";
                case PlantOptions.AutoReplant:
                    return english
                        ? "Enable Continuous Planting under Reports → Policy → Farming Policy. When a field crop, allotment crop, flower, or fruit tree is lost, its original species and tile are saved for replanting. Ordinary field and allotment harvests also keep a next-planting record. Replanting can resume once the plot, seed, and construction conditions are met." + Paragraph +
                          "Clearing a plot, rezoning it, or planting a different species ends its pending replacement. A plot that lost its species before the patch began recording it needs to be planted manually once."
                        : "在「报告 → 政策 → 农业政策」开启「不间断种植」。农田、菜园、花卉或果树失效时会保存原地块和品种，农田和菜园正常收割也会记录接续种植。补种记录随监狱保存，等地块可用、种子到位后按原版施工流程补种。" + Paragraph +
                          "主动清除、改划区域或栽种其他品种会结束该格的待补种。补丁启用前已丢失品种记录的空地须先手动种一次。";
                case PlantOptions.SearchProtection:
                    return english
                        ? "Choose Field crops, Vegetable allotment crops, Flowers, and Fruit trees separately. Protected plants skip the search damage roll. Guards still search and confiscate contraband. Turning this option off retains the category selections for next time."
                        : "分别勾选农田作物、菜园作物、花卉和果树。被保护的植物直接跳过搜查伤害判定，警卫仍照常搜查和没收违禁品。关闭本项会记住已选类别。";
                case "cropSearchProtectField":
                    return SearchCategory(english, "农田作物", "field crops");
                case "cropSearchProtectAllotment":
                    return SearchCategory(english, "菜园作物", "vegetable allotment crops");
                case "cropSearchProtectFlowers":
                    return SearchCategory(english, "花卉", "flowers");
                case "cropSearchProtectFruit":
                    return SearchCategory(english, "果树", "fruit trees");
                case PlantOptions.SprinklerAutoFertilize:
                    return english
                        ? "Build a Shed and a Crop Sprinkler in the growing area and connect the water. In Reports → Policy → Farming Policy, choose compost or high-quality fertilizer under Continuous Fertilizer. The sprinkler uses the chosen type from a shed in the same area." + Paragraph +
                          "Each successfully fertilized tile uses one bag from the shed in that tile's growing area. A sprinkler can cover multiple growing areas, which have separate stocks. If an area runs out of the selected fertilizer or fertilizing is off, the device still waters. Enable Prioritize Farm Automation to reserve eligible jobs for the next cycle. Staff can cover plots the device cannot handle."
                        : "在同一个种植区建小屋和农作物喷洒装置，并接通水源。在「报告 → 政策 → 农业政策」的「不间断施肥」选堆肥或优质肥料，装置仅使用同区小屋里这个品种的库存。" + Paragraph +
                          "每成功施肥一格，从该格所属种植区的小屋扣一袋。喷洒装置可覆盖多个种植区，各区分别使用自己的库存。某区缺少所选肥料或关闭施肥政策时，装置仍可喷水。启用「农业自动化优先」后可为下一轮预留符合条件的工单，设备处理不了的地块仍由员工补位。";
                case PlantOptions.FertilizerShedCapacity2000:
                    return english
                        ? "Set a separate per-type limit for fertilizer, fruit seeds, and crop seeds. The defaults are 2,000 bags, 200 seeds, and 500 seeds. The custom fields accept 1–5,000. Compost and high-quality fertilizer each receive the fertilizer limit. Each seed variety has its own limit. Flowers use the crop seed setting." + Paragraph +
                          "Hover over a shed to see each stored amount and limit. This option gives each shed six shared box slots, enough for four seed varieties and both fertilizer types. If you lower a limit, existing stock remains usable and the new limit applies to incoming stock and purchases."
                        : "分别填写肥料、果树种子和农作物种子的每种上限。默认分别为 2,000 袋、200 粒和 500 粒，可填 1–5,000。堆肥、优质肥料各自使用肥料上限，每个种子品种也各自计数，花卉采用农作物种子的上限。" + Paragraph +
                          "悬停小屋可看实际入库数量和各自上限。开启后每间小屋有六个共用箱位，可同时放入四种种子和两种肥料。调低容量后，已入库物资仍可使用，后续采购和入库按新上限计算。";
                case ShedCapacityFertilizer:
                    return english
                        ? "Enter 1–5,000 bags per type per shed. Compost and high-quality fertilizer each have this much room. For example, 2,000 permits up to 2,000 bags of compost plus 2,000 bags of high-quality fertilizer, subject to box slots."
                        : "填写每间小屋每种肥料 1–5,000 袋。堆肥和优质肥料独立计数。设为 2,000 时，小屋有箱位就可分别存放 2,000 袋堆肥和 2,000 袋优质肥料。";
                case ShedCapacityFruitSeeds:
                    return english
                        ? "Enter the limit for each fruit seed variety in one shed. Set anywhere from 1 to 5,000 seeds. The default is 200."
                        : "填写每间小屋的每种果树种子上限，范围 1–5,000 粒，默认 200 粒。不同果树品种分别计数。";
                case ShedCapacityCropSeeds:
                    return english
                        ? "Enter the limit for each crop or flower seed variety in one shed. Set anywhere from 1 to 5,000 seeds. The default is 500."
                        : "填写每间小屋的每种农作物或花卉种子上限，范围 1–5,000 粒，默认 500 粒。不同品种分别计数。";
                case PlantOptions.FertilizerBulkPurchase:
                    return english
                        ? "Open Reports → Policy → Farming Policy. Choose a type in Continuous Fertilizer, then set Fertilizer per Order on the ruler. The left edge turns purchases off. Otherwise choose 100–2,000 in steps of 10 and a frequency from 30 game minutes to seven days, with two hours selected initially." + Paragraph +
                          "Each check buys within the available space for that type at each eligible shed and within the prison's funds. With 300 of 2,000 bags already in stock, a setting of 2,000 buys up to 1,700. Automatic purchases go straight into the purchasing shed and are charged only for the amount stored successfully." + Paragraph +
                          "On the same page, set Manual fertilizer reserve from 0 to 100 bags per fertilizer type per eligible shed. The default is 100. Open an individual shed’s options to override the policy with 0, 10, 25, 50, or 100, or switch back to the policy. Staff collect one bag per job. Issued and returning bags count toward restocking until consumed. The prison saves the settings and outstanding supplies."
                        : "打开「报告 → 政策 → 农业政策」，在「不间断施肥」选择肥料类型，再拖动「每次购买肥料」标尺。最左端关闭采购，其余可选 100–2,000 袋，每档 10 袋。补货频率可从 30 游戏分钟选到 7 游戏天，初始为 2 小时。" + Paragraph +
                          "每间符合种植区要求的小屋按同类剩余容量和监狱资金采购。上限和采购量均设为 2,000 袋且已有 300 袋时，本次最多买 1,700 袋。自动采购直接计入该小屋库存，仅扣除成功入库的数量对应的费用。" + Paragraph +
                          "同一页的「小屋肥料人工备用量」可设为 0–100 袋，默认每间小屋每种 100 袋。打开小屋选项可单独设为 0、10、25、50 或 100 袋，也可切回跟随政策。每项人工工单只领一袋，补货时把已领出和待退回的份额计入库存。设置和领取记录随监狱保存。";
                case PlantOptions.FarmAutomationInterval:
                    return english
                        ? "Under Reports → Policy → Farming Policy, open Automation Interval. Select the game's original timing, every 30 game minutes, or a whole-hour interval from 1 to 24 game hours. The choice is saved with each prison." + Paragraph +
                          "It affects crop sprinklers, automatic harvesting equipment, and both auto-gatherers. Water, ripeness, coverage, and storage still determine what a device can do in a cycle. Seed and fertilizer purchasing have separate intervals."
                        : "在「报告 → 政策 → 农业政策」打开「自动装置频率」，可选原版、每 30 游戏分钟或每 1–24 个整游戏小时。每所监狱保存自己的设置。" + Paragraph +
                          "适用于喷洒装置、自动收割类装置和两种收集器。设备仍要满足供水、成熟度、覆盖范围和容量等原版条件。种子和肥料采购使用各自的补货频率。";
                case PlantOptions.SprinklerSeedSowing:
                    return english
                        ? "Enable this option with automatic replanting. Turn on Continuous Planting in Reports → Policy → Farming Policy, then supply each growing area in reach of a watered Crop Sprinkler with a Shed and the right seeds. Each eligible recorded plot uses one seed from its own area when planted. A completed automatic scythe or harvester can trigger an extra pass on that tile, with optional fertilizer." + Paragraph +
                          "On the same policy page, set Seed Purchase to 1–100 per variety per shed or turn it off at the left edge. Choose 30 minutes or 1–24 hours for the purchase frequency. The default is two hours. Existing plants and recorded or queued plantings in the shed's growing area determine the varieties. Seed purchases go straight into available space in that shed. Only the amount actually stored is charged." + Paragraph +
                          "Set Seed reserve per type from 0 to 100 seeds per variety per eligible shed. The default is 10. An individual shed can inherit the policy or use 0, 10, 25, 50, or 100 per variety. Staff collect one seed per planting job. Issued and returning seeds count toward stock until consumed, and the prison saves their assignments."
                        : "与「作物自动补种」一起启用。在「报告 → 政策 → 农业政策」开启「不间断种植」，并给喷洒装置接水。覆盖范围内各种植区需备有小屋和对应种子，有效地块成功补种后从该区库存扣一粒。自动镰刀或收割装置收完后可对该格补喷一轮，已开启自动施肥且有料时也会施肥。" + Paragraph +
                          "在同一页设置「自动购买种子」，每间小屋每种 1–100 粒，最左端关闭。购买频率可选每 30 游戏分钟或每 1–24 小时，默认 2 小时。采购品种来自小屋同区现有植株、待补种记录或种植工单。种子直接计入该小屋库存，仅扣除成功入库部分的费用。" + Paragraph +
                          "「每种种子人工备用量」可设为 0–100 粒，默认每间小屋每种 10 粒。小屋选项也可单独设为 0、10、25、50 或 100 粒，或跟随政策。每项人工播种工单只领一粒，补货会把已领出和待退回的份额计入库存，设置和领取记录随监狱保存。";
                case PlantOptions.FarmAutomationPriority:
                    return english
                        ? "Devices get first chance when they can cover the work and have the necessary water, supplies, and storage. When stock is scarce, eligible machine work takes priority. Sprinklers share same-area stock for sowing and fertilizer jobs they can handle in their next cycle. Enable the separate sowing or fertilizer options to use those actions." + Paragraph +
                          "With automatic fertilizer restocking enabled, an unclaimed fertilizer job can use the local shed even if the game has linked a box in another area. Automatic harvesting and collection use the game's maturity, coverage, and storage rules. Staff can take over when a device cannot reach the work, runs out of supplies, loses water, or misses its cycle. Staff keep accepted jobs and player-prioritized jobs remain eligible."
                        : "设备能覆盖目标，并有足够的供水、库存或箱位时才优先。库存不足时，优先分给符合运行条件的设备。多台喷洒装置共享同区库存，为下一轮能处理的播种或施肥工单留料。播种和施肥还需分别勾选对应功能。" + Paragraph +
                          "启用肥料自动补货后，原版已关联其他区域料箱、尚无人接单的施肥工单，可由喷洒装置取用同区库存完成。自动收割和收集沿用成熟度、范围和容量判定。设备够不到、缺料、断水或错过一轮时，员工可补位。员工已领的工单照常继续，手动提高优先级的工单仍可派工。";
                case GathererMultiplier:
                    return english
                        ? "Basic and Advanced Auto-gatherers both start with five box slots. Select 2×, 3×, or 4× for 10, 15, or 20 actual box slots. Each box keeps its stock capacity. The stock save format supports up to 20 slots." + Paragraph +
                          "Use the gatherer's normal area and collection rules. Pre-harvest crops and produce outside its eligible range are handled by the usual jobs. Empty the gatherer before reducing its slot count if you use its box controls to retrieve items."
                        : "初级和高级自动收集器原版各有 5 个箱位。选择 2×、3× 或 4× 后，分别有 10、15 或 20 个实体箱位，每箱容量沿用原版。原版存档最多记录 20 个箱位。" + Paragraph +
                          "收集范围和可收集对象仍由原版规则决定。若要用设备的箱位按钮取出物资，可先清空收集器再调低倍率。";
                default:
                    return null;
            }
        }

        private static string SearchCategory(bool english, string chineseName, string englishName)
        {
            return english
                ? "Enable Protect plants during searches to skip search damage for " + englishName + ". Search and confiscation continue normally."
                : "与「搜查不破坏植物」一起勾选时，警卫搜查不会对" + chineseName + "造成附带伤害。搜查和没收违禁品照常执行。";
        }
    }
}
