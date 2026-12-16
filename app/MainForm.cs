using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using System.Windows.Forms;

namespace PrisonQoL
{
    internal sealed partial class MainForm : Form
    {
        private const string PatchTitle = "生活与质量更新补丁";
        private static readonly Color Ink = Color.FromArgb(31, 43, 54);
        private static readonly Color Muted = Color.FromArgb(77, 91, 104);
        private static readonly Color Accent = Color.FromArgb(17, 101, 103);
        private static readonly Color DisabledAccent = Color.FromArgb(223, 232, 235);
        private static readonly Color Error = Color.FromArgb(150, 41, 37);
        private static readonly Color Surface = Color.White;
        private const string StaffMoraleDescription = "每过一个完整游戏日减轻 1 点员工死亡士气惩罚，保留原版无事故奖励规则。";
        private const string DispatchConsoleFeature = PatchCatalog.NativeRoadDispatch;
        private const string BalancedPickupFeature = "balancedPickups";
        private const string ConstructionMarkerBufferFeature = PatchCatalog.ConstructionMarkerBufferCleanup;

        private readonly PatchInstaller installer;
        private readonly Dictionary<string, CheckBox> featureBoxes =
            new Dictionary<string, CheckBox>(StringComparer.Ordinal);
        private readonly List<Action> localizeControls = new List<Action>();
        private readonly Button languageButton;
        private readonly TextBox directoryBox;
        private readonly Button detectButton;
        private readonly Button browseButton;
        private readonly Button selectAllButton;
        private readonly Button applyButton;
        private readonly Button restoreButton;
        private readonly Label statusLabel;
        private readonly LinkLabel refreshLink;
        private Label staffMoraleHelp;
        private CheckBox dispatchToggle;
        private CheckBox cropManagementToggle;
        private RadioButton preferredCapacity;
        private RadioButton fixedCapacity;
        private ComboBox capacityPicker;
        private ComboBox mapObjectPickerShortcut;
        private ComboBox gathererMultiplier;
        private NumericUpDown[] shedCapacityFields;
        private readonly string[] gathererModes;
        private readonly string[] fixedCapacityModes;
        private InstallStatus currentStatus;
        private string statusMessage = String.Empty;
        private object[] statusArguments = new object[0];
        private bool busy;

