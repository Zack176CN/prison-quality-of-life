using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;

namespace PrisonQoL
{
    internal static class ManagerIcons
    {
        // The caller owns the bitmap. Size is the requested physical pixel size.
        internal static Bitmap Create(string key, int size, Color color)
        {
            return Render(Resolve(key), size, color, false);
        }

        internal static Bitmap CreateAppIcon(int size)
        {
            return Render("brand", size, Color.White, true);
        }

        private static Bitmap Render(string key, int size, Color color, bool appIcon)
        {
            if (size < 1)
                throw new ArgumentOutOfRangeException("size");

            var bitmap = new Bitmap(size, size, PixelFormat.Format32bppPArgb);
            using (var graphics = Graphics.FromImage(bitmap))
            using (var pen = new Pen(color, appIcon ? 2F : 1.7F))
            {
                graphics.SmoothingMode = SmoothingMode.AntiAlias;
                graphics.PixelOffsetMode = PixelOffsetMode.HighQuality;
                graphics.ScaleTransform(size / 24F, size / 24F);
                pen.StartCap = LineCap.Round;
                pen.EndCap = LineCap.Round;
                pen.LineJoin = LineJoin.Round;
                if (appIcon)
                    DrawAppBackground(graphics);
                Draw(graphics, pen, key);
            }
            return bitmap;
        }

        private static string Resolve(string key)
        {
            string value = (key ?? String.Empty).ToLowerInvariant();
            if (value.StartsWith("autogatherercapacity", StringComparison.Ordinal) ||
                value.StartsWith("truckcapacity", StringComparison.Ordinal))
                return "box";

            switch (value)
            {
                case "build": return "construction";
                case "logistics":
                case "dispatch":
                case "longtruckfleet": return "truck";
                case "farm":
                case "cropmanagement":
                case "plantautoreplant":
                case "cropsearchprotectallotment": return "crops";
                case "cropsearchprotectfield": return "field";
                case "cropsearchprotectflowers": return "flower";
                case "cropsearchprotectfruit": return "fruit";
                case "repair": return "repairs";
                case "gameplay": return "experience";
                case "removetreestumps": return "tree";
                case "doubleclickdoorreplacement": return "door";
                case "cleartreesforconstruction": return "construction";
                case "mapobjectpicker": return "picker";
                case "pinyinsearch": return "search";
                case "rightclickdeselect": return "deselect";
                case "staffoverviewhud": return "staff";
                case "gangdeploymentcategories": return "groups";
                case "cheatspanel": return "cheats";
                case "reformprogramprogress":
                case "reformteacherscanoptimization": return "course";
                case "logicbridgesignaloptimization": return "circuit";
                case "autosavetextpaddingoptimization": return "save";
                case "constructionmarkerbuffercleanup": return "layers";
                case "staffdeathmoraledecay": return "heart";
                case "plantsearchprotection": return "shield";
                case "sprinklerautofertilize": return "sprinkler";
                case "fertilizershedcapacity2000": return "shed";
                case "fertilizerbulkpurchase": return "box";
                case "farmautomationinterval": return "clock";
                case "sprinklerseedsowing": return "seed";
                case "farmautomationpriority": return "priority";
                case "balancedpickups": return "balance";
                case "nativeroaddispatch": return "radio";
                case "browse": return "folder";
                case "detect": return "locate";
                case "language": return "globe";
                case "selectall": return "check";
                case "expand": return "chevron";
                default: return value;
            }
        }

