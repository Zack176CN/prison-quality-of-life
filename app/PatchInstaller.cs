using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

namespace PrisonQoL
{
    internal sealed class InstallStatus
    {
        public string GamePath { get; private set; }
        public string BaseName { get; private set; }
        public string BackupPath { get; private set; }
        public bool HasBackup { get; private set; }
        public bool RequiresUpgrade { get; private set; }
        public bool HasTyrStaffMorale { get; private set; }
        public HashSet<string> Enabled { get; private set; }
        public int MapObjectPickerKey { get; private set; }
        public bool? ConstructionMarkerBufferPreference { get; internal set; }
        internal PlantOptions PlantPreference { get; set; }
        internal bool? SprinklerAutoFertilizePreference { get; set; }
        internal ShedCapacities ShedCapacityPreference { get; set; }
        internal string[] DisabledCropSelection { get; set; }

        internal InstallStatus(string gamePath, string baseName, string backupPath,
            bool hasBackup, IEnumerable<string> enabled, bool hasTyrStaffMorale, bool requiresUpgrade = false,
            int mapObjectPickerKey = PatchCatalog.DefaultMapObjectPickerKey)
        {
            GamePath = gamePath;
            BaseName = baseName;
            BackupPath = backupPath;
            HasBackup = hasBackup;
            RequiresUpgrade = requiresUpgrade;
            HasTyrStaffMorale = hasTyrStaffMorale;
            Enabled = new HashSet<string>(enabled, StringComparer.Ordinal);
            MapObjectPickerKey = mapObjectPickerKey;
        }
    }

    internal sealed class PatchInstaller
    {
        private const string GameFile = "Prison Architect64.exe";
        private const string BackupDirectory = "Prison QoL Backup";
        private const string BackupPrefix = "Prison Architect64.";
        private const string ConstructionMarkerPreferenceFile = "construction-marker-buffer-cleanup.txt";
        private const string PlantPreferenceFile = "plant-options.txt";
        private const string SprinklerPreferenceFile = "sprinkler-auto-fertilize.txt";
        private const string ShedCapacityPreferenceFile = "shed-capacities.txt";
        private const string CropSelectionPreferenceFile = "crop-management.txt";
        private static readonly StringComparer DigestComparer = StringComparer.OrdinalIgnoreCase;
        private readonly PatchCatalog catalog;
        private readonly bool hasConstructionMarkerBufferCleanup;
        private readonly bool hasPlantOptions;
        private readonly bool hasSprinklerAutoFertilize;

        internal PatchInstaller(PatchCatalog catalog)
        {
            if (catalog == null)
                throw new ArgumentNullException("catalog");
            this.catalog = catalog;
            hasConstructionMarkerBufferCleanup = catalog.FeatureIds.Contains(PatchCatalog.ConstructionMarkerBufferCleanup);
            hasPlantOptions = catalog.FeatureIds.Contains(PlantOptions.SearchProtection);
            hasSprinklerAutoFertilize = catalog.FeatureIds.Contains(PlantOptions.SprinklerAutoFertilize);
        }

        internal IEnumerable<string> FeatureIds { get { return catalog.FeatureIds; } }
        internal bool HasConfigurableShedCapacity { get { return catalog.HasConfigurableShedCapacity; } }

        public InstallStatus Inspect(string gameDirectory)
        {
            var status = Resolve(gameDirectory).Status;
            var backupFolder = Path.GetDirectoryName(status.BackupPath);
            if (hasConstructionMarkerBufferCleanup)
                status.ConstructionMarkerBufferPreference = ReadTogglePreference(backupFolder, ConstructionMarkerPreferenceFile);
            if (hasPlantOptions)
                status.PlantPreference = ReadPlantPreference(backupFolder);
            if (hasSprinklerAutoFertilize)
                status.SprinklerAutoFertilizePreference = ReadTogglePreference(backupFolder, SprinklerPreferenceFile);
            if (HasConfigurableShedCapacity && status.ShedCapacityPreference == null)
                status.ShedCapacityPreference = ReadShedCapacityPreference(backupFolder);
            if (!status.Enabled.Any(PlantOptions.IsCropManagementFeature))
                status.DisabledCropSelection = ReadDisabledCropSelection(backupFolder);
            return status;
        }