        public MainForm(PatchInstaller installer, string initialDirectory)
        {
            this.installer = installer;
            gathererModes = PlantOptions.GathererModes.Where(installer.FeatureIds.Contains).ToArray();
            fixedCapacityModes = new[] {
                installer.FeatureIds.Contains(PatchCatalog.TruckCapacity8) ? PatchCatalog.TruckCapacity8 : null
            }.Concat(new[] {
                PatchCatalog.TruckCapacity12, PatchCatalog.TruckCapacity16
            }.Where(installer.FeatureIds.Contains)).ToArray();
            Text = PatchTitle;
            StartPosition = FormStartPosition.CenterScreen;
            ClientSize = new Size(940, 710);
            MinimumSize = new Size(720, 550);
            BackColor = Color.FromArgb(243, 246, 246);
            ForeColor = Ink;
            Font = new Font("Microsoft YaHei UI", 9F);
            AutoScaleMode = AutoScaleMode.Dpi;
            AutoScaleDimensions = new SizeF(96, 96);
            AllowDrop = true;
            var appIcon = System.Drawing.Icon.ExtractAssociatedIcon(System.Reflection.Assembly.GetExecutingAssembly().Location);
            if (appIcon != null) Icon = appIcon;
            Disposed += (sender, args) => {
                foreach (Image image in managedImages) image.Dispose();
                if (appIcon != null) appIcon.Dispose();
            };

            var layout = new TableLayoutPanel {
                Dock = DockStyle.Fill, Padding = new Padding(20, 15, 20, 14), RowCount = 5, ColumnCount = 1
            };
            layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 65F));
            layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 64F));
            layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 45F));
            layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 48F));
            Controls.Add(layout);

            var heading = new TableLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, RowCount = 1, ColumnCount = 3
            };
            heading.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 53F));
            heading.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            heading.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 128F));
            var workshopImage = new Bitmap(typeof(MainForm), "Workshop.png");
            managedImages.Add(workshopImage);
            heading.Controls.Add(new PictureBox {
                BackColor = BackColor, Margin = new Padding(0, 2, 11, 0), Size = new Size(42, 42),
                Anchor = AnchorStyles.Top | AnchorStyles.Left, SizeMode = PictureBoxSizeMode.Zoom,
                Image = workshopImage
            }, 0, 0);
            var headingText = new Panel { Dock = DockStyle.Fill, Margin = Padding.Empty };
            headingText.Controls.Add(new Label {
                Text = PatchTitle, ForeColor = Ink, Font = new Font(Font.FontFamily, 18F, FontStyle.Bold),
                Location = new Point(0, 0), AutoSize = true
            });
            setupHint = new Label {
                ForeColor = Accent, AutoEllipsis = true, Anchor = AnchorStyles.Top | AnchorStyles.Left | AnchorStyles.Right,
                Location = new Point(1, 34), Size = new Size(headingText.ClientSize.Width - 2, 26)
            };
            headingText.Controls.Add(setupHint);
            heading.Controls.Add(headingText, 1, 0);
            languageButton = CreateButton("English", false, "globe");
            languageButton.AccessibleName = "切换语言";
            languageButton.Anchor = AnchorStyles.Top | AnchorStyles.Right;
            languageButton.Margin = new Padding(0, 2, 0, 0);
            languageButton.Size = new Size(110, 34);
            languageButton.Click += (sender, args) => {
                ManagerLanguage.Toggle();
                ApplyLanguage();
            };
            heading.Controls.Add(languageButton, 2, 0);
            layout.Controls.Add(heading, 0, 0);

            var location = new TableLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, RowCount = 2, ColumnCount = 3
            };
            location.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            location.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 116F));
            location.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 132F));
            location.RowStyles.Add(new RowStyle(SizeType.Absolute, 22F));
            location.RowStyles.Add(new RowStyle(SizeType.Absolute, 36F));
            location.Controls.Add(new Label {
                Text = "游戏目录", AutoSize = true, Margin = new Padding(0, 1, 0, 0)
            }, 0, 0);
            directoryBox = new TextBox {
                AccessibleName = "游戏目录", ReadOnly = true, AllowDrop = true,
                Anchor = AnchorStyles.Left | AnchorStyles.Right,
                BackColor = Surface, Margin = new Padding(0, 0, 11, 0)
            };
            location.Controls.Add(directoryBox, 0, 1);
            detectButton = CreateButton("自动检测", false, "locate");
            detectButton.Dock = DockStyle.Fill;
            detectButton.Margin = new Padding(0, 2, 10, 2);
            location.Controls.Add(detectButton, 1, 1);
            browseButton = CreateButton("选择目录…", false, "folder");
            browseButton.Dock = DockStyle.Fill;
            browseButton.Margin = new Padding(0, 2, 0, 2);
            location.Controls.Add(browseButton, 2, 1);
            layout.Controls.Add(location, 0, 1);

            var featuresPanel = new TableLayoutPanel {
                BackColor = Surface, Dock = DockStyle.Fill, Margin = Padding.Empty, ColumnCount = 1, RowCount = 2
            };
            featuresPanel.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            featuresPanel.RowStyles.Add(new RowStyle(SizeType.Absolute, 47F));
            featuresPanel.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            var featureActions = new TableLayoutPanel {
                ColumnCount = 2, RowCount = 1, Dock = DockStyle.Fill, Margin = new Padding(18, 7, 12, 7)
            };
            featureActions.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            featureActions.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 104F));
            featurePageHeading = new Label {
                ForeColor = Ink, Dock = DockStyle.Fill, Margin = Padding.Empty,
                TextAlign = ContentAlignment.MiddleLeft, Font = new Font(Font.FontFamily, 11F, FontStyle.Bold)
            };
            featureActions.Controls.Add(featurePageHeading, 0, 0);
            selectAllButton = CreateButton("全选", false, "check");
            selectAllButton.AccessibleDescription = "勾选与当前游戏版本兼容的各项补丁，包括作弊工具。";
            selectAllButton.Dock = DockStyle.Fill;
            selectAllButton.Margin = Padding.Empty;
            selectAllButton.Click += (sender, args) => SelectAllCompatibleFeatures();
            featureActions.Controls.Add(selectAllButton, 1, 0);
            featuresPanel.Controls.Add(featureActions, 0, 0);

            featuresPanel.Controls.Add(CreateFeatureWorkspace(), 0, 1);
            layout.Controls.Add(featuresPanel, 0, 2);

            var note = new Label {
                Text = "应用前请保存并退出游戏。关闭施工补丁前，请先完成或取消已安排的相关施工。",
                ForeColor = Muted, Dock = DockStyle.Fill, TextAlign = ContentAlignment.MiddleLeft,
                Margin = new Padding(1, 4, 1, 2)
            };
            var guidance = new TableLayoutPanel {
                ColumnCount = 3, RowCount = 1, Dock = DockStyle.Fill, Margin = Padding.Empty
            };
            guidance.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            guidance.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 112F));
            guidance.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 130F));
            guidance.Controls.Add(note, 0, 0);
            setupButton = CreateButton(String.Empty, false);
            setupButton.Name = "setup-status";
            setupButton.Margin = new Padding(5, 6, 0, 6);
            setupButton.Dock = DockStyle.Fill;
            setupButton.Click += (sender, args) => ShowSetupStatus();
            guidance.Controls.Add(setupButton, 2, 0);
            var installHelp = CreateDetailsButton("install", () => ManagerLanguage.Translate("安装说明"), "安装说明");
            installHelp.Margin = new Padding(0, 6, 0, 6);
            guidance.Controls.Add(installHelp, 1, 0);
            layout.Controls.Add(guidance, 0, 3);

            var footer = new TableLayoutPanel {
                ColumnCount = 3, RowCount = 1, Dock = DockStyle.Fill, Margin = Padding.Empty
            };
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 153F));
            footer.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 130F));
            footer.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            var feedback = new TableLayoutPanel {
                ColumnCount = 1, RowCount = 2, Dock = DockStyle.Fill, Margin = new Padding(0, 0, 10, 0)
            };
            feedback.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            feedback.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            feedback.RowStyles.Add(new RowStyle(SizeType.Absolute, 18F));
            statusLabel = new Label {
                Dock = DockStyle.Fill, TextAlign = ContentAlignment.BottomLeft, AutoEllipsis = true,
                AccessibleName = "补丁状态", Margin = Padding.Empty
            };
            refreshLink = new LinkLabel {
                Text = "复查当前目录", AutoSize = true, LinkColor = Accent,
                ActiveLinkColor = Ink, Margin = Padding.Empty
            };
            feedback.Controls.Add(statusLabel, 0, 0);
            feedback.Controls.Add(refreshLink, 0, 1);
            footer.Controls.Add(feedback, 0, 0);

            restoreButton = CreateButton("恢复原文件", false, "restore");
            restoreButton.Dock = DockStyle.Fill;
            restoreButton.Margin = new Padding(0, 5, 9, 4);
            footer.Controls.Add(restoreButton, 1, 0);
            applyButton = CreateButton("应用", true, "apply");
            applyButton.AccessibleName = "应用所选补丁";
            applyButton.Dock = DockStyle.Fill;
            applyButton.Margin = new Padding(0, 5, 0, 4);
            footer.Controls.Add(applyButton, 2, 0);
            layout.Controls.Add(footer, 0, 4);

            detectButton.Click += async (sender, args) => await AutoDetectAsync();
            browseButton.Click += async (sender, args) => await BrowseAsync();
            refreshLink.LinkClicked += async (sender, args) => await RefreshAsync(true);
            applyButton.Click += async (sender, args) => await ApplyAsync(false);
            restoreButton.Click += async (sender, args) => await ApplyAsync(true);
            Shown += async (sender, args) => {
                if (String.IsNullOrWhiteSpace(initialDirectory))
                    await AutoDetectAsync();
                else
                    await SelectDirectoryAsync(initialDirectory, false);
            };
            DragEnter += CheckDrop;
            DragDrop += async (sender, args) => await DropDirectoryAsync(args);
            directoryBox.DragEnter += CheckDrop;
            directoryBox.DragDrop += async (sender, args) => await DropDirectoryAsync(args);
            AcceptButton = applyButton;
            RegisterLocalizedControls(this);
            ApplyLanguage();
            UpdateButtons();
        }

        private void RegisterLocalizedControls(Control control)
        {
            string text = control is TextBoxBase || control is ComboBox || control is UpDownBase ? null : control.Text;
            string name = control.AccessibleName;
            string description = control.AccessibleDescription;
            if (!String.IsNullOrEmpty(text) || name != null || description != null)
                localizeControls.Add(() => {
                    if (!String.IsNullOrEmpty(text))
                        control.Text = ManagerLanguage.Translate(text);
                    if (name != null)
                        control.AccessibleName = ManagerLanguage.Translate(name);
                    if (description != null)
                        control.AccessibleDescription = ManagerLanguage.Translate(description);
                });
            foreach (Control child in control.Controls)
                RegisterLocalizedControls(child);
        }

        private void ApplyLanguage()
        {
            SuspendLayout();
            try
            {
                foreach (var localize in localizeControls)
                    localize();
                languageButton.Text = ManagerLanguage.IsEnglish ? "简体中文" : "English";
                UpdateFeaturePageHeading();
                LocalizeOptions(mapObjectPickerShortcut, PatchCatalog.MapObjectPickerKeys.Select(DescribePickerKey));
                LocalizeOptions(capacityPicker, fixedCapacityModes.Select(DescribeCapacityMode));
                UpdateStaffMoraleHelp();
                UpdateStatusText();
                UpdateSetup();
            }
            finally
            {
                ResumeLayout(true);
            }
        }

        private static void LocalizeOptions(ComboBox control, IEnumerable<string> choices)
        {
            if (control == null)
                return;
            int selection = control.SelectedIndex;
            control.BeginUpdate();
            try
            {
                control.Items.Clear();
                control.Items.AddRange(choices.Select(choice => ManagerLanguage.Translate(choice)).ToArray());
                control.SelectedIndex = selection;
            }
            finally
            {
                control.EndUpdate();
            }
        }

        private Button CreateButton(string text, bool primary, string icon = null)
        {
            var control = new Button {
                Text = text, Cursor = Cursors.Hand, UseVisualStyleBackColor = false,
                FlatStyle = FlatStyle.Flat, BackColor = primary ? Accent : Surface,
                ForeColor = primary ? Color.White : Ink
            };
            control.FlatAppearance.BorderColor = primary ? Accent : Rule;
            control.FlatAppearance.MouseOverBackColor = primary ? Color.FromArgb(21, 115, 112) : NavigationSurface;
            control.FlatAppearance.MouseDownBackColor = primary ? Color.FromArgb(15, 81, 82) : SelectedSurface;
            if (icon != null)
            {
                control.Image = FeatureIcon(icon, 15, primary ? Color.White : Accent);
                control.TextImageRelation = TextImageRelation.ImageBeforeText;
            }
            return control;
        }

        private void AddCropManagementGroup(TableLayoutPanel layout, string[] features)
        {
            var cropFeatures = features.Where(id =>
                PlantOptions.IsCropManagementFeature(id) && !PlantOptions.IsSearchCategory(id) &&
                (!PlantOptions.IsGathererMode(id) || id == gathererModes[0])).ToArray();
            if (cropFeatures.Length == 0)
                return;
            cropManagementToggle = new CheckBox {
                Text = "启用作物管理", Dock = DockStyle.Fill, Margin = Padding.Empty,
                Font = new Font(Font.FontFamily, 10F, FontStyle.Bold),
                AccessibleDescription = "控制下方的作物管理选项，并保留各项设置。"
            };
            cropManagementToggle.CheckedChanged += (sender, args) => UpdateButtons();
            AppendFeatureRow(layout, CreateOptionHeader(cropManagementToggle, "cropManagementGroup", "crops"), 37F);
            foreach (var feature in cropFeatures)
            {
                AddFeature(layout, feature);
                if (feature == PlantOptions.SearchProtection)
                    AddPlantSearchCategories(layout, features);
            }
        }

        private static bool IsRepairFeature(string id)
        {
            return id == PatchCatalog.StaffMoraleFeature || id == "reformProgramProgress" ||
                id == ConstructionMarkerBufferFeature;
        }

        private static bool IsPerformanceFeature(string id)
        {
            return id == "logicBridgeSignalOptimization" || id == PatchCatalog.AutosaveTextPadding ||
                id == PatchCatalog.ReformTeacherScan;
        }

        private void AddFeature(TableLayoutPanel layout, string id)
        {
            string title;
            string description;
            bool fitDescription = false;
            switch (id)
            {
                case PatchCatalog.CheatsPanel:
                    title = "启用游戏内作弊工具";
                    description = "默认关闭。进入地图后打开「作弊」，按 23 个系统分类浏览，或输入中文、英文和拼音搜索。持续规则随监狱存档保存。";
                    fitDescription = true;
                    break;
                case "removeTreeStumps":
                    title = "砍树后不留树桩";
                    description = "工人完成拆树后照常产出木材。";
                    break;
                case "doubleClickDoorReplacement":
                    title = "自动替换已安装的旧门";
                    description = "选择单格或双格新门后单击旧门所在位置，或用墙壁工具点击、拖过旧门。施工期间保留旧门。";
                    break;
                case "clearTreesForConstruction":
                    title = "建门和墙前自动清理树木";
                    description = "无障碍墙格可先施工。门会等到整个占地清理完。重复规划同种墙时，只提交新增的格子。";
                    fitDescription = true;
                    break;
                case PatchCatalog.MapObjectPicker:
                    title = "地图物件取样";
                    description = "指向物件、墙壁或地板，按快捷键打开对应建造栏，并定位和高亮目标。";
                    fitDescription = true;
                    break;
                case "pinyinSearch":
                    title = "拼音搜索";
                    description = "在物品、房间等建造栏的原版搜索框输入全拼或首字母。例如 jiaoshi 或 js 可找到「教室」。";
                    fitDescription = true;
                    break;
                case "rightClickDeselect":
                    title = "右键取消选中物品";
                    description = "在地图上右键单击，游戏先按原版规则处理工单取消，再清除建造预览并保留建造栏。按住右键拖动仍沿用原版操作。";
                    fitDescription = true;
                    break;
                case "reformProgramProgress":
                    title = "修复改造计划进度保存";
                    description = "保存「三振出局计划」和「鲜花疗法」的囚犯进度，下次活动时接着进行。";
                    break;
                case "logicBridgeSignalOptimization":
                    title = "逻辑桥信号传播优化";
                    description = "默认关闭。逻辑桥频繁向大片连线传播时可常驻。低负载建议关闭，收益尚无实测。保留原版信号和顺序。\r\n" +
                        "同一大型电路档，原版 10 倍速两轮。模拟推进 +27.45%–34.81%，FPS +38.32%–46.93%，p95／p99 帧时间缩短 7.52–9.15／8.74–9.53 ms。";
                    fitDescription = true;
                    break;
                case PatchCatalog.AutosaveTextPadding:
                    title = "自动保存文本写入优化";
                    description = "默认关闭。合并存档写入器重复输出的空格，适合大型存档。214 人隔离档的保存卡顿缩短约 48–52 毫秒。";
                    fitDescription = true;
                    break;
                case PatchCatalog.ReformTeacherScan:
                    title = "改造课程讲师查找优化";
                    description = "默认关闭。排课时先排除类型不符的物件，沿用原版讲师选择和查找顺序。大型施工档重排峰值缩短约 30–35 毫秒。";
                    fitDescription = true;
                    break;
                case PatchCatalog.StaffOverview:
                    title = "员工信息栏";
                    description = "默认关闭。工人图标旁显示待命人数／总人数。悬停可按岗位查看待命、忙碌和休息人数。开启员工需求后还会显示有多少人需要休息。";
                    fitDescription = true;
                    break;
                case PatchCatalog.GangDeploymentCategories:
                    title = "帮派囚犯分类";
                    description = "默认关闭。部署、自由开火等紧急命令、定时搜查和课程调度器支持三帮及「所有帮派」。";
                    fitDescription = true;
                    break;
                case ConstructionMarkerBufferFeature:
                    title = "修复批量复制建造后持续掉帧";
                    description = "默认开启。释放「复制建造」施工标记绘制后不再使用的 OpenGL 缓冲，防止频繁复制后缓冲不断累积。保留原版施工标记及工单处理。";
                    fitDescription = true;
                    break;
                case PlantOptions.AutoReplant:
                    title = "作物、花卉和果树损坏后自动补种";
                    description = "默认开启。开启「不间断种植」后，果园、花园、农田和菜园的待补种品种随监狱存档保存。条件恢复后按原品种补种。";
                    fitDescription = true;
                    break;
                case PlantOptions.SearchProtection:
                    title = "搜查不破坏植物";
                    description = "默认开启。勾选的植物跳过搜查伤害的随机判定。警卫照常搜查和没收违禁品。";
                    fitDescription = true;
                    break;
                case PlantOptions.SprinklerAutoFertilize:
                    title = "农作物喷洒装置自动施肥";
                    description = "默认开启。使用「农业政策 → 不间断施肥」指定的肥料，每格消耗一袋。该类库存不足或施肥关闭时只喷水，已有工单照常处理。";
                    fitDescription = true;
                    break;
                case PlantOptions.FertilizerShedCapacity2000:
                    title = installer.HasConfigurableShedCapacity ? "调整小屋肥料和种子容量" : "小屋肥料容量提高至每种 2,000 袋";
                    description = installer.HasConfigurableShedCapacity
                        ? "默认关闭。每间小屋的每种肥料、果树种子和农作物种子各有独立上限。初始值分别为 2,000、200、500，均可设至 5,000。"
                        : "默认关闭。每间小屋可分别存放 2,000 袋堆肥和 2,000 袋优质肥料。悬停可查看各类库存和各自上限。";
                    fitDescription = true;
                    break;
                case PlantOptions.FertilizerBulkPurchase:
                    title = "肥料自动补货";
                    description = "默认关闭。在「报告 → 政策 → 农业政策」设置每次购买量和补货频率。按小屋剩余容量直接入库，成功后才扣款。";
                    fitDescription = true;
                    break;
                case PlantOptions.FarmAutomationInterval:
                    title = "自动装置频率";
                    description = "在「报告 → 政策 → 农业政策」为自动喷洒、收割和收集装置选择原版、30 游戏分钟或 1 至 24 游戏小时。设置随监狱存档保存。";
                    fitDescription = true;
                    break;
                case PlantOptions.SprinklerSeedSowing:
                    title = "喷洒播种与自动购种";
                    description = "喷洒装置用同区种子按记录补种，自动收割后可补喷一次。在「农业政策」设置购种量和频率，购买成功后直接计入该小屋库存。此项需要作物自动补种。";
                    fitDescription = true;
                    break;
                case PlantOptions.FarmAutomationPriority:
                    title = "农业自动化优先";
                    description = "设备优先处理能按时完成的任务。喷洒装置按可用库存为下一轮保留播种和施肥工单。缺料、断水或错过喷洒时，由员工补位。";
                    fitDescription = true;
                    break;
                case BalancedPickupFeature:
                    title = "均衡取货";
                    description = "在出货调度台中开启「均衡取货」。垃圾和出口货物同时积压时，加派货车交替取货。兼容旧版出货调度台。";
                    break;
                case DispatchConsoleFeature:
                    title = "出货调度台";
                    description = "物件栏建造，价格 200。可手动或按积压加派，最多同时 5 辆。设置随监狱存档保存。启用前请停用旧版调度台模组。";
                    break;
                case PatchCatalog.StaffMoraleFeature:
                    title = "员工死亡士气惩罚逐渐消退";
                    description = StaffMoraleDescription;
                    break;
                default:
                    if (PlantOptions.IsGathererMode(id))
                    {
                        title = "扩充农作物自动收集器箱位";
                        description = "默认关闭。初级和高级自动收集器使用同一箱位倍数，每个箱子的容量沿用原版。";
                        fitDescription = true;
                    }
                    else
                    {
                        title = id;
                        description = String.Empty;
                    }
                    break;
            }

            bool hasShortcut = id == PatchCatalog.MapObjectPicker;
            bool hasMultiplier = PlantOptions.IsGathererMode(id);
            bool hasShedCapacities = id == PlantOptions.FertilizerShedCapacity2000 && installer.HasConfigurableShedCapacity;
            var row = new TableLayoutPanel {
                Name = "feature-" + id, ColumnCount = 1, Dock = DockStyle.Fill,
                Margin = Padding.Empty, Padding = new Padding(0, 5, 0, 3), BackColor = Surface,
                GrowStyle = TableLayoutPanelGrowStyle.AddRows
            };
            row.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            var check = new CheckBox {
                Text = title, AccessibleDescription = description, Dock = DockStyle.Fill,
                Name = "option-" + id, Font = new Font(Font.FontFamily, 10F, FontStyle.Bold), Margin = Padding.Empty
            };
            var help = new Label {
                Text = description, Dock = DockStyle.Fill, ForeColor = Muted,
                Margin = new Padding(45, 1, 8, 4)
            };
            AppendFeatureRow(row, CreateOptionHeader(check, id), 33F);
            AppendFeatureRow(row, help, fitDescription ? 42F : 32F);
            if (id == PatchCatalog.StaffMoraleFeature)
                staffMoraleHelp = help;
            if (hasShortcut)
                AddMapObjectPickerShortcut(row);
            if (hasMultiplier)
                AddGathererMultiplier(row);
            if (hasShedCapacities)
                AddShedCapacityFields(row);
            AppendFeatureRow(row, new Panel {
                Dock = DockStyle.Fill, BackColor = Rule, Margin = new Padding(27, 3, 0, 0)
            }, 4F);
            AppendFeatureRow(layout, row, row.RowStyles.Cast<RowStyle>().Sum(style => style.Height) + row.Padding.Vertical);
            FitFeatureDescription(layout.RowStyles[layout.GetRow(row)], row, help);
            featureBoxes.Add(id, check);
            check.CheckedChanged += (sender, args) => {
                if (id == DispatchConsoleFeature && !check.Checked && PreferredCapacitySelected)
                    fixedCapacity.Checked = true;
                CheckBox dependency;
                if (id == PlantOptions.SprinklerSeedSowing && check.Checked &&
                    featureBoxes.TryGetValue(PlantOptions.AutoReplant, out dependency))
                    dependency.Checked = true;
                if (id == PlantOptions.AutoReplant && !check.Checked &&
                    featureBoxes.TryGetValue(PlantOptions.SprinklerSeedSowing, out dependency))
                    dependency.Checked = false;
                UpdateButtons();
            };
        }

        private static void FitFeatureDescription(RowStyle outerStyle, TableLayoutPanel row, Label summary)
        {
            RowStyle summaryStyle = row.RowStyles[row.GetRow(summary)];
            bool pending = false;
            EventHandler measure = (sender, args) => {
                if (pending || !summary.IsHandleCreated || !summary.Visible)
                    return;
                pending = true;
                summary.BeginInvoke((MethodInvoker)(() => {
                    pending = false;
                    int width = summary.ClientSize.Width;
                    if (summary.IsDisposed || !summary.Visible || width <= 0)
                        return;
                    int height = summary.GetPreferredSize(new Size(width, 0)).Height + summary.Margin.Vertical;
                    if (summaryStyle.Height != height)
                        summaryStyle.Height = height;
                    float rowHeight = row.RowStyles.Cast<RowStyle>().Sum(style => style.Height) + row.Padding.Vertical;
                    if (outerStyle.Height != rowHeight)
                        outerStyle.Height = rowHeight;
                }));
            };
            summary.HandleCreated += measure;
            summary.VisibleChanged += measure;
            summary.SizeChanged += measure;
            summary.FontChanged += measure;
            summary.TextChanged += measure;
        }

        private void AddPlantSearchCategories(TableLayoutPanel layout, IEnumerable<string> features)
        {
            var categories = new TableLayoutPanel {
                ColumnCount = 2, Dock = DockStyle.Fill, Margin = new Padding(27, 0, 3, 0),
                AccessibleName = "搜查保护范围"
            };
            categories.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50F));
            categories.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 50F));
            string[] titles = { "农田", "菜园", "花卉", "果树" };
            for (int index = 0; index < PlantOptions.SearchCategoryIds.Length; index++)
            {
                string id = PlantOptions.SearchCategoryIds[index];
                if (!features.Contains(id))
                    continue;
                var check = new CheckBox {
                    Text = titles[index], Dock = DockStyle.Fill, Margin = Padding.Empty
                };
                check.CheckedChanged += (sender, args) => UpdateButtons();
                featureBoxes.Add(id, check);
                categories.Controls.Add(CreateOptionHeader(check, id, "crops"), index % 2, index / 2);
            }
            categories.RowStyles.Add(new RowStyle(SizeType.Percent, 50F));
            categories.RowStyles.Add(new RowStyle(SizeType.Percent, 50F));
            AppendFeatureRow(layout, categories, 76F);
        }

        private void AddMapObjectPickerShortcut(TableLayoutPanel row)
        {
            var shortcutRow = new FlowLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, WrapContents = false
            };
            shortcutRow.Controls.Add(new Label {
                Text = "快捷键", AutoSize = true, Margin = new Padding(45, 6, 8, 0)
            });
            mapObjectPickerShortcut = new ComboBox {
                AccessibleName = "地图物件取样快捷键", DropDownStyle = ComboBoxStyle.DropDownList,
                Width = 150, Margin = new Padding(0, 1, 0, 0)
            };
            mapObjectPickerShortcut.Items.AddRange(PatchCatalog.MapObjectPickerKeys.Select(DescribePickerKey).ToArray());
            mapObjectPickerShortcut.SelectedIndex = 0;
            mapObjectPickerShortcut.SelectedIndexChanged += (sender, args) => UpdateButtons();
            shortcutRow.Controls.Add(mapObjectPickerShortcut);
            AppendFeatureRow(row, shortcutRow, 30F);
        }

        private static string DescribePickerKey(int key)
        {
            if (key == PatchCatalog.DefaultMapObjectPickerKey)
                return "鼠标中键";
            return ((char)key).ToString();
        }

        private void AddGathererMultiplier(TableLayoutPanel row)
        {
            var settings = new FlowLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, WrapContents = false
            };
            settings.Controls.Add(new Label {
                Text = "箱位倍数", AutoSize = true, Margin = new Padding(45, 6, 8, 0)
            });
            gathererMultiplier = new ComboBox {
                AccessibleName = "自动收集器箱位倍数", DropDownStyle = ComboBoxStyle.DropDownList,
                Width = 100, Margin = new Padding(0, 1, 0, 0)
            };
            gathererMultiplier.Items.AddRange(gathererModes.Select(id => {
                int multiplier = Array.IndexOf(PlantOptions.GathererModes, id) + 2;
                return multiplier + "× (" + (multiplier * 5) + ")";
            }).ToArray());
            gathererMultiplier.SelectedIndex = 0;
            gathererMultiplier.SelectedIndexChanged += (sender, args) => UpdateButtons();
            settings.Controls.Add(gathererMultiplier);
            AppendFeatureRow(row, settings, 32F);
        }

        private void AddShedCapacityFields(TableLayoutPanel row)
        {
            var settings = new TableLayoutPanel {
                ColumnCount = 2, RowCount = 3, Dock = DockStyle.Fill, Margin = new Padding(45, 0, 3, 0)
            };
            settings.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 188F));
            settings.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            string[] labels = { "每种肥料（袋）", "每种果树种子", "每种农作物种子" };
            shedCapacityFields = new NumericUpDown[ShedCapacities.Keys.Length];
            for (int index = 0; index < labels.Length; index++)
            {
                settings.RowStyles.Add(new RowStyle(SizeType.Absolute, 29F));
                settings.Controls.Add(new Label {
                    Text = labels[index], TextAlign = ContentAlignment.MiddleLeft, Dock = DockStyle.Fill,
                    Margin = Padding.Empty
                }, 0, index);
                var field = new NumericUpDown {
                    AccessibleName = labels[index], Minimum = ShedCapacities.Minimum, Maximum = ShedCapacities.Maximum,
                    Value = ShedCapacities.Default[index], Width = 104, Margin = new Padding(0, 1, 0, 0)
                };
                shedCapacityFields[index] = field;
                settings.Controls.Add(field, 1, index);
                field.TextChanged += (sender, args) => UpdateButtons();
            }
            AppendFeatureRow(row, settings, 87F);
        }

        private static bool IsDispatchFeature(string id)
        {
            return id == DispatchConsoleFeature || id == BalancedPickupFeature || PatchCatalog.IsTruckModeChoice(id);
        }

        private void AddDispatchGroup(TableLayoutPanel layout)
        {
            dispatchToggle = new CheckBox {
                Text = "启用出货调度", Dock = DockStyle.Fill, Margin = Padding.Empty,
                Font = new Font(Font.FontFamily, 10F, FontStyle.Bold),
                AccessibleDescription = "控制下方的出货调度台、均衡取货和供给货车容量。"
            };
            dispatchToggle.CheckedChanged += (sender, args) => UpdateButtons();
            AppendFeatureRow(layout, CreateOptionHeader(dispatchToggle, "dispatchGroup", "truck"), 37F);
            if (installer.FeatureIds.Contains(DispatchConsoleFeature))
                AddFeature(layout, DispatchConsoleFeature);
            if (installer.FeatureIds.Contains(BalancedPickupFeature))
                AddFeature(layout, BalancedPickupFeature);
            bool hasPreferredMode = installer.FeatureIds.Contains(PatchCatalog.LongTruckFleet);
            if (hasPreferredMode || fixedCapacityModes.Any(mode => mode != null))
                AddCapacityPicker(layout, hasPreferredMode);
        }

        private void AddCapacityPicker(TableLayoutPanel layout, bool hasPreferredMode)
        {
            var row = new TableLayoutPanel {
                ColumnCount = 1, Dock = DockStyle.Fill, GrowStyle = TableLayoutPanelGrowStyle.AddRows, Margin = Padding.Empty
            };
            row.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            var heading = new Label {
                Text = "供给货车容量", Font = new Font(Font.FontFamily, 10F, FontStyle.Bold),
                Dock = DockStyle.Fill, Margin = Padding.Empty, TextAlign = ContentAlignment.MiddleLeft
            };
            AppendFeatureRow(row, CreateOptionHeader(heading, "truckCapacity", "truck"), 33F);
            if (hasPreferredMode)
            {
                preferredCapacity = new RadioButton {
                    Text = "首选方案  在游戏内通过出货调度台调整车长", AccessibleName = "首选方案", Checked = true,
                    Dock = DockStyle.Fill, Margin = new Padding(29, 0, 1, 0)
                };
                fixedCapacity = new RadioButton {
                    Text = "备选方案  固定容量", AccessibleName = "备选方案",
                    Dock = DockStyle.Fill, Margin = new Padding(29, 0, 1, 0)
                };
                AppendFeatureRow(row, preferredCapacity, 24F);
                AppendFeatureRow(row, fixedCapacity, 24F);
                preferredCapacity.CheckedChanged += (sender, args) => {
                    if (preferredCapacity.Checked)
                        featureBoxes[DispatchConsoleFeature].Checked = true;
                    UpdateButtons();
                };
                fixedCapacity.CheckedChanged += (sender, args) => UpdateButtons();
            }

            capacityPicker = new ComboBox {
                AccessibleName = "固定供给货车容量", AccessibleDescription = "选择全局固定容量。",
                DropDownStyle = ComboBoxStyle.DropDownList, Width = 254, Margin = new Padding(hasPreferredMode ? 40 : 21, 1, 0, 0)
            };
            capacityPicker.Items.AddRange(fixedCapacityModes.Select(DescribeCapacityMode).ToArray());
            capacityPicker.SelectedIndex = 0;
            capacityPicker.SelectedIndexChanged += (sender, args) => UpdateButtons();
            AppendFeatureRow(row, capacityPicker, 39F);
            AppendFeatureRow(layout, row, row.RowStyles.Cast<RowStyle>().Sum(style => style.Height));
        }

        private static string DescribeCapacityMode(string id)
        {
            switch (id)
            {
                case PatchCatalog.TruckCapacity12: return "固定容量（12 格）";
                case PatchCatalog.TruckCapacity16: return "固定容量（16 格）";
                default: return "游戏默认（原版 8 格）";
            }
        }

        private static void AppendFeatureRow(TableLayoutPanel layout, Control row, float height = 68F)
        {
            int index = layout.RowStyles.Count;
            layout.RowStyles.Add(new RowStyle(SizeType.Absolute, height));
            layout.Controls.Add(row, 0, index);
        }

        protected override void OnFormClosing(FormClosingEventArgs args)
        {
            if (busy && args.CloseReason == CloseReason.UserClosing)
            {
                args.Cancel = true;
                return;
            }
            base.OnFormClosing(args);
        }

        private async Task BrowseAsync()
        {
            if (busy)
                return;
            using (var picker = new FolderBrowserDialog {
                Description = ManagerLanguage.Translate("请选择包含 Prison Architect64.exe 的游戏目录"),
                ShowNewFolderButton = false
            })
            {
                if (Directory.Exists(directoryBox.Text))
                    picker.SelectedPath = directoryBox.Text;
                if (picker.ShowDialog(this) != DialogResult.OK)
                    return;
                await SelectDirectoryAsync(picker.SelectedPath, true);
            }
        }

        private async Task SelectDirectoryAsync(string path, bool showError)
        {
            if (busy)
                return;
            try
            {
                var directory = SteamGame.NormalizeDirectory(path);
                if (String.IsNullOrEmpty(directory))
                    throw new ArgumentException("请选择包含 Prison Architect64.exe 的游戏目录，或直接选择该游戏程序。");
                directoryBox.Text = directory;
                await RefreshAsync(showError);
            }
            catch (Exception exception)
            {
                ShowProblem(exception, showError);
            }
        }

        private void CheckDrop(object sender, DragEventArgs args)
        {
            args.Effect = !busy && ReadDroppedPath(args) != null ? DragDropEffects.Copy : DragDropEffects.None;
        }

        private async Task DropDirectoryAsync(DragEventArgs args)
        {
            var path = ReadDroppedPath(args);
            if (path != null)
                await SelectDirectoryAsync(path, true);
        }

        private static string ReadDroppedPath(DragEventArgs args)
        {
            if (args.Data == null || !args.Data.GetDataPresent(DataFormats.FileDrop))
                return null;
            var paths = args.Data.GetData(DataFormats.FileDrop) as string[];
            return paths != null && paths.Length == 1 ? paths[0] : null;
        }

        private async Task AutoDetectAsync()
        {
            if (busy)
                return;
            SetBusy(true);
            SetStatus("正在检测 Steam 游戏库…", false);
            try
            {
                var result = await Task.Run(() => InspectSteamLibraries());
                SetInstalled(result.Status);
                if (result.Directory != null)
                    directoryBox.Text = result.Directory;
                if (result.Status != null)
                    DescribeInstalled();
                else if (result.Directory != null)
                    SetStatus("找到游戏目录，无法验证版本。请复查当前目录或手动选择目录。", true);
                else
                    SetStatus("Steam 游戏库中未找到游戏。请选择安装目录，或将游戏程序拖入窗口。", true);
            }
            catch (Exception exception)
            {
                SetInstalled(null);
                SetStatus("Steam 游戏库检测失败。请选择游戏目录。 {0}", true, exception.Message);
            }
            finally
            {
                SetBusy(false);
            }
        }

        private LibraryDetection InspectSteamLibraries()
        {
            string firstCandidate = null;
            foreach (var candidate in SteamGame.FindDirectories())
            {
                if (firstCandidate == null)
                    firstCandidate = candidate;
                try
                {
                    return new LibraryDetection(candidate, installer.Inspect(candidate));
                }
                catch (Exception)
                {
                    // Leave the first unrecognized installation available to inspect after scanning.
                }
            }
            return new LibraryDetection(firstCandidate, null);
        }

        private sealed class LibraryDetection
        {
            public readonly string Directory;
            public readonly InstallStatus Status;

            public LibraryDetection(string directory, InstallStatus status)
            {
                Directory = directory;
                Status = status;
            }
        }

        private async Task RefreshAsync(bool showError)
        {
            if (busy)
                return;
            var path = directoryBox.Text;
            if (String.IsNullOrWhiteSpace(path))
            {
                SetStatus("请选择 Steam 中的游戏安装目录。", false);
                return;
            }
            SetBusy(true);
            SetStatus("正在检测游戏版本…", false);
            try
            {
                SetInstalled(await Task.Run(() => installer.Inspect(path)));
                DescribeInstalled();
            }
            catch (Exception exception)
            {
                SetInstalled(null);
                ShowProblem(exception, showError);
            }
            finally
            {
                SetBusy(false);
            }
        }

        private async Task ApplyAsync(bool restore)
        {
            if (busy || currentStatus == null)
                return;
            var path = directoryBox.Text;
            var selection = restore ? new string[0] : ReadSelection().ToArray();
            var plantOptions = ReadPlantOptions();
            if (restore && plantOptions != null)
                plantOptions = new PlantOptions(false, false, plantOptions.Categories);
            var shedCapacities = restore ? currentStatus.ShedCapacityPreference : ReadShedCapacities();
            if (ShedCapacityFieldsEnabled && !restore && shedCapacities == null)
                return;
            shedCapacities = shedCapacities ?? currentStatus.ShedCapacityPreference;
            var disabledCropSelection = restore ? currentStatus.DisabledCropSelection : ReadDisabledCropSelection();
            int pickerKey = SelectedMapObjectPickerKey;
            bool preferencesOnly = !restore && !currentStatus.RequiresUpgrade &&
                SelectionMatches(currentStatus, selection, pickerKey) &&
                (!ShedCapacityFieldsEnabled || shedCapacities.SameAs(currentStatus.ShedCapacityPreference));
            SetBusy(true);
            SetStatus(restore ? "正在恢复原文件…" : "正在应用所选补丁…", false);
            try
            {
                Exception failure = null;
                try
                {
                    var updated = await Task.Run(() => {
                        installer.ApplyWithCropOptions(path, selection, pickerKey, plantOptions, shedCapacities, disabledCropSelection);
                        return installer.Inspect(path);
                    });
                    SetInstalled(updated);
                    if (updated.RequiresUpgrade || !SelectionMatches(updated, selection, pickerKey) ||
                        (featureBoxes.ContainsKey(ConstructionMarkerBufferFeature) &&
                         updated.ConstructionMarkerBufferPreference != selection.Contains(ConstructionMarkerBufferFeature)) ||
                        (featureBoxes.ContainsKey(PlantOptions.SprinklerAutoFertilize) &&
                         updated.SprinklerAutoFertilizePreference != selection.Contains(PlantOptions.SprinklerAutoFertilize)) ||
                        (plantOptions != null && !plantOptions.SameAs(updated.PlantPreference)) ||
                        (shedCapacities != null && !shedCapacities.SameAs(updated.ShedCapacityPreference)) ||
                        !PatchInstaller.SameCropSelection(disabledCropSelection, updated.DisabledCropSelection))
                        throw new IOException("实际启用的补丁与所选项目不一致。请复查当前目录。");
                    SetStatus(preferencesOnly ? "已保存补丁设置。" :
                        selection.Length == 0 ? "已恢复应用前的版本。" : "已应用，可从 Steam 正常启动。", false);
                }
                catch (Exception exception)
                {
                    failure = exception;
                }
                if (failure != null)
                {
                    try
                    {
                        SetInstalled(await Task.Run(() => installer.Inspect(path)));
                    }
                    catch (Exception)
                    {
                        SetInstalled(null);
                    }
                    ShowProblem(failure, true);
                }
            }
            finally
            {
                SetBusy(false);
            }
        }

        private IEnumerable<string> ReadSelection()
        {
            bool useDispatch = DispatchOptionsEnabled;
            bool useCropManagement = CropManagementEnabled;
            bool useSearchProtection = IsFeatureChecked(PlantOptions.SearchProtection);
            foreach (var item in featureBoxes.Where(item =>
                item.Value.Checked && (!IsDispatchFeature(item.Key) || useDispatch) &&
                (!PlantOptions.IsCropManagementFeature(item.Key) || useCropManagement) &&
                (!PlantOptions.IsSearchCategory(item.Key) || useSearchProtection)))
                yield return SelectedFeatureId(item.Key);
            if (useDispatch && SelectedCapacityMode != null)
                yield return SelectedCapacityMode;
        }

        private bool IsFeatureChecked(string id)
        {
            CheckBox check;
            return featureBoxes.TryGetValue(id, out check) && check.Checked;
        }

        private PlantOptions ReadPlantOptions()
        {
            if (!featureBoxes.ContainsKey(PlantOptions.SearchProtection))
                return null;
            return new PlantOptions(CropManagementEnabled && IsFeatureChecked(PlantOptions.AutoReplant),
                CropManagementEnabled && IsFeatureChecked(PlantOptions.SearchProtection), PlantOptions.ReadCategories(IsFeatureChecked));
        }

        private string SelectedFeatureId(string id)
        {
            return PlantOptions.IsGathererMode(id) ? gathererModes[gathererMultiplier.SelectedIndex] : id;
        }

        private string[] ReadDisabledCropSelection()
        {
            return CropManagementEnabled ? null : featureBoxes.Where(item =>
                item.Value.Checked && PlantOptions.IsCropManagementFeature(item.Key))
                .Select(item => SelectedFeatureId(item.Key)).ToArray();
        }

        private ShedCapacities ReadShedCapacities()
        {
            if (shedCapacityFields == null || shedCapacityFields.Any(field => field == null))
                return null;
            var values = new int[shedCapacityFields.Length];
            for (int index = 0; index < values.Length; index++)
            {
                if (!Int32.TryParse(shedCapacityFields[index].Text, out values[index]) || !ShedCapacities.IsValid(values[index]))
                    return null;
            }
            return new ShedCapacities(values[0], values[1], values[2]);
        }

        private string SelectedCapacityMode {
            get {
                if (PreferredCapacitySelected)
                    return PatchCatalog.LongTruckFleet;
                return capacityPicker == null || capacityPicker.SelectedIndex < 0
                    ? null : fixedCapacityModes[capacityPicker.SelectedIndex];
            }
        }

        private int SelectedMapObjectPickerKey {
            get {
                return mapObjectPickerShortcut == null || mapObjectPickerShortcut.SelectedIndex < 0
                    ? PatchCatalog.DefaultMapObjectPickerKey
                    : PatchCatalog.MapObjectPickerKeys[mapObjectPickerShortcut.SelectedIndex];
            }
        }

        private static bool SelectionMatches(InstallStatus status, IEnumerable<string> selection, int pickerKey)
        {
            return status.Enabled.SetEquals(selection) && (!status.Enabled.Contains(PatchCatalog.MapObjectPicker) ||
                status.MapObjectPickerKey == pickerKey);
        }

        private bool PreferredCapacitySelected { get { return preferredCapacity != null && preferredCapacity.Checked; } }
        private bool DispatchOptionsEnabled { get { return dispatchToggle == null || dispatchToggle.Checked; } }
        private bool CropManagementEnabled { get { return cropManagementToggle == null || cropManagementToggle.Checked; } }
        private bool ShedCapacityFieldsEnabled { get { return shedCapacityFields != null && CropManagementEnabled &&
            IsFeatureChecked(PlantOptions.FertilizerShedCapacity2000); } }

        private void SelectAllCompatibleFeatures()
        {
            if (busy || currentStatus == null)
                return;
            if (dispatchToggle != null)
                dispatchToggle.Checked = true;
            if (cropManagementToggle != null)
                cropManagementToggle.Checked = true;
            CheckBox plantSearch;
            if (featureBoxes.TryGetValue(PlantOptions.SearchProtection, out plantSearch))
                plantSearch.Checked = true;
            foreach (var check in featureBoxes.Values.Where(item => item.Enabled))
                check.Checked = true;
        }

        private void SetInstalled(InstallStatus status)
        {
            currentStatus = status;
            bool firstApplication = status != null && !status.HasBackup && status.Enabled.Count == 0;
            bool dispatchConfigured = status != null && status.Enabled.Any(IsDispatchFeature);
            int fixedMode = status == null ? -1 :
                Array.FindIndex(fixedCapacityModes, id => id != null && status.Enabled.Contains(id));
            bool keepUnselectedCapacity = dispatchConfigured && !status.Enabled.Any(PatchCatalog.IsTruckModeChoice);
            bool preferCapacity = preferredCapacity != null && fixedMode < 0 && !keepUnselectedCapacity;
            var plantOptions = status == null ? null : status.RequiresUpgrade
                ? PlantOptions.FromSelection(status.Enabled, status.PlantPreference) : PlantOptions.ForDisplay(status);
            var dormantCrops = status == null ? null : status.DisabledCropSelection;
            int installedMultiplier = status == null ? -1 : Array.FindIndex(gathererModes,
                id => dormantCrops == null ? status.Enabled.Contains(id) : dormantCrops.Contains(id));
            if (gathererMultiplier != null)
                gathererMultiplier.SelectedIndex = Math.Max(0, installedMultiplier);
            if (cropManagementToggle != null)
                cropManagementToggle.Checked = status != null && dormantCrops == null;
            foreach (var item in featureBoxes)
                item.Value.Checked = dormantCrops != null && PlantOptions.IsCropManagementFeature(item.Key)
                    ? PlantOptions.IsGathererMode(item.Key) ? installedMultiplier >= 0 : dormantCrops.Contains(item.Key)
                    : PlantOptions.IsPlantFeature(item.Key)
                    ? plantOptions != null && plantOptions.IsChecked(item.Key)
                    : PlantOptions.IsGathererMode(item.Key) ? installedMultiplier >= 0
                    : status != null &&
                        (status.Enabled.Contains(item.Key) ||
                         (item.Key == DispatchConsoleFeature && (firstApplication || preferCapacity)) ||
                         (item.Key == BalancedPickupFeature && !dispatchConfigured) ||
                         (item.Key == ConstructionMarkerBufferFeature && status.ConstructionMarkerBufferPreference != false) ||
                         (item.Key == PlantOptions.SprinklerAutoFertilize && !status.RequiresUpgrade &&
                          status.SprinklerAutoFertilizePreference != false));
            if (shedCapacityFields != null)
            {
                var limits = status == null ? ShedCapacities.Default : status.ShedCapacityPreference ?? ShedCapacities.Default;
                for (int index = 0; index < shedCapacityFields.Length; index++)
                {
                    shedCapacityFields[index].Value = limits[index];
                    shedCapacityFields[index].Text = limits[index].ToString();
                }
            }
            if (mapObjectPickerShortcut != null)
            {
                var installedKey = status == null ? PatchCatalog.DefaultMapObjectPickerKey : status.MapObjectPickerKey;
                mapObjectPickerShortcut.SelectedIndex = Array.IndexOf(PatchCatalog.MapObjectPickerKeys, installedKey);
            }
            if (capacityPicker != null)
                capacityPicker.SelectedIndex = keepUnselectedCapacity ? -1 : Math.Max(fixedMode, 0);
            if (preferredCapacity != null)
            {
                if (preferCapacity)
                    preferredCapacity.Checked = true;
                else
                    fixedCapacity.Checked = true;
            }
            if (dispatchToggle != null)
                dispatchToggle.Checked = dispatchConfigured || firstApplication &&
                    (featureBoxes.ContainsKey(DispatchConsoleFeature) || featureBoxes.ContainsKey(BalancedPickupFeature));
            UpdateStaffMoraleHelp();
            UpdateButtons();
        }

        private void UpdateStaffMoraleHelp()
        {
            if (staffMoraleHelp == null)
                return;
            bool blocked = currentStatus != null && currentStatus.HasTyrStaffMorale;
            staffMoraleHelp.Text = ManagerLanguage.Translate(blocked ? PatchCatalog.StaffMoraleConflict : StaffMoraleDescription);
            staffMoraleHelp.ForeColor = blocked ? Error : Muted;
            featureBoxes[PatchCatalog.StaffMoraleFeature].AccessibleDescription = staffMoraleHelp.Text;
        }

        private void DescribeInstalled()
        {
            if (currentStatus != null)
            {
                var count = currentStatus.Enabled.Count(id => !PlantOptions.IsSearchCategory(id));
                if (currentStatus.RequiresUpgrade)
                    SetStatus("检测到旧版补丁。点击「应用」保留现有勾选并移除已停用的项目。", false);
                else if (count == 0)
                    SetStatus("{0}，未启用补丁", false, currentStatus.BaseName);
                else
                    SetStatus("{0}，已启用 {1} 项补丁", false, currentStatus.BaseName, count);
            }
        }

        private void SetBusy(bool value)
        {
            busy = value;
            UseWaitCursor = value;
            UpdateButtons();
        }

        private bool HasPendingOptOut(string id, bool? preference)
        {
            CheckBox check;
            return preference != false && featureBoxes.TryGetValue(id, out check) && !check.Checked;
        }

        private void UpdateButtons()
        {
            var ready = !busy && currentStatus != null;
            bool useDispatch = DispatchOptionsEnabled;
            bool useCropManagement = CropManagementEnabled;
            bool useSearchProtection = IsFeatureChecked(PlantOptions.SearchProtection);
            if (dispatchToggle != null)
                dispatchToggle.Enabled = ready;
            if (cropManagementToggle != null)
                cropManagementToggle.Enabled = ready;
            foreach (var item in featureBoxes)
                item.Value.Enabled = ready &&
                    (item.Key != PatchCatalog.StaffMoraleFeature || !currentStatus.HasTyrStaffMorale) &&
                    (!IsDispatchFeature(item.Key) || useDispatch) &&
                    (!PlantOptions.IsCropManagementFeature(item.Key) || useCropManagement) &&
                    (!PlantOptions.IsSearchCategory(item.Key) || useSearchProtection);
            if (preferredCapacity != null)
            {
                preferredCapacity.Enabled = ready && useDispatch;
                fixedCapacity.Enabled = ready && useDispatch;
            }
            if (capacityPicker != null)
                capacityPicker.Enabled = ready && useDispatch && !PreferredCapacitySelected;
            if (mapObjectPickerShortcut != null)
                mapObjectPickerShortcut.Enabled = ready && featureBoxes[PatchCatalog.MapObjectPicker].Checked;
            if (gathererMultiplier != null)
                gathererMultiplier.Enabled = ready && useCropManagement && IsFeatureChecked(gathererModes[0]);
            if (shedCapacityFields != null)
                foreach (var field in shedCapacityFields.Where(field => field != null))
                    field.Enabled = ready && ShedCapacityFieldsEnabled;
            selectAllButton.Enabled = ready;
            detectButton.Enabled = !busy;
            browseButton.Enabled = !busy;
            refreshLink.Enabled = !busy && !String.IsNullOrWhiteSpace(directoryBox.Text);
            bool optOutPending = ready &&
                (HasPendingOptOut(ConstructionMarkerBufferFeature, currentStatus.ConstructionMarkerBufferPreference) ||
                 HasPendingOptOut(PlantOptions.SprinklerAutoFertilize, currentStatus.SprinklerAutoFertilizePreference));
            var plantOptions = ReadPlantOptions();
            bool plantSettingsChanged = ready && plantOptions != null &&
                !plantOptions.SameAs(currentStatus.PlantPreference);
            var shedCapacities = ReadShedCapacities();
            bool capacityChanged = ready && shedCapacities != null && !shedCapacities.SameAs(currentStatus.ShedCapacityPreference);
            bool cropSelectionChanged = ready && !PatchInstaller.SameCropSelection(
                ReadDisabledCropSelection(), currentStatus.DisabledCropSelection);
            applyButton.Enabled = ready && (!ShedCapacityFieldsEnabled || shedCapacities != null) && (currentStatus.RequiresUpgrade ||
                !SelectionMatches(currentStatus, ReadSelection(), SelectedMapObjectPickerKey) || optOutPending ||
                plantSettingsChanged || capacityChanged || cropSelectionChanged);
            applyButton.BackColor = applyButton.Enabled ? Accent : DisabledAccent;
            applyButton.FlatAppearance.BorderColor = applyButton.BackColor;
            restoreButton.Enabled = ready && currentStatus.HasBackup &&
                (currentStatus.Enabled.Count > 0 || currentStatus.RequiresUpgrade);
            UpdateSetup();
        }

        private void SetStatus(string message, bool error, params object[] arguments)
        {
            lastFailure = null;
            statusMessage = message;
            statusArguments = arguments;
            statusLabel.ForeColor = error ? Error : Muted;
            UpdateStatusText();
        }

        private void UpdateStatusText()
        {
            var translatedArguments = statusArguments.Select(value => value is string
                ? ManagerLanguage.Translate((string)value) : value).ToArray();
            statusLabel.Text = statusMessage == LockedFileMessage && ManagerLanguage.IsEnglish
                ? "File in use. Close the game and other managers, wait for Steam updates to finish, then recheck before retrying."
                : ManagerLanguage.Translate(statusMessage, translatedArguments);
            if (applyButton != null && SetupCode() == "pending")
                statusLabel.Text = Local("点击「应用」保存更改，或复查以撤销未应用的更改。", "Apply to save changes, or recheck to discard edits.");
            statusLabel.AccessibleDescription = statusLabel.Text;
        }

        private void ShowProblem(Exception exception, bool showDialog)
        {
            int code = exception.HResult & 0xffff;
            bool locked = exception is IOException && (code == 32 || code == 33);
            SetStatus(locked ? LockedFileMessage : exception.Message, true);
            lastFailure = exception.GetType().Name + " 0x" + exception.HResult.ToString("X8");
            UpdateSetup();
            if (showDialog)
                MessageBox.Show(this, statusLabel.Text, ManagerLanguage.Translate("补丁操作未完成"),
                    MessageBoxButtons.OK, MessageBoxIcon.Warning);
        }
    }
}
