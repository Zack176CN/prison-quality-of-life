using System;
using System.Collections.Generic;
using System.IO;
using System.Globalization;

namespace PrisonQoL
{
    internal static partial class ManagerLanguage
    {
        private static readonly string PreferencePath = GetPreferencePath();
        private static bool english = LoadPreference();

        private static readonly Dictionary<string, string> EnglishText = new Dictionary<string, string>(StringComparer.Ordinal) {
            { "生活与质量更新补丁", "Prison Quality of Life Patch" },
            { "勾选功能并应用，之后可直接从 Steam 启动游戏。", "Select patches, apply them, then start the game through Steam." },
            { "切换语言", "Switch language" },
            { "游戏目录", "Game folder" },
            { "自动检测", "Auto-detect" },
            { "选择目录…", "Choose folder…" },
            { "可选功能", "Optional patches" },
            { "常用功能", "General" },
            { "详情", "Details" },
            { "功能说明", "Patch details" },
            { "安装说明", "Setup guide" },
            { "关闭", "Close" },
            { "启用出货调度", "Enable outbound logistics" },
            { "启用作物管理", "Enable crop management" },
            { "体验优化", "Quality of life" },
            { "补丁修复", "Bug fixes" },
            { "全选", "Select all" },
            { "勾选与当前游戏版本兼容的各项补丁，包括作弊工具。", "Select all compatible patches, including game cheats." },
            { "作弊", "Cheats" },
            { "启用游戏内作弊工具", "Enable in-game cheat tools" },
            { "默认关闭。进入地图后打开「作弊」，按 23 个系统分类浏览，或输入中文、英文和拼音搜索。持续规则随监狱存档保存。",
                "Off by default. Open Cheats to browse 23 systems or search in English, Chinese or Pinyin. Active rules are saved with each prison." },
            { "应用前请保存并退出游戏。关闭施工补丁前，请先完成或取消已安排的相关施工。",
                "Save and close the game before applying patches. Finish or cancel affected building work before disabling construction patches." },
            { "补丁状态", "Patch status" },
            { "复查当前目录", "Recheck current folder" },
            { "恢复原文件", "Restore original" },
            { "应用", "Apply" },
            { "应用所选补丁", "Apply selected patches" },
            { "砍树后不留树桩", "Remove tree stumps when cutting trees" },
            { "工人完成拆树后照常产出木材。", "Workers still produce wood after cutting down a tree." },
            { "自动替换已安装的旧门", "Replace installed doors" },
            { "选择单格或双格新门后单击旧门所在位置，或用墙壁工具点击、拖过旧门。施工期间保留旧门。",
                "Select a one- or two-tile door and click an existing door, or click or drag over it with the wall tool. The old door stays in place during construction." },
            { "建门和墙前自动清理树木", "Clear trees before building doors and walls" },
            { "无障碍墙格可先施工。门会等到整个占地清理完。重复规划同种墙时，只提交新增的格子。",
                "Clear wall tiles can start first. Doors wait for their entire footprint to be clear. Overlapping plans for the same wall type only submit new tiles." },
            { "地图物件取样", "Map object picker" },
            { "指向物件、墙壁或地板，按快捷键打开对应建造栏，并定位和高亮目标。",
                "Point at an object, wall, or floor and press the shortcut to open its build menu and scroll to the highlighted item." },
            { "拼音搜索", "Pinyin search" },
            { "在物品、房间等建造栏的原版搜索框输入全拼或首字母。例如 jiaoshi 或 js 可找到「教室」。",
                "Use full Pinyin or initials in the in-game search box for objects, rooms, and other build menus. For example, jiaoshi or js finds the Chinese label 教室 (Classroom)." },
            { "右键取消选中物品", "Right-click to deselect build item" },
            { "在地图上右键单击，游戏先按原版规则处理工单取消，再清除建造预览并保留建造栏。按住右键拖动仍沿用原版操作。",
                "A map right-click follows the game's job cancellation rules, then deselects the build item and keeps its menu open. Right-button drag keeps the original controls." },
            { "修复改造计划进度保存", "Keep reform program progress" },
            { "保存「三振出局计划」和「鲜花疗法」的囚犯进度，下次活动时接着进行。",
                "Keep prisoners' progress in Three Strikes Program and Flower Therapy for their next session." },
            { "逻辑桥信号传播优化", "Logic bridge signal propagation" },
            { "性能优化", "Performance" },
            { "自动保存文本写入优化", "Autosave text writing optimization" },
            { "默认关闭。合并存档写入器重复输出的空格，适合大型存档。214 人隔离档的保存卡顿缩短约 48–52 毫秒。",
                "Off by default. Batches repeated spaces written by the save formatter. In an isolated 214-prisoner save, the longest autosave frame was 48–52 ms shorter." },
            { "改造课程讲师查找优化", "Faster reform instructor lookup" },
            { "默认关闭。排课时先排除类型不符的物件，沿用原版讲师选择和查找顺序。大型施工档重排峰值缩短约 30–35 毫秒。",
                "Off by default. Filters out unrelated object types early while preserving instructor choices and lookup order. The rescheduling spike was 30–35 ms shorter in the large construction save." },
            { "员工信息栏", "Staff overview" },
            { "默认关闭。工人图标旁显示待命人数／总人数。悬停可按岗位查看待命、忙碌和休息人数。开启员工需求后还会显示有多少人需要休息。",
                "Off by default. The workman icon shows idle staff out of the total. Hover to compare idle, busy and resting staff by role. Enable staff needs to see who needs a break." },
            { "帮派囚犯分类", "Prisoner gang categories" },
            { "默认关闭。部署、自由开火等紧急命令、定时搜查和课程调度器支持三帮及「所有帮派」。",
                "Off by default. Adds the three gangs and All Gangs to Deployment, emergency commands including Freefire, scheduled searches, and the Program Scheduler." },
            { "默认关闭。逻辑桥频繁向大片连线传播时可常驻。低负载建议关闭，收益尚无实测。保留原版信号和顺序。\r\n" +
                "同一大型电路档，原版 10 倍速两轮。模拟推进 +27.45%–34.81%，FPS +38.32%–46.93%，p95／p99 帧时间缩短 7.52–9.15／8.74–9.53 ms。",
                "Off by default. Best suited to large circuits with frequent broadcasts. Gains at low load are unmeasured. Signal values and order are preserved.\r\n" +
                "Two runs on the same large-circuit save at the standard 10× speed. Simulation speed rose 27.45%–34.81% and FPS rose 38.32%–46.93%. P95 frame time fell 7.52–9.15 ms and p99 fell 8.74–9.53 ms." },
            { "修复批量复制建造后持续掉帧", "Fix sustained FPS loss after bulk cloning" },
            { "默认开启。释放「复制建造」施工标记绘制后不再使用的 OpenGL 缓冲，防止频繁复制后缓冲不断累积。保留原版施工标记及工单处理。",
                "On by default. Releases temporary OpenGL buffers after the Clone tool draws construction markers, preventing them from accumulating after repeated cloning. Preserves the original markers and construction jobs." },
            { "作物、花卉和果树损坏后自动补种", "Replant crops, flowers and fruit trees" },
            { "默认开启。开启「不间断种植」后，果园、花园、农田和菜园的待补种品种随监狱存档保存。条件恢复后按原品种补种。",
                "On by default. With Continuous Planting on, pending replacements in orchards, flower gardens, fields and allotments save with the prison. The game replants the same crop when conditions allow." },
            { "搜查不破坏植物", "Protect plants during searches" },
            { "默认开启。勾选的植物跳过搜查伤害的随机判定。警卫照常搜查和没收违禁品。",
                "On by default. Protected plants skip the search damage roll. Searches and confiscation continue as usual." },
            { "搜查保护范围", "Plants protected from search damage" },
            { "农田", "Fields" },
            { "菜园", "Allotments" },
            { "花卉", "Flowers" },
            { "果树", "Fruit trees" },
            { "作物管理", "Crops" },
            { "作物管理选项", "Crop Management options" },
            { "控制下方的作物管理选项，并保留各项设置。", "Enable the Crop Management options below. Turning this off keeps your settings." },
            { "作物管理设置与所选补丁不一致。", "The Crop Management settings do not match the selected patches." },
            { "农作物喷洒装置自动施肥", "Crop sprinkler auto-fertilization" },
            { "默认开启。使用「农业政策 → 不间断施肥」指定的肥料，每格消耗一袋。该类库存不足或施肥关闭时只喷水，已有工单照常处理。",
                "On by default. Sprinklers use the fertilizer chosen under Farming Policy → Continuous Fertilizer, one bag per tile. They only water if that type runs out or fertilization is off. Existing jobs continue as usual." },
            { "肥料自动补货", "Automatic fertilizer restocking" },
            { "自动装置频率", "Farm automation interval" },
            { "喷洒播种与自动购种", "Sprinkler sowing and seed orders" },
            { "喷洒装置用同区种子按记录补种，自动收割后可补喷一次。在「农业政策」设置购种量和频率，购买成功后直接计入该小屋库存。此项需要作物自动补种。",
                "Sprinklers replant recorded tiles with local seeds and can make an extra pass after automated harvest. Set the seed purchase amount and frequency in Farming Policy. Purchases go directly into the shed. Requires crop replanting." },
            { "喷洒播种需要启用作物自动补种。", "Sprinkler sowing requires crop replanting." },
            { "农业自动化优先", "Prioritize farm automation" },
            { "设备优先处理能按时完成的任务。喷洒装置按可用库存为下一轮保留播种和施肥工单。缺料、断水或错过喷洒时，由员工补位。",
                "Farm machines get first chance on jobs they can finish in time. Sprinklers reserve planting and fertilizer jobs for their next cycle based on available stock. Staff can take over when stock or water runs out, or if a cycle is missed." },
            { "在「报告 → 政策 → 农业政策」为自动喷洒、收割和收集装置选择原版、30 游戏分钟或 1 至 24 游戏小时。设置随监狱存档保存。",
                "Under Reports → Policy → Farming Policy, choose original timing, 30 in-game minutes, or 1–24 in-game hours for sprinklers, automatic harvesters and auto-gatherers. Settings are saved per prison." },
            { "扩充农作物自动收集器箱位", "Expand crop auto-gatherer box slots" },
            { "默认关闭。初级和高级自动收集器使用同一箱位倍数，每个箱子的容量沿用原版。",
                "Off by default. Basic and advanced auto-gatherers share one slot multiplier. Each box keeps its original capacity." },
            { "箱位倍数", "Slot multiplier" },
            { "自动收集器箱位倍数", "Auto-gatherer slot multiplier" },
            { "自动收集器只能选择一种容量倍数。", "Choose a single auto-gatherer capacity multiplier." },
            { "自动收集器容量补丁缺少用于检测的游戏指令。", "Auto-gatherer capacity patch is missing its detection signature." },
            { "默认关闭。在「报告 → 政策 → 农业政策」设置每次购买量和补货频率。按小屋剩余容量直接入库，成功后才扣款。",
                "Off by default. Set the purchase amount and frequency under Reports → Policy → Farming Policy. Fertilizer goes directly into available shed space and is charged after it is stored." },
            { "小屋肥料容量提高至每种 2,000 袋", "Increase shed fertilizer capacity to 2,000 bags per type" },
            { "默认关闭。每间小屋可分别存放 2,000 袋堆肥和 2,000 袋优质肥料。悬停可查看各类库存和各自上限。",
                "Off by default. Each shed can hold 2,000 bags of compost and 2,000 bags of high-quality fertilizer. Hover to see each type's stock and limit." },
            { "调整小屋肥料和种子容量", "Adjust shed fertilizer and seed capacity" },
            { "默认关闭。每间小屋的每种肥料、果树种子和农作物种子各有独立上限。初始值分别为 2,000、200、500，均可设至 5,000。",
                "Off by default. In each shed, every type has its own limit. The defaults are 2,000 per fertilizer, 200 per fruit-tree seed, and 500 per crop seed. Each limit can reach 5,000." },
            { "每种肥料（袋）", "Per fertilizer type (bags)" },
            { "每种果树种子", "Per fruit-tree seed type" },
            { "每种农作物种子", "Per crop seed type" },
            { "小屋容量记录无效。", "The shed capacity record is invalid." },
            { "当前补丁布局不支持调整小屋容量。", "This patch layout does not support adjustable shed capacity." },
            { "植物保护设置与所选补丁不一致。", "The plant protection settings do not match the selected patches." },
            { "均衡取货", "Balanced pickups" },
            { "在出货调度台中开启「均衡取货」。垃圾和出口货物同时积压时，加派货车交替取货。兼容旧版出货调度台。",
                "Enable at the console. When both back up, extra trucks alternate garbage and exports. Works with legacy consoles." },
            { "出货调度台", "Outbound dispatch console" },
            { "物件栏建造，价格 200。可手动或按积压加派，最多同时 5 辆。设置随监狱存档保存。启用前请停用旧版调度台模组。",
                "Build in Objects for 200. Dispatch by request or backlog (up to 5 trucks). Settings save with the prison. Disable the legacy mod first." },
            { "员工死亡士气惩罚逐渐消退", "Staff death morale penalty fades" },
            { "每过一个完整游戏日减轻 1 点员工死亡士气惩罚，保留原版无事故奖励规则。",
                "Reduce the staff death morale penalty by 1 point per full in-game day. The incident-free bonus follows the stock rules." },
            { "快捷键", "Shortcut" },
            { "地图物件取样快捷键", "Map object picker shortcut" },
            { "鼠标中键", "Middle mouse button" },
            { "出货调度", "Dispatch" },
            { "控制下方的出货调度台、均衡取货和供给货车容量。",
                "Controls the outbound dispatch console, balanced pickups and supply truck capacity below." },
            { "出货调度选项", "Outbound dispatch options" },
            { "供给货车容量", "Supply truck capacity" },
            { "首选方案  在游戏内通过出货调度台调整车长", "Preferred   Set truck length in the dispatch console" },
            { "首选方案", "Preferred" },
            { "备选方案  固定容量", "Fallback   Fixed capacity" },
            { "备选方案", "Fallback" },
            { "固定供给货车容量", "Fixed supply truck capacity" },
            { "选择全局固定容量。", "Choose a fixed capacity for all supply trucks." },
            { "固定容量（12 格）", "Fixed capacity (12 slots)" },
            { "固定容量（16 格）", "Fixed capacity (16 slots)" },
            { "游戏默认（原版 8 格）", "Game default (8 slots)" },
            { "请选择包含 Prison Architect64.exe 的游戏目录", "Select the game folder containing Prison Architect64.exe" },
            { "正在检测 Steam 游戏库…", "Checking Steam libraries…" },
            { "找到游戏目录，无法验证版本。请复查当前目录或手动选择目录。",
                "The game folder was found, but its version could not be verified. Recheck it or choose a folder manually." },
            { "Steam 游戏库中未找到游戏。请选择安装目录，或将游戏程序拖入窗口。",
                "The game was not found in your Steam libraries. Choose its installation folder or drop the game executable onto this window." },
            { "Steam 游戏库检测失败。请选择游戏目录。 {0}", "Could not check the Steam libraries. Choose the game folder manually. {0}" },
            { "请选择 Steam 中的游戏安装目录。", "Select the game's Steam installation folder." },
            { "正在检测游戏版本…", "Checking the game version…" },
            { "正在恢复原文件…", "Restoring the original file…" },
            { "正在应用所选补丁…", "Applying selected patches…" },
            { "已恢复应用前的版本。", "The version from before applying the patches has been restored." },
            { "已保存补丁设置。", "Patch settings saved." },
            { "已应用，可从 Steam 正常启动。", "Patches applied. Start the game through Steam." },
            { "检测到旧版补丁。点击「应用」保留现有勾选并移除已停用的项目。",
                "An older patch version is installed. Select Apply to keep your current choices and remove retired patches." },
            { "{0}，未启用补丁", "{0}, no patches enabled" },
            { "{0}，已启用 {1} 项补丁", "{0}, enabled patches ({1})" },
            { "补丁操作未完成", "Could not complete the patch operation" },
        };

