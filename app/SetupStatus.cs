using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Text;
using System.Windows.Forms;

namespace PrisonQoL
{
    internal sealed partial class MainForm
    {
        private const string LockedFileMessage = "文件被占用。退出游戏和其他管理器，等 Steam 更新结束，复查当前目录后再试。";
        private string lastFailure;
        private readonly Label setupHint;
        private readonly Button setupButton;
        private static readonly string ManagerVersion = typeof(MainForm).Assembly.GetName().Version.ToString(3);

        private static string Local(string chinese, string english)
        {
            return ManagerLanguage.IsEnglish ? english : chinese;
        }

        // The 1.6.22 manager uses exactly the 1.6.21 game payload. A matching
        // game file proves compatibility, not which manager last wrote it.
        private string SetupCode()
        {
            if (busy) return "checking";
            if (currentStatus == null) return "unverified";
            if (statusLabel.ForeColor == Error) return "failed";
            if (ShedCapacityFieldsEnabled && ReadShedCapacities() == null) return "invalid";
            if (currentStatus.RequiresUpgrade) return "upgrade";
            if (currentStatus.Enabled.Count == 0) return "clean";
            if (applyButton.Enabled) return "pending";
            return "verified";
        }

        private string SetupSummary()
        {
            switch (SetupCode())
            {
                case "checking": return Local("正在核对游戏文件…", "Checking game files…");
                case "failed": return Local("操作未完成，请复查目录。", "Action failed. Recheck the game folder.");
                case "unverified": return Local("未验证游戏文件，请选择游戏目录。", "Choose a supported game folder.");
                case "invalid": return Local("请检查小屋容量，范围为 1–5000。", "Check shed limits (1–5000).");
                case "upgrade": return Local("发现旧补丁，请核对选项后重新应用。", "Older patches found. Review and reapply.");
                case "clean": return Local("尚未应用。退出游戏 → 勾选功能 → 应用。", "Not applied. Quit game → Select features → Apply.");
                case "pending": return Local("已识别安装，有更改待应用。", "Installed. Review pending changes.");
                default: return Local("已验证，可从 Steam 启动。", "Verified. Launch from Steam.");
            }
        }

        private void UpdateSetup()
        {
            if (setupButton == null || applyButton == null) return;
            setupButton.Enabled = !busy;
            setupButton.Text = Local("状态与诊断", "Status && report");
            UpdateStatusText();
            setupHint.Text = "v" + ManagerVersion + "   /   " + SetupSummary();
            setupHint.AccessibleDescription = setupHint.Text;
            setupHint.ForeColor = !busy && currentStatus == null ? Error : Accent;
        }

        private string FeatureLabel(string id)
        {
            if (PlantOptions.IsGathererMode(id)) return Local("收集器箱位 ", "Collector slots ") + (Array.IndexOf(PlantOptions.GathererModes, id) + 2) + "×";
            if (id == PatchCatalog.LongTruckFleet) return Local("调度台设置车长", "Capacity at the console");
            CheckBox check;
            if (featureBoxes.TryGetValue(id, out check) && check.Text.Length > 0) return check.Text;
            if (PatchCatalog.IsTruckCapacityChoice(id)) return ManagerLanguage.Translate(DescribeCapacityMode(id));
            return id;
        }

