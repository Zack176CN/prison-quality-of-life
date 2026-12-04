using System;
using System.Collections.Generic;
using System.Drawing;
using System.Linq;
using System.Windows.Forms;

namespace PrisonQoL
{
    internal sealed partial class MainForm
    {
        private static readonly Color NavigationSurface = Color.FromArgb(239, 244, 244);
        private static readonly Color SelectedSurface = Color.FromArgb(216, 237, 233);
        private static readonly Color Rule = Color.FromArgb(224, 232, 233);
        private readonly Dictionary<string, Panel> featurePages = new Dictionary<string, Panel>(StringComparer.Ordinal);
        private readonly Dictionary<string, Button> navigationButtons = new Dictionary<string, Button>(StringComparer.Ordinal);
        private readonly Dictionary<string, string> pageTitles = new Dictionary<string, string>(StringComparer.Ordinal);
        private readonly List<Image> managedImages = new List<Image>();
        private Label featurePageHeading;
        private string activePage;

        private Image FeatureIcon(string key, int size, Color color)
        {
            Image image = ManagerIcons.Create(key, size, color);
            managedImages.Add(image);
            return image;
        }

        private Control CreateFeatureWorkspace()
        {
            var workspace = new TableLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, ColumnCount = 2, RowCount = 1,
                BackColor = Surface
            };
            workspace.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 150F));
            workspace.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            workspace.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            var navigationSurface = new Panel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, BackColor = NavigationSurface, AutoScroll = true
            };
            var navigation = new TableLayoutPanel {
                ColumnCount = 1, Dock = DockStyle.Top, AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink,
                Margin = Padding.Empty, Padding = new Padding(7, 7, 7, 5),
                GrowStyle = TableLayoutPanelGrowStyle.AddRows
            };
            navigation.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            navigationSurface.Controls.Add(navigation);
            var pages = new Panel { Dock = DockStyle.Fill, Margin = Padding.Empty, BackColor = Surface };

            var features = installer.FeatureIds.ToArray();
            AppendFeatureRow(navigation, new Label {
                Text = "体验优化", ForeColor = Muted, Margin = new Padding(9, 0, 0, 0),
                TextAlign = ContentAlignment.MiddleLeft, Dock = DockStyle.Fill
            }, 24F);
            AddFeaturePage(pages, navigation, "experience", "常用功能", layout => {
                foreach (string id in features.Where(id => !IsRepairFeature(id) && !IsDispatchFeature(id) &&
                        !PlantOptions.IsCropManagementFeature(id) && !IsPerformanceFeature(id) && id != PatchCatalog.CheatsPanel))
                    AddFeature(layout, id);
            });
            if (features.Any(IsDispatchFeature))
                AddFeaturePage(pages, navigation, "truck", "出货调度", AddDispatchGroup);
            if (features.Any(PlantOptions.IsCropManagementFeature))
                AddFeaturePage(pages, navigation, "crops", "作物管理", layout => AddCropManagementGroup(layout, features));
            var performance = features.Where(IsPerformanceFeature).ToArray();
            if (performance.Length != 0)
                AddFeaturePage(pages, navigation, "performance", "性能优化", layout => {
                    foreach (string id in performance) AddFeature(layout, id);
                });
            var repairs = features.Where(IsRepairFeature).ToArray();
            if (repairs.Length != 0)
            {
                AppendFeatureRow(navigation, new Panel {
                    Dock = DockStyle.Fill, Margin = new Padding(8, 5, 8, 4), BackColor = Rule
                }, 10F);
                AddFeaturePage(pages, navigation, "repairs", "补丁修复", layout => {
                    foreach (string id in repairs) AddFeature(layout, id);
                });
            }
            if (features.Contains(PatchCatalog.CheatsPanel))
                AddFeaturePage(pages, navigation, "cheats", "作弊", layout => AddFeature(layout, PatchCatalog.CheatsPanel));
            workspace.Controls.Add(navigationSurface, 0, 0);
            workspace.Controls.Add(pages, 1, 0);
            ShowFeaturePage("experience");
            return workspace;
        }

        private void AddFeaturePage(Panel pages, TableLayoutPanel navigation, string key, string title,
                                    Action<TableLayoutPanel> populate)
        {
            var page = new Panel {
                Name = "page-" + key, AccessibleName = title, Dock = DockStyle.Fill,
                BackColor = Surface, Margin = Padding.Empty, AutoScroll = true, Visible = false
            };
            var layout = new TableLayoutPanel {
                Dock = DockStyle.Top, ColumnCount = 1, AutoSize = true, AutoSizeMode = AutoSizeMode.GrowAndShrink,
                Margin = Padding.Empty, Padding = new Padding(20, 5, 18, 8),
                GrowStyle = TableLayoutPanelGrowStyle.AddRows
            };
            layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            populate(layout);
            page.Controls.Add(layout);
            pages.Controls.Add(page);

            var button = CreateButton(title, false, key);
            button.Name = "nav-" + key;
            button.Dock = DockStyle.Fill;
            button.TextAlign = ContentAlignment.MiddleLeft;
            button.Padding = new Padding(8, 0, 3, 0);
            button.Margin = new Padding(0, 1, 0, 1);
            button.FlatAppearance.BorderSize = 0;
            button.Click += (sender, args) => ShowFeaturePage(key);
            AppendFeatureRow(navigation, button, 32F);
            navigationButtons.Add(key, button);
            featurePages.Add(key, page);
            pageTitles.Add(key, title);
        }

        private void ShowFeaturePage(string key)
        {
            var target = featurePages[key];
            foreach (var item in featurePages)
                item.Value.Visible = item.Value == target;
            target.BringToFront();
            activePage = key;
            foreach (var item in navigationButtons)
            {
                bool selected = item.Key == key;
                item.Value.BackColor = selected ? SelectedSurface : NavigationSurface;
                item.Value.ForeColor = selected ? Accent : Ink;
                item.Value.FlatAppearance.MouseOverBackColor = SelectedSurface;
                item.Value.FlatAppearance.MouseDownBackColor = SelectedSurface;
            }
            UpdateFeaturePageHeading();
        }

        private void UpdateFeaturePageHeading()
        {
            if (featurePageHeading != null && activePage != null)
                featurePageHeading.Text = ManagerLanguage.Translate(pageTitles[activePage]);
        }

        private Control CreateOptionHeader(Control option, string key, string icon = null)
        {
            var header = new TableLayoutPanel {
                Dock = DockStyle.Fill, Margin = Padding.Empty, ColumnCount = 3, RowCount = 1
            };
            header.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 27F));
            header.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
            header.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute, 79F));
            header.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
            header.Controls.Add(new PictureBox {
                Dock = DockStyle.Fill, Margin = new Padding(0, 0, 5, 0), SizeMode = PictureBoxSizeMode.CenterImage,
                Image = FeatureIcon(icon ?? key, 17, Accent)
            }, 0, 0);
            header.Controls.Add(option, 1, 0);
            var details = CreateDetailsButton(key, () => option.Text);
            details.Margin = new Padding(4, 2, 0, 2);
            header.Controls.Add(details, 2, 0);
            return header;
        }

        private Button CreateDetailsButton(string key, Func<string> title, string caption = "详情")
        {
            var details = CreateButton(caption, false, "details");
            details.Name = "help-" + key;
            details.Dock = DockStyle.Fill;
            details.FlatAppearance.BorderSize = 0;
            details.ForeColor = Accent;
            details.Click += (sender, args) => ShowFeatureHelp(key, title());
            return details;
        }

        private void ShowFeatureHelp(string key, string title)
        {
            string text = FeatureHelp.Get(key, ManagerLanguage.IsEnglish);
            if (String.IsNullOrWhiteSpace(text))
                return;
            using (var dialog = new Form {
                Name = "feature-help", Text = ManagerLanguage.Translate("功能说明"), Icon = Icon,
                StartPosition = FormStartPosition.CenterParent, ShowInTaskbar = false,
                MinimizeBox = false, MaximizeBox = false, BackColor = Surface, ForeColor = Ink,
                Font = Font, ClientSize = new Size(610, 310), MinimumSize = new Size(440, 260),
                AutoScaleMode = AutoScaleMode.Dpi, AutoScaleDimensions = new SizeF(96, 96)
            })
            {
                var layout = new TableLayoutPanel {
                    Dock = DockStyle.Fill, ColumnCount = 1, RowCount = 3, Padding = new Padding(21, 15, 20, 12)
                };
                layout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
                layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 51F));
                layout.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
                layout.RowStyles.Add(new RowStyle(SizeType.Absolute, 38F));
                using (var titleFont = new Font(Font.FontFamily, 13F, FontStyle.Bold))
                using (var bodyFont = new Font(Font.FontFamily, 10F))
                {
                    layout.Controls.Add(new Label {
                        Text = title, Font = titleFont, Dock = DockStyle.Fill,
                        TextAlign = ContentAlignment.MiddleLeft, Margin = new Padding(0, 0, 0, 4)
                    }, 0, 0);
                    var body = new RichTextBox {
                        Name = "help-body", AccessibleName = title, ReadOnly = true, Dock = DockStyle.Fill,
                        BorderStyle = BorderStyle.None, ScrollBars = RichTextBoxScrollBars.Vertical,
                        DetectUrls = false, BackColor = Surface, ForeColor = Ink, Font = bodyFont,
                        Margin = new Padding(0, 4, 0, 5), Text = text
                    };
                    layout.Controls.Add(body, 0, 1);
                    var close = CreateButton(ManagerLanguage.Translate("关闭"), false);
                    close.Name = "help-close";
                    close.Anchor = AnchorStyles.Right | AnchorStyles.Bottom;
                    close.Size = new Size(92, 31);
                    close.Margin = Padding.Empty;
                    close.DialogResult = DialogResult.OK;
                    layout.Controls.Add(close, 0, 2);
                    dialog.Controls.Add(layout);
                    dialog.CancelButton = close;
                    dialog.AcceptButton = close;
                    dialog.ActiveControl = body;
                    dialog.ShowDialog(this);
                }
            }
        }
    }
}