        public void Apply(string gameDirectory, IEnumerable<string> selected)
        {
            ApplyWithPickerKey(gameDirectory, selected, null);
        }

        internal void ApplyWithPickerKey(string gameDirectory, IEnumerable<string> selected, int? mapObjectPickerKey)
        {
            ApplyWithOptions(gameDirectory, selected, mapObjectPickerKey, null);
        }

        internal void ApplyWithOptions(string gameDirectory, IEnumerable<string> selected, int? mapObjectPickerKey,
            PlantOptions plantOptions)
        {
            ApplyCore(gameDirectory, selected, mapObjectPickerKey, plantOptions, null, null, false);
        }

        internal void ApplyWithCropOptions(string gameDirectory, IEnumerable<string> selected, int? mapObjectPickerKey,
            PlantOptions plantOptions, ShedCapacities shedCapacities, string[] disabledCropSelection)
        {
            ApplyCore(gameDirectory, selected, mapObjectPickerKey, plantOptions, shedCapacities, disabledCropSelection, true);
        }

        private void ApplyCore(string gameDirectory, IEnumerable<string> selected, int? mapObjectPickerKey,
            PlantOptions plantOptions, ShedCapacities shedCapacities, string[] disabledCropSelection, bool updateCropManager)
        {
            if (selected == null)
                throw new ArgumentNullException("selected");
            var requested = new HashSet<string>(selected, StringComparer.Ordinal);
            if (!requested.IsSubsetOf(FeatureIds))
                throw new ArgumentException("补丁列表包含未知功能。");
            EnsureGameClosed();

            var initial = Resolve(gameDirectory);
            if (initial.Status.HasTyrStaffMorale && requested.Contains(PatchCatalog.StaffMoraleFeature))
                throw new InvalidOperationException(PatchCatalog.StaffMoraleConflict);
            int pickerKey = requested.Contains(PatchCatalog.MapObjectPicker)
                ? mapObjectPickerKey ?? initial.Status.MapObjectPickerKey : PatchCatalog.DefaultMapObjectPickerKey;
            var backupFolder = Path.GetDirectoryName(initial.Status.BackupPath);
            bool cleanupConstructionMarkers = requested.Contains(PatchCatalog.ConstructionMarkerBufferCleanup);
            bool fertilizeWithSprinklers = requested.Contains(PlantOptions.SprinklerAutoFertilize);
            var installedShedCapacities = initial.Status.ShedCapacityPreference;
            if (HasConfigurableShedCapacity)
                shedCapacities = shedCapacities ?? installedShedCapacities ?? ReadShedCapacityPreference(backupFolder);
            if (disabledCropSelection != null && (requested.Any(PlantOptions.IsCropManagementFeature) ||
                !disabledCropSelection.All(id => PlantOptions.IsCropManagementFeature(id) && FeatureIds.Contains(id))))
                throw new ArgumentException("作物管理设置与所选补丁不一致。");
            if (hasPlantOptions)
            {
                plantOptions = plantOptions ?? PlantOptions.FromSelection(requested, ReadPlantPreference(backupFolder));
                if (!plantOptions.MatchesSelection(requested))
                    throw new ArgumentException("植物保护设置与所选补丁不一致。");
            }
            bool selectionUnchanged = !initial.Status.RequiresUpgrade && initial.Status.Enabled.SetEquals(requested) &&
                initial.Status.MapObjectPickerKey == pickerKey && (installedShedCapacities == null ||
                installedShedCapacities.SameAs(shedCapacities));
            if (selectionUnchanged && (!hasConstructionMarkerBufferCleanup ||
                ReadTogglePreference(backupFolder, ConstructionMarkerPreferenceFile) == cleanupConstructionMarkers) &&
                (!hasSprinklerAutoFertilize ||
                 ReadTogglePreference(backupFolder, SprinklerPreferenceFile) == fertilizeWithSprinklers) &&
                (!hasPlantOptions || plantOptions.SameAs(ReadPlantPreference(backupFolder))) &&
                (!HasConfigurableShedCapacity || shedCapacities.SameAs(ReadShedCapacityPreference(backupFolder))) &&
                (!updateCropManager || SameCropSelection(disabledCropSelection, ReadDisabledCropSelection(backupFolder))))
                return;

            Directory.CreateDirectory(backupFolder);
            var lockPath = Path.Combine(backupFolder, "apply.lock");
            using (new FileStream(lockPath, FileMode.OpenOrCreate, FileAccess.Write, FileShare.None))
            {
                var current = Resolve(gameDirectory);
                if (!DigestComparer.Equals(initial.InstalledHash, current.InstalledHash))
                    throw new IOException("游戏程序刚刚发生变化，请重新读取安装状态。");

                if (!selectionUnchanged)
                {
                    var replacement = catalog.CreateImageFromVerifiedSource(current.Build, current.BaseImage, requested, pickerKey, shedCapacities);
                    var replacementHash = ReferenceEquals(replacement, current.BaseImage) ? current.Build.SourceHash : PatchCatalog.Hash(replacement);
                    EnsureBackup(current.Status.BackupPath, current.BaseImage, current.Build.SourceHash);
                    if (!DigestComparer.Equals(current.InstalledHash, replacementHash))
                        ReplaceGameFile(current, replacement, replacementHash);
                }
                if (hasConstructionMarkerBufferCleanup &&
                    ReadTogglePreference(backupFolder, ConstructionMarkerPreferenceFile) != cleanupConstructionMarkers)
                    WritePreference(backupFolder, ConstructionMarkerPreferenceFile, cleanupConstructionMarkers ? "on" : "off");
                if (hasPlantOptions && !plantOptions.SameAs(ReadPlantPreference(backupFolder)))
                    WritePreference(backupFolder, PlantPreferenceFile, plantOptions.PreferenceValue.ToString(CultureInfo.InvariantCulture));
                if (hasSprinklerAutoFertilize &&
                    ReadTogglePreference(backupFolder, SprinklerPreferenceFile) != fertilizeWithSprinklers)
                    WritePreference(backupFolder, SprinklerPreferenceFile, fertilizeWithSprinklers ? "on" : "off");
                if (HasConfigurableShedCapacity && !shedCapacities.SameAs(ReadShedCapacityPreference(backupFolder)))
                    WritePreference(backupFolder, ShedCapacityPreferenceFile, shedCapacities.PreferenceValue);
                if (updateCropManager && !SameCropSelection(disabledCropSelection, ReadDisabledCropSelection(backupFolder)))
                    WritePreference(backupFolder, CropSelectionPreferenceFile,
                        disabledCropSelection == null ? "on" : "off:" + String.Join(",", disabledCropSelection));
            }
        }