        private static void Draw(Graphics g, Pen p, string key)
        {
            switch (key)
            {
                case "brand":
                    Path(g, p, 6, 7, 13.5F, 7, 13.5F, 11, 18, 11, 18, 18.5F, 6, 18.5F, 6, 7);
                    g.DrawLine(p, 10, 10, 10, 18.5F);
                    g.DrawLine(p, 14, 13.5F, 14, 18.5F);
                    g.DrawLine(p, 18.5F, 4, 18.5F, 8);
                    g.DrawLine(p, 16.5F, 6, 20.5F, 6);
                    break;
                case "folder":
                    Path(g, p, 3, 7, 3, 19, 21, 19, 21, 8, 12, 8, 10, 5, 3, 5, 3, 7);
                    g.DrawLine(p, 3, 10, 21, 10);
                    break;
                case "locate":
                    g.DrawEllipse(p, 5.5F, 5.5F, 13, 13);
                    g.DrawEllipse(p, 10, 10, 4, 4);
                    g.DrawLine(p, 12, 3, 12, 7);
                    g.DrawLine(p, 12, 17, 12, 21);
                    g.DrawLine(p, 3, 12, 7, 12);
                    g.DrawLine(p, 17, 12, 21, 12);
                    break;
                case "globe":
                    g.DrawEllipse(p, 3.5F, 3.5F, 17, 17);
                    g.DrawEllipse(p, 8.5F, 3.5F, 7, 17);
                    g.DrawLine(p, 4, 12, 20, 12);
                    break;
                case "apply":
                    Path(g, p, 4, 12, 9.5F, 17.5F, 20, 7);
                    break;
                case "restore":
                    g.DrawArc(p, 4.5F, 4.5F, 15, 15, -140, 283);
                    Path(g, p, 6, 4, 6, 9, 11, 9);
                    break;
                case "refresh":
                    g.DrawArc(p, 5, 5, 14, 14, -158, 138);
                    g.DrawArc(p, 5, 5, 14, 14, 22, 138);
                    Path(g, p, 19, 5, 19, 10, 14, 10);
                    Path(g, p, 5, 19, 5, 14, 10, 14);
                    break;
                case "check":
                    g.DrawRectangle(p, 4, 4, 16, 16);
                    Path(g, p, 7, 12, 10.5F, 15.5F, 17, 9);
                    break;
                case "details":
                    g.DrawRectangle(p, 5, 3, 14, 18);
                    g.DrawLine(p, 8, 8, 16, 8);
                    g.DrawLine(p, 8, 12, 16, 12);
                    g.DrawLine(p, 8, 16, 13, 16);
                    break;
                case "construction":
                    Path(g, p, 4, 19, 12, 11, 9.5F, 8.5F, 13.5F, 4.5F, 16, 4.5F,
                        20, 8.5F, 16.5F, 12, 15, 10.5F, 6, 21, 4, 19);
                    break;
                case "truck":
                    Path(g, p, 4, 17, 3, 17, 3, 6, 14, 6, 14, 17, 14.5F, 17);
                    Path(g, p, 14, 9.5F, 17.5F, 9.5F, 21, 13, 21, 17, 19, 17);
                    g.DrawLine(p, 8.5F, 17, 14.5F, 17);
                    g.DrawEllipse(p, 4.5F, 15, 4, 4);
                    g.DrawEllipse(p, 15, 15, 4, 4);
                    break;
                case "crops":
                    g.DrawLine(p, 12, 19, 12, 11);
                    g.DrawLine(p, 7, 19, 17, 19);
                    g.DrawBezier(p, 12, 15, 6, 15, 4.5F, 10, 4.5F, 8);
                    g.DrawBezier(p, 4.5F, 8, 9, 8, 11, 10.5F, 12, 12);
                    g.DrawBezier(p, 12, 13, 12, 8, 15, 5.5F, 19.5F, 5.5F);
                    g.DrawBezier(p, 19.5F, 5.5F, 19.5F, 10, 16, 13, 12, 13);
                    break;
                case "repairs":
                    Path(g, p, 4.5F, 17.5F, 11, 11, 10.5F, 7, 14, 3.5F, 16, 3.5F, 13.5F, 7.5F,
                        16, 10, 20.5F, 7.5F, 20.5F, 10, 17, 13.5F, 13.5F, 13, 7, 20, 4.5F, 20, 4.5F, 17.5F);
                    break;
                case "cheats":
                    g.DrawEllipse(p, 4, 4, 8, 8);
                    Path(g, p, 11, 11, 20, 20, 20, 16, 17, 16, 17, 13);
                    break;
                case "performance":
                    g.DrawArc(p, 3.5F, 5, 17, 17, 180, 180);
                    g.DrawLine(p, 3.5F, 13.5F, 3.5F, 18);
                    g.DrawLine(p, 20.5F, 13.5F, 20.5F, 18);
                    g.DrawLine(p, 3.5F, 18, 20.5F, 18);
                    g.DrawLine(p, 12, 14.5F, 16.5F, 10);
                    g.DrawEllipse(p, 11, 13.5F, 2, 2);
                    break;
                case "experience":
                    Path(g, p, 9.5F, 4, 11.5F, 9.5F, 17, 11.5F, 11.5F, 13.5F, 9.5F, 19,
                        7.5F, 13.5F, 2.5F, 11.5F, 7.5F, 9.5F, 9.5F, 4);
                    g.DrawLine(p, 18.5F, 3, 18.5F, 8);
                    g.DrawLine(p, 16, 5.5F, 21, 5.5F);
                    break;
                case "info":
                    g.DrawEllipse(p, 3.5F, 3.5F, 17, 17);
                    g.DrawLine(p, 12, 11, 12, 16.5F);
                    g.DrawLine(p, 12, 7.5F, 12, 8);
                    break;
                case "chevron": Path(g, p, 7, 10, 12, 15, 17, 10); break;
                case "collapse": Path(g, p, 7, 14, 12, 9, 17, 14); break;
                case "launch":
                    Path(g, p, 13, 5, 19.5F, 5, 19.5F, 11.5F);
                    g.DrawLine(p, 10, 14.5F, 19.5F, 5);
                    Path(g, p, 9, 6.5F, 4.5F, 6.5F, 4.5F, 19.5F, 17.5F, 19.5F, 17.5F, 15);
                    break;
                case "warning":
                    Path(g, p, 12, 3.5F, 21, 19.5F, 3, 19.5F, 12, 3.5F);
                    g.DrawLine(p, 12, 9, 12, 13.5F);
                    g.DrawLine(p, 12, 16.5F, 12, 16.8F);
                    break;
                case "tree":
                    Path(g, p, 12, 3, 17, 9, 14.5F, 9, 19, 14.5F, 5, 14.5F, 9.5F, 9, 7, 9, 12, 3);
                    g.DrawLine(p, 12, 15, 12, 21);
                    break;
                case "door":
                    Path(g, p, 4.5F, 20, 4.5F, 4, 19.5F, 4, 19.5F, 20, 4.5F, 20);
                    Path(g, p, 8, 20, 8, 7.5F, 15.5F, 6, 15.5F, 20);
                    g.DrawLine(p, 11.5F, 13, 13, 13);
                    break;
                case "picker":
                    Path(g, p, 5, 3.5F, 17, 14, 11.5F, 14, 9, 19, 5, 3.5F);
                    Path(g, p, 17, 4, 17, 8, 21, 8);
                    break;
                case "search":
                    g.DrawEllipse(p, 4, 4, 11.5F, 11.5F);
                    g.DrawLine(p, 13.5F, 13.5F, 20, 20);
                    break;
                case "deselect":
                    g.DrawEllipse(p, 4, 4, 16, 16);
                    g.DrawLine(p, 9, 9, 15, 15);
                    g.DrawLine(p, 15, 9, 9, 15);
                    break;
                case "staff":
                    g.DrawArc(p, 5.5F, 5, 13, 12, 180, 180);
                    g.DrawLine(p, 4, 11, 20, 11);
                    g.DrawLine(p, 12, 5, 12, 9);
                    g.DrawArc(p, 7.5F, 7, 9, 10, 0, 180);
                    g.DrawArc(p, 4.5F, 16, 15, 8, 190, 160);
                    break;
                case "groups":
                    g.DrawEllipse(p, 9.5F, 5, 5, 5);
                    g.DrawArc(p, 7, 11.5F, 10, 10, 180, 180);
                    g.DrawArc(p, 3, 6.5F, 5, 5, 65, 215);
                    g.DrawArc(p, 16, 6.5F, 5, 5, -95, 215);
                    g.DrawArc(p, 2.5F, 12.5F, 7, 8, 180, 100);
                    g.DrawArc(p, 14.5F, 12.5F, 7, 8, 260, 100);
                    break;
                case "course":
                    Path(g, p, 3, 6, 8, 5, 12, 7, 16, 5, 21, 6, 21, 18, 16, 17, 12, 19, 8, 17, 3, 18, 3, 6);
                    g.DrawLine(p, 12, 7, 12, 19);
                    break;
                case "circuit":
                    g.DrawEllipse(p, 3, 9.5F, 5, 5);
                    g.DrawEllipse(p, 16, 3.5F, 5, 5);
                    g.DrawEllipse(p, 16, 15.5F, 5, 5);
                    Path(g, p, 8, 12, 12, 12, 12, 6, 16, 6);
                    Path(g, p, 12, 12, 12, 18, 16, 18);
                    break;
                case "save":
                    Path(g, p, 4, 4, 17, 4, 20, 7, 20, 20, 4, 20, 4, 4);
                    Path(g, p, 8, 4, 8, 10, 16, 10, 16, 4);
                    Path(g, p, 8, 20, 8, 14, 16, 14, 16, 20);
                    break;
                case "layers":
                    Path(g, p, 3, 8.5F, 12, 4, 21, 8.5F, 12, 13, 3, 8.5F);
                    Path(g, p, 3, 12.5F, 12, 17, 21, 12.5F);
                    Path(g, p, 3, 16.5F, 12, 21, 21, 16.5F);
                    break;
                case "heart":
                    g.DrawBezier(p, 12, 20, 9, 17, 4, 13.5F, 4, 9);
                    g.DrawBezier(p, 4, 9, 4, 4, 9, 3, 12, 8);
                    g.DrawBezier(p, 12, 8, 15, 3, 20, 4, 20, 9);
                    g.DrawBezier(p, 20, 9, 20, 13.5F, 15, 17, 12, 20);
                    break;
                case "shield":
                    Path(g, p, 12, 3.5F, 19, 6, 19, 12, 17, 16.5F, 12, 20.5F, 7, 16.5F, 5, 12, 5, 6, 12, 3.5F);
                    Path(g, p, 8.5F, 11.5F, 11, 14, 15.5F, 9.5F);
                    break;
                case "sprinkler":
                    Path(g, p, 8, 20, 8, 16, 12, 16, 12, 11, 15.5F, 11);
                    g.DrawArc(p, 5, 5, 14, 8, 200, 140);
                    g.DrawArc(p, 2.5F, 2.5F, 19, 12, 205, 130);
                    g.DrawLine(p, 5, 20, 19, 20);
                    break;
                case "shed":
                    Path(g, p, 3, 10, 12, 4, 21, 10);
                    Path(g, p, 5, 9, 5, 20, 19, 20, 19, 9);
                    Path(g, p, 9, 20, 9, 13, 15, 13, 15, 20);
                    break;
                case "box":
                    Path(g, p, 5, 8, 12, 4.5F, 19, 8, 19, 16.5F, 12, 20, 5, 16.5F, 5, 8, 12, 11.5F, 19, 8);
                    g.DrawLine(p, 12, 11.5F, 12, 20);
                    g.DrawLine(p, 8.5F, 6.25F, 15.5F, 9.75F);
                    break;
                case "clock":
                    g.DrawEllipse(p, 4, 4, 16, 16);
                    Path(g, p, 12, 7, 12, 12, 15.5F, 14);
                    break;
                case "seed":
                    g.DrawBezier(p, 5, 17.5F, 2.5F, 10, 12, 5.5F, 19, 5);
                    g.DrawBezier(p, 19, 5, 19.5F, 13.5F, 13.5F, 21.5F, 5, 17.5F);
                    g.DrawLine(p, 4, 20, 14.5F, 10);
                    break;
                case "priority":
                    Path(g, p, 5, 11, 12, 4, 19, 11);
                    Path(g, p, 5, 17, 12, 10, 19, 17);
                    break;
                case "balance":
                    Path(g, p, 4, 8, 20, 8, 16, 4);
                    Path(g, p, 20, 16, 4, 16, 8, 20);
                    break;
                case "radio":
                    g.DrawRectangle(p, 6, 8, 12, 12);
                    g.DrawLine(p, 15, 8, 19, 4);
                    g.DrawLine(p, 9, 12, 15, 12);
                    g.DrawLine(p, 9, 16, 11, 16);
                    g.DrawLine(p, 14, 16, 15, 16);
                    break;
                case "field":
                    Path(g, p, 3, 18, 7, 8, 17, 8, 21, 18, 3, 18);
                    g.DrawLine(p, 9, 18, 11, 8);
                    g.DrawLine(p, 15, 18, 13, 8);
                    break;
                case "flower":
                    g.DrawEllipse(p, 10, 8, 4, 4);
                    g.DrawArc(p, 8.5F, 3.5F, 7, 7, 168, 204);
                    g.DrawArc(p, 4.5F, 7.5F, 7, 7, 72, 204);
                    g.DrawArc(p, 12.5F, 7.5F, 7, 7, -95, 204);
                    Path(g, p, 12, 13, 12, 20, 8, 17);
                    break;
                case "fruit":
                    g.DrawBezier(p, 12, 8, 8.5F, 5.5F, 3.5F, 8, 5, 14.5F);
                    g.DrawBezier(p, 5, 14.5F, 6.5F, 20, 9, 21, 12, 19);
                    g.DrawBezier(p, 12, 19, 15, 21, 17.5F, 20, 19, 14.5F);
                    g.DrawBezier(p, 19, 14.5F, 20.5F, 8, 15.5F, 5.5F, 12, 8);
                    g.DrawBezier(p, 12, 8, 11, 4.5F, 13, 4, 16, 3.5F);
                    break;
                default:
                    g.DrawLine(p, 4, 7, 20, 7);
                    g.DrawLine(p, 4, 12, 20, 12);
                    g.DrawLine(p, 4, 17, 20, 17);
                    g.DrawLine(p, 8, 4.5F, 8, 9.5F);
                    g.DrawLine(p, 15.5F, 9.5F, 15.5F, 14.5F);
                    g.DrawLine(p, 10.5F, 14.5F, 10.5F, 19.5F);
                    break;
            }
        }

        private static void DrawAppBackground(Graphics graphics)
        {
            using (var outline = new GraphicsPath())
            using (var brush = new SolidBrush(Color.FromArgb(15, 118, 110)))
            {
                outline.AddArc(1, 1, 8, 8, 180, 90);
                outline.AddArc(15, 1, 8, 8, 270, 90);
                outline.AddArc(15, 15, 8, 8, 0, 90);
                outline.AddArc(1, 15, 8, 8, 90, 90);
                outline.CloseFigure();
                graphics.FillPath(brush, outline);
            }
        }

        private static void Path(Graphics graphics, Pen pen, params float[] coordinates)
        {
            var points = new PointF[coordinates.Length / 2];
            for (int i = 0; i < points.Length; i++)
                points[i] = new PointF(coordinates[2 * i], coordinates[2 * i + 1]);
            graphics.DrawLines(pen, points);
        }
    }
}