        private string SetupDetails()
        {
            var s = new StringBuilder();
            s.AppendLine(SetupSummary()).AppendLine();
            if (currentStatus == null)
            {
                s.AppendLine(Local("在 Steam 库右键游戏 → 管理 → 浏览本地文件。把含 Prison Architect64.exe 的文件夹拖入管理器，点击「复查当前目录」。",
                    "Steam Library → right-click the game → Manage → Browse local files. Drag the folder containing Prison Architect64.exe into the manager and recheck."));
                s.AppendLine(Local("支持 Windows Steam x64 10630057 和兼容的 Tyr 1.5.0 配置。无法识别时先保留备份，核对版本和其他补丁。", "Windows Steam x64 10630057 and compatible Tyr 1.5.0 configurations only. Keep your backups and check other patches."));
                s.AppendLine().AppendLine(statusLabel.Text);
                return s.ToString();
            }
            if (lastFailure != null) s.AppendLine(statusLabel.Text).AppendLine();
            s.AppendLine(Local("游戏　", "Game  ") + ManagerLanguage.Translate(currentStatus.BaseName));
            s.AppendLine(currentStatus.HasBackup ? Local("原文件备份已验证。请保留 Prison QoL Backup。", "Original verified. Keep Prison QoL Backup.") :
                Local("首次写入补丁时会备份原文件。请另外备份存档。", "The first patch creates a backup. Back up saves separately."));
            s.AppendLine();
            if (currentStatus.Enabled.Count > 0)
            {
                s.AppendLine(currentStatus.RequiresUpgrade ? Local("旧版识别到的选项", "Detected legacy options") :
                    Local("游戏文件中已应用的功能", "Applied in the game file"));
                foreach (string id in currentStatus.Enabled.Where(x => !PlantOptions.IsSearchCategory(x)).OrderBy(x => x, StringComparer.Ordinal))
                {
                    s.Append("  •  " + FeatureLabel(id));
                    if (id == PlantOptions.SearchProtection)
                        s.Append(" (" + String.Join(", ", PlantOptions.SearchCategoryIds.Where(currentStatus.Enabled.Contains).Select(FeatureLabel)) + ")");
                    s.AppendLine();
                }
                s.AppendLine();
            }
            s.AppendLine(Local("首次使用与更新", "Install and update"));
            s.AppendLine(Local("1. 先备份存档，保存退出游戏。核对主窗口的游戏目录。", "1. Back up your save, quit the game and verify the folder."));
            s.AppendLine(Local("2. 勾选所需功能并点「应用」。只下载或在游戏里勾选模组不会安装补丁。", "2. Select features and click Apply. Subscribing or enabling the mod alone does not install patches."));
            s.AppendLine(Local("3. 更新后用新版管理器复查。有升级提示时重新应用，已验证且选项不变时可直接启动。", "3. Recheck with the updated manager. Reapply when prompted. Verified installs with no changes can launch directly."));
            s.AppendLine(Local("4. 从 Steam 启动。可在模组页核对下载版本，实际安装以管理器复查为准。", "4. Start through Steam. The Mods page shows the download version. Recheck in this manager to verify installation."));
            if (currentStatus.Enabled.Contains(PatchCatalog.CheatsPanel))
                s.AppendLine(Local("载入监狱后点地图下方「作弊」，按 F3 测试搜索。", "Load a prison, open Cheats below the map and try F3."));
            if (currentStatus.Enabled.Contains(PatchCatalog.MapObjectPicker))
                s.AppendLine(Local("指向已建家具并按取样键，检查是否选中同款物件。", "Use your pick key on installed furniture and check the build selection."));
            if (currentStatus.Enabled.Contains(DispatchConsoleFeature))
                s.AppendLine(Local("在「物品」中查找「出货调度台」。", "Find the dispatch console in Objects."));
            s.AppendLine().AppendLine(Local("退订前请完成相关施工，等加派货车离场，保存退出，点「恢复原文件」并复查。还原不会撤销存档中的操作。", "Before unsubscribing, finish related jobs, wait for extra trucks to leave, save, quit, restore the original and recheck. Save changes remain."));
            return s.ToString();
        }

        // Only export explicitly selected fields. Never copy path-bearing UI
        // text, exception messages, save contents or account information.
        private string DiagnosticReport()
        {
            var lines = new List<string> {
                "Prison QoL " + ManagerVersion, "State = " + SetupCode(),
                "Game file found = " + (!String.IsNullOrWhiteSpace(directoryBox.Text) && File.Exists(Path.Combine(directoryBox.Text, "Prison Architect64.exe"))).ToString(),
                "Apply available = " + applyButton.Enabled.ToString()
            };
            if (lastFailure != null) lines.Add("Error = " + lastFailure);
            if (currentStatus != null)
            {
                lines.Add("Build = " + currentStatus.BaseName);
                lines.Add("Backup verified = " + currentStatus.HasBackup.ToString());
                lines.Add("Requires upgrade = " + currentStatus.RequiresUpgrade.ToString());
                lines.Add("Tyr staff morale = " + currentStatus.HasTyrStaffMorale.ToString());
                lines.Add("Detected = " + String.Join(", ", currentStatus.Enabled.OrderBy(x => x, StringComparer.Ordinal)));
                lines.Add("Selected = " + String.Join(", ", ReadSelection().OrderBy(x => x, StringComparer.Ordinal)));
            }
            return String.Join(Environment.NewLine, lines);
        }