        internal static bool SameCropSelection(string[] first, string[] second)
        {
            if (first == null || second == null)
                return first == second;
            return new HashSet<string>(first, StringComparer.Ordinal).SetEquals(second);
        }

        private string[] ReadDisabledCropSelection(string backupFolder)
        {
            string value = ReadPreference(backupFolder, CropSelectionPreferenceFile);
            if (value == null || !value.StartsWith("off:", StringComparison.Ordinal))
                return null;
            return value.Substring(4).Split(new[] { ',' }, StringSplitOptions.RemoveEmptyEntries)
                .Where(id => PlantOptions.IsCropManagementFeature(id) && FeatureIds.Contains(id)).ToArray();
        }

        private static ShedCapacities ReadShedCapacityPreference(string backupFolder)
        {
            return ShedCapacities.ParsePreference(ReadPreference(backupFolder, ShedCapacityPreferenceFile)) ?? ShedCapacities.Default;
        }

        private static string ReadPreference(string backupFolder, string filename)
        {
            try { return File.ReadAllText(Path.Combine(backupFolder, filename)).Trim(); }
            catch (IOException) { return null; }
            catch (UnauthorizedAccessException) { return null; }
        }

        private static bool? ReadTogglePreference(string backupFolder, string filename)
        {
            try
            {
                string value = File.ReadAllText(Path.Combine(backupFolder, filename)).Trim();
                if (value == "on") return true;
                if (value == "off") return false;
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return null;
        }

        private static PlantOptions ReadPlantPreference(string backupFolder)
        {
            try
            {
                int value;
                if (Int32.TryParse(File.ReadAllText(Path.Combine(backupFolder, PlantPreferenceFile)).Trim(),
                    NumberStyles.None, CultureInfo.InvariantCulture, out value))
                    return PlantOptions.ParsePreference(value);
            }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
            return null;
        }

        private static void WritePreference(string backupFolder, string filename, string value)
        {
            string path = Path.Combine(backupFolder, filename);
            string temp = NewTempPath(path, ".part");
            try
            {
                WriteNewFile(temp, Encoding.ASCII.GetBytes(value));
                if (File.Exists(path))
                    File.Replace(temp, path, null);
                else
                    File.Move(temp, path);
            }
            finally
            {
                TryDelete(temp);
            }
        }

        private ResolvedInstall Resolve(string gameDirectory)
        {
            if (String.IsNullOrWhiteSpace(gameDirectory))
                throw new ArgumentException("请选择监狱建筑师的 Steam 安装目录。");
            var installation = Path.GetFullPath(gameDirectory);
            var gamePath = Path.Combine(installation, GameFile);
            if (!File.Exists(gamePath))
                throw new FileNotFoundException("此目录中找不到 " + GameFile + "。", gamePath);

            var installed = File.ReadAllBytes(gamePath);
            var installedHash = PatchCatalog.Hash(installed);
            var folder = Path.Combine(installation, BackupDirectory);
            var build = catalog.FindBaseByDigest(installed.Length, installedHash);
            if (build != null)
            {
                var backup = GetBackupPath(folder, installedHash);
                var status = new InstallStatus(gamePath, build.Name, backup,
                    File.Exists(backup) && DigestComparer.Equals(HashFile(backup), installedHash),
                    Enumerable.Empty<string>(), build.HasTyrStaffMorale);
                return new ResolvedInstall(status, build, installed, installedHash);
            }

            if (Directory.Exists(folder))
            {
                foreach (var backup in Directory.EnumerateFiles(folder, BackupPrefix + "*.exe"))
                {
                    var baseImage = File.ReadAllBytes(backup);
                    var baseHash = PatchCatalog.Hash(baseImage);
                    if (!DigestComparer.Equals(backup, GetBackupPath(folder, baseHash)))
                        continue;
                    build = catalog.FindBaseByDigest(baseImage.Length, baseHash);
                    if (build == null)
                        continue;

                    var enabled = catalog.DetectFeatures(build, installed);
                    if (enabled != null)
                    {
                        int pickerKey = PatchCatalog.ReadMapObjectPickerKey(build, installed, enabled);
                        var shedCapacities = PatchCatalog.ReadShedCapacities(build, installed, enabled);
                        var expected = catalog.CreateImageFromVerifiedSource(build, baseImage, enabled, pickerKey, shedCapacities);
                        if (SameImage(expected, installed))
                        {
                            var status = new InstallStatus(gamePath, build.Name, backup, true, enabled, build.HasTyrStaffMorale,
                                mapObjectPickerKey: pickerKey);
                            status.ShedCapacityPreference = shedCapacities;
                            return new ResolvedInstall(status, build, baseImage, installedHash);
                        }
                    }

                    int legacyKey;
                    ShedCapacities legacyCapacities;
                    var legacyFeatures = catalog.DetectPreviousOptions(build, baseImage, installed, installedHash,
                        out legacyKey, out legacyCapacities);
                    if (legacyFeatures != null)
                    {
                        var status = new InstallStatus(gamePath, build.Name, backup, true, legacyFeatures, build.HasTyrStaffMorale,
                            true, legacyKey);
                        status.ShedCapacityPreference = legacyCapacities;
                        return new ResolvedInstall(status, build, baseImage, installedHash);
                    }
                }
            }

            string conflict = catalog.HasTyrStaffMorale(installed) ? PatchCatalog.StaffMoraleConflict + Environment.NewLine : String.Empty;
            throw new InvalidOperationException(conflict + "无法识别当前游戏程序。请确认所选目录和版本。"
                + Environment.NewLine + "当前 SHA-256  " + installedHash);
        }


        private static bool SameImage(byte[] expected, byte[] actual)
        {
            if (expected.Length != actual.Length) return false;
            for (int i = 0; i < expected.Length; i++)
                if (expected[i] != actual[i]) return false;
            return true;
        }

        private static void EnsureBackup(string path, byte[] data, string expectedHash)
        {
            if (!File.Exists(path))
            {
                var temp = NewTempPath(path, ".part");
                try
                {
                    WriteNewFile(temp, data);
                    File.Move(temp, path);
                }
                finally
                {
                    TryDelete(temp);
                }
            }

            if (!DigestComparer.Equals(HashFile(path), expectedHash))
                throw new IOException("原始备份校验失败。请保留游戏程序并检查备份文件。" + Environment.NewLine + path);
        }

        private static void ReplaceGameFile(ResolvedInstall current, byte[] replacement, string replacementHash)
        {
            var path = current.Status.GamePath;
            var temp = NewTempPath(current.Status.BackupPath, ".next");
            var displaced = NewTempPath(current.Status.BackupPath, ".previous");
            var replaceAttempted = false;
            var verified = false;
            try
            {
                WriteNewFile(temp, replacement);
                if (!DigestComparer.Equals(HashFile(temp), replacementHash))
                    throw new IOException("写入的补丁副本校验失败。");
                EnsureGameClosed();
                if (!DigestComparer.Equals(HashFile(path), current.InstalledHash))
                    throw new IOException("游戏程序刚刚发生变化，请重新读取安装状态。");

                replaceAttempted = true;
                try
                {
                    File.Replace(temp, path, displaced);
                }
                catch (IOException)
                {
                    // Some native failures leave the old executable at the displaced path.
                    if (!File.Exists(path) && File.Exists(displaced))
                        File.Move(displaced, path);
                    throw;
                }
                if (!DigestComparer.Equals(HashFile(displaced), current.InstalledHash))
                {
                    // Preserve an unexpected concurrent Steam update, even if rollback fails.
                    if (DigestComparer.Equals(HashFile(path), replacementHash))
                        File.Replace(displaced, path, null);
                    throw new IOException("游戏程序在应用时被其他程序更新。请重新读取安装状态。");
                }
                if (!DigestComparer.Equals(HashFile(path), replacementHash))
                    throw new IOException("应用后未读到预期的游戏程序。请检查 Steam 是否正在更新。");
                verified = true;
            }
            finally
            {
                TryDelete(temp);
                if (!replaceAttempted || verified)
                    TryDelete(displaced);
            }
        }

        private static void EnsureGameClosed()
        {
            var names = new[] { "Prison Architect64", "PrisonArchitect64", "Prison Architect",
                "PrisonArchitect", "Prison Architect64 QoL", "Prison Architect64 Balanced" };
            foreach (var name in names)
            {
                var processes = Process.GetProcessesByName(name);
                try
                {
                    if (processes.Length != 0)
                        throw new InvalidOperationException("请先在游戏中保存并退出，然后再应用补丁。");
                }
                finally
                {
                    foreach (var process in processes)
                        process.Dispose();
                }
            }
        }

        private static string GetBackupPath(string folder, string digest)
        {
            return Path.Combine(folder, BackupPrefix + digest.ToLowerInvariant() + ".exe");
        }

        private static string NewTempPath(string path, string extension)
        {
            return Path.Combine(Path.GetDirectoryName(path), "paqol-" + Guid.NewGuid().ToString("N") + extension);
        }

        private static string HashFile(string path)
        {
            return PatchCatalog.Hash(File.ReadAllBytes(path));
        }

        private static void WriteNewFile(string path, byte[] data)
        {
            using (var file = new FileStream(path, FileMode.CreateNew, FileAccess.Write, FileShare.None))
            {
                file.Write(data, 0, data.Length);
                file.Flush(true);
            }
        }

        private static void TryDelete(string path)
        {
            try { File.Delete(path); }
            catch (IOException) { }
            catch (UnauthorizedAccessException) { }
        }

        private sealed class ResolvedInstall
        {
            public readonly InstallStatus Status;
            public readonly PatchCatalog.Build Build;
            public readonly byte[] BaseImage;
            public readonly string InstalledHash;

            public ResolvedInstall(InstallStatus status, PatchCatalog.Build build, byte[] baseImage, string installedHash)
            {
                Status = status;
                Build = build;
                BaseImage = baseImage;
                InstalledHash = installedHash;
            }
        }
    }
}