        internal static bool IsEnglish { get { return english; } }

        internal static void Toggle()
        {
            english = !english;
            if (PreferencePath == null)
                return;
            try
            {
                Directory.CreateDirectory(Path.GetDirectoryName(PreferencePath));
                File.WriteAllText(PreferencePath, english ? "en" : "zh-CN");
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }

        internal static string Translate(string text)
        {
            if (!english || String.IsNullOrEmpty(text))
                return text;
            string translation;
            return EnglishText.TryGetValue(text, out translation) ? translation : TranslateError(text);
        }

        internal static string Translate(string text, params object[] arguments)
        {
            var translated = Translate(text);
            return arguments.Length == 0 ? translated : String.Format(translated, arguments);
        }

        private static string GetPreferencePath()
        {
            var localData = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
            return String.IsNullOrEmpty(localData) ? null : Path.Combine(localData, "PrisonQoL", "manager-language.txt");
        }

        internal static bool ResolveLanguage(string saved, string game, string system)
        {
            if (String.Equals(saved, "en", StringComparison.OrdinalIgnoreCase)) return true;
            if (String.Equals(saved, "zh-CN", StringComparison.OrdinalIgnoreCase)) return false;
            if (!String.IsNullOrWhiteSpace(game) && game != "(empty)")
                return game.IndexOf("chinese", StringComparison.OrdinalIgnoreCase) < 0 &&
                       !game.StartsWith("zh", StringComparison.OrdinalIgnoreCase);
            return String.IsNullOrEmpty(system) || !system.StartsWith("zh", StringComparison.OrdinalIgnoreCase);
        }

        private static bool LoadPreference()
        {
            string saved = null, game = null;
            if (PreferencePath != null)
            {
                try { saved = File.ReadAllText(PreferencePath).Trim(); }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
                try
                {
                    var path = Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),
                                            "Introversion", "Prison Architect", "preferences.txt");
                    foreach (var line in File.ReadLines(path))
                    {
                        var fields = line.Split((char[])null, StringSplitOptions.RemoveEmptyEntries);
                        if (fields.Length != 2 || !String.Equals(fields[0], "Language", StringComparison.OrdinalIgnoreCase)) continue;
                        game = fields[1].Trim('"');
                        break;
                    }
                }
                catch (IOException) { }
                catch (UnauthorizedAccessException) { }
            }
            return ResolveLanguage(saved, game, CultureInfo.CurrentUICulture.Name);
        }
    }
}