        private void ShowSetupStatus()
        {
            if (busy) return;
            using (var dialog = new Form {
                Text = Local("安装状态与诊断", "Installation status") + "   /   Prison QoL " + ManagerVersion,
                StartPosition = FormStartPosition.CenterParent, ShowInTaskbar = false, MinimizeBox = false,
                ClientSize = new Size(648, 506), MinimumSize = new Size(505, 330), BackColor = BackColor,
                AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96, 96), Font = Font,
                Padding = new Padding(16), Icon = Icon
            })
            {
                var grid = new TableLayoutPanel { Dock = DockStyle.Fill, RowCount = 3, ColumnCount = 1 };
                grid.RowStyles.Add(new RowStyle(SizeType.Percent, 100));
                grid.RowStyles.Add(new RowStyle(SizeType.Absolute, 50));
                grid.RowStyles.Add(new RowStyle(SizeType.Absolute, 40));
                var detail = new TextBox { Multiline = true, ReadOnly = true, ScrollBars = ScrollBars.Vertical, Dock = DockStyle.Fill,
                    Font = new Font(Font.FontFamily, 10F), BackColor = Surface, ForeColor = Ink, Text = SetupDetails(),
                    AccessibleName = dialog.Text };
                grid.Controls.Add(detail, 0, 0);
                var privacy = new Label { Dock = DockStyle.Fill, ForeColor = Muted, TextAlign = ContentAlignment.MiddleLeft,
                    Text = Local("诊断仅另存到本机，包含版本、检测状态和功能编号。不会上传，也不含路径、账号或存档。", "Local report only. Includes version, checks and feature IDs. No uploads, paths, accounts or saves.") };
                grid.Controls.Add(privacy, 0, 1);
                var actions = new FlowLayoutPanel { Dock = DockStyle.Fill, Margin = Padding.Empty, FlowDirection = FlowDirection.RightToLeft };
                var done = CreateButton(Local("关闭", "Close"), true);
                done.Size = new Size(86, 32);
                done.DialogResult = DialogResult.Cancel;
                dialog.CancelButton = done;
                var export = CreateButton(Local("导出诊断…", "Save report…"), false);
                export.Size = new Size(132, 32);
                export.Click += (sender, args) => {
                    using (var file = new SaveFileDialog { Filter = "TXT|*.txt", FileName = "Prison-QoL-" + ManagerVersion + ".txt",
                        DefaultExt = "txt", RestoreDirectory = true, OverwritePrompt = true })
                    {
                        if (file.ShowDialog(dialog) != DialogResult.OK) return;
                        try { File.WriteAllText(file.FileName, DiagnosticReport(), new UTF8Encoding(true)); }
                        catch (Exception error) { MessageBox.Show(dialog, error.Message, dialog.Text, MessageBoxButtons.OK, MessageBoxIcon.Error); }
                    }
                };
                var folder = CreateButton(Local("打开管理器目录", "Manager folder"), false);
                folder.Size = new Size(140, 32);
                folder.Click += (sender, args) => {
                    try { System.Diagnostics.Process.Start(new System.Diagnostics.ProcessStartInfo(
                        AppDomain.CurrentDomain.BaseDirectory) { UseShellExecute = true }); }
                    catch (Exception error) { MessageBox.Show(dialog, error.Message, dialog.Text, MessageBoxButtons.OK, MessageBoxIcon.Error); }
                };
                actions.Controls.AddRange(new Control[] { done, export, folder });
                grid.Controls.Add(actions, 0, 2);
                dialog.Controls.Add(grid);
                dialog.ShowDialog(this);
            }
        }
    }
}
