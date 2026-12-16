using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace PrisonQoL
{
    public sealed class PatchCatalog
    {
        internal const string StaffMoraleFeature = "staffDeathMoraleDecay";
        internal const string StaffMoraleConflict = "已检测到 Tyr 的「员工死亡士气惩罚逐渐消退」。请先在 Tyr 中关闭这一项。";
        internal const string TruckCapacity8 = "truckCapacity8";
        internal const string TruckCapacity12 = "truckCapacity12";
        internal const string TruckCapacity16 = "truckCapacity16";
        internal const string LongTruckFleet = "longTruckFleet";
        internal const string NativeRoadDispatch = "nativeRoadDispatch";
        internal const string MapObjectPicker = "mapObjectPicker";
        internal const string ConstructionMarkerBufferCleanup = "constructionMarkerBufferCleanup";
        internal const string AutosaveTextPadding = "autosaveTextPaddingOptimization";
        internal const string ReformTeacherScan = "reformTeacherScanOptimization";
        internal const string StaffOverview = "staffOverviewHud";
        internal const string GangDeploymentCategories = "gangDeploymentCategories";
        internal const string CheatsPanel = "cheatsPanel";
        internal const int DefaultMapObjectPickerKey = 4;
        internal static readonly int[] MapObjectPickerKeys = new[] { DefaultMapObjectPickerKey }
            .Concat("IJKLMNUVY".Select(key => (int)key)).ToArray();
        private readonly string[] featureIds;
        private readonly Build[] builds;
        private readonly ILookup<string, Build> previousBuilds;
        private readonly OffsetSignature[] tyrStaffMorale;

        private PatchCatalog(string[] ids, Build[] knownBuilds, Build[] previous, SignatureRecord[] signatures)
        {
            featureIds = ids;
            builds = knownBuilds;
            previousBuilds = previous.ToLookup(build => build.SourceHash, StringComparer.Ordinal);
            tyrStaffMorale = (signatures ?? new SignatureRecord[0]).Select(row => new OffsetSignature(row)).ToArray();
        }

        public IEnumerable<string> FeatureIds { get { return Array.AsReadOnly(featureIds); } }
        internal bool HasConfigurableShedCapacity { get { return builds.Any(build => build.HasShedCapacitySlots); } }

        public static PatchCatalog Load(Stream stream)
        {
            if (stream == null) throw new InvalidDataException("应用内缺少补丁数据。");
            using (var reader = new StreamReader(stream, Encoding.UTF8))
            {
                var serializer = new JavaScriptSerializer { MaxJsonLength = 144 * 1024 * 1024 };
                var data = serializer.Deserialize<CatalogRecord>(reader.ReadToEnd());
                return FromRecord(data, Convert.FromBase64String);
            }
        }

        internal static PatchCatalog FromRecord(CatalogRecord data, Func<string, byte[]> readAppend)
        {
            var knownBuilds = LoadBuilds(data, readAppend);
            var previousCatalogs = data.previousCatalogs ?? new CatalogRecord[0];
            var previous = previousCatalogs.SelectMany(record => LoadBuilds(record, readAppend));
            if (data.previousCatalog != null)
                previous = previous.Concat(LoadBuilds(data.previousCatalog, readAppend));
            var previousBuilds = previous.ToArray();
            if (previousBuilds.Any(old => !knownBuilds.Any(current => current.SourceHash == old.SourceHash &&
                current.SourceLength == old.SourceLength && current.HasTyrStaffMorale == old.HasTyrStaffMorale)))
                throw new InvalidDataException("旧版补丁布局与支持的游戏版本不一致。");
            return new PatchCatalog(data.featureOrder, knownBuilds, previousBuilds, data.tyrStaffMoraleSignatures);
        }

        private static Build[] LoadBuilds(CatalogRecord data, Func<string, byte[]> readAppend)
        {
            if (data == null || data.schema != 1 || data.featureOrder == null || data.builds == null ||
                data.builds.Length == 0 || data.featureOrder.Length == 0 || data.featureOrder.Any(String.IsNullOrEmpty) ||
                data.featureOrder.Distinct(StringComparer.Ordinal).Count() != data.featureOrder.Length)
                throw new InvalidDataException("补丁数据格式不受支持。");
            var optionalFeature = String.IsNullOrEmpty(data.optionalFeature) ? null : data.optionalFeature;
            var expandedFeatures = data.expandedLayoutFeatures ?? new string[0];
            var enhancements = data.nativeEnhancementFeatures ?? new string[0];
            var enhancementTriggers = data.nativeEnhancementTriggers ?? new string[0];
            bool sprinklerLayout = data.featureOrder.Contains(PlantOptions.SprinklerAutoFertilize);
            bool fertilizerShedLayout = data.featureOrder.Contains(PlantOptions.FertilizerShedCapacity2000);
            bool cropLogisticsLayout = data.featureOrder.Contains(PlantOptions.FertilizerBulkPurchase);
            if ((optionalFeature != null && !data.featureOrder.Contains(optionalFeature)) ||
                expandedFeatures.Distinct(StringComparer.Ordinal).Count() != expandedFeatures.Length ||
                expandedFeatures.Any(id => id == optionalFeature || !data.featureOrder.Contains(id)) ||
                enhancements.Distinct(StringComparer.Ordinal).Count() != enhancements.Length ||
                enhancements.Any(id => id == optionalFeature || expandedFeatures.Contains(id) ||
                    !data.featureOrder.Contains(id)) ||
                enhancementTriggers.Distinct(StringComparer.Ordinal).Count() != enhancementTriggers.Length ||
                enhancementTriggers.Any(id => !data.featureOrder.Contains(id)) ||
                (enhancementTriggers.Length != 0 && enhancements.Length == 0) ||
                (enhancements.Length != 0 && !cropLogisticsLayout) ||
                (sprinklerLayout && (optionalFeature == PlantOptions.SprinklerAutoFertilize ||
                    expandedFeatures.Contains(PlantOptions.SprinklerAutoFertilize))) ||
                (fertilizerShedLayout && (optionalFeature == PlantOptions.FertilizerShedCapacity2000 ||
                    expandedFeatures.Contains(PlantOptions.FertilizerShedCapacity2000))) ||
                (cropLogisticsLayout && (!sprinklerLayout || optionalFeature == PlantOptions.FertilizerBulkPurchase ||
                    expandedFeatures.Contains(PlantOptions.FertilizerBulkPurchase))) ||
                data.builds.Any(record => record == null || (record.optionalLayout != null) != (optionalFeature != null) ||
                    (record.expandedLayout != null) != (expandedFeatures.Length != 0) ||
                    (record.sprinklerLayout != null) != sprinklerLayout ||
                    (record.fertilizerShedLayout != null) != fertilizerShedLayout ||
                    (record.cropLogisticsLayout != null) != cropLogisticsLayout ||
                    (record.nativeEnhancementLayout != null) != (enhancements.Length != 0) ||
                    ((record.previousNativeEnhancementLayout != null || record.previousNativeEnhancementLayouts != null) &&
                        enhancements.Length == 0) ||
                    (!cropLogisticsLayout && (record.previousCropLogisticsLayout != null ||
                        record.previousCropLogisticsLayouts != null))))
                throw new InvalidDataException("附加补丁布局与功能列表不一致。");
            foreach (var record in data.builds)
            {
                if (record.legacyOutputIndices == null) continue;
                if (record.legacyOutputs != null || record.legacyOutputIndices.Count > 65536)
                    throw new InvalidDataException("历史版本索引重复或数量超限。");
                var decoded = new Dictionary<string, string[]>(StringComparer.Ordinal);
                foreach (var row in record.legacyOutputIndices)
                {
                    var indices = row.Value;
                    if (indices == null || indices.Length > data.featureOrder.Length ||
                        indices.Any(i => i < 0 || i >= data.featureOrder.Length) ||
                        indices.Distinct().Count() != indices.Length)
                        throw new InvalidDataException("历史版本功能索引无效。");
                    decoded.Add(row.Key, indices.Select(i => data.featureOrder[i]).ToArray());
                }
                record.legacyOutputs = decoded;
                record.legacyOutputIndices = null;
            }
            return data.builds.Select(record => new Build(record, data.featureOrder, readAppend, optionalFeature, expandedFeatures,
                enhancements, enhancementTriggers)).ToArray();
        }

        public Build FindBase(byte[] source)
        {
            string checksum = Hash(source);
            return FindBaseByDigest(source.Length, checksum);
        }

        internal Build FindBaseByDigest(int length, string checksum)
        {
            return builds.FirstOrDefault(build => build.SourceLength == length && build.SourceHash == checksum);
        }

        internal bool HasTyrStaffMorale(byte[] image)
        {
            return tyrStaffMorale.Length > 0 && tyrStaffMorale.All(row =>
                row.Variants.Any(signature => Matches(image, row.Offset, signature)));
        }

        public HashSet<string> DetectFeatures(Build build, byte[] current)
        {
            if (build.NativeEnhancementLayout != null)
            {
                var detected = DetectLayoutFeatures(build.NativeEnhancementLayout, current);
                if (detected != null && build.UsesNativeEnhancements(detected))
                    return detected;
            }
            if (build.CropLogisticsLayout != null)
            {
                var detected = DetectLayoutFeatures(build.CropLogisticsLayout, current);
                if (detected != null && UsesCropLogistics(detected))
                    return detected;
            }
            if (build.FertilizerShedLayout != null)
            {
                var detected = DetectLayoutFeatures(build.FertilizerShedLayout, current);
                if (detected != null && detected.Contains(PlantOptions.FertilizerShedCapacity2000))
                    return detected;
            }
            if (build.SprinklerLayout != null)
            {
                var detected = DetectLayoutFeatures(build.SprinklerLayout, current);
                if (detected != null && detected.Contains(PlantOptions.SprinklerAutoFertilize))
                    return detected;
            }
            if (build.ExpandedLayout != null)
            {
                var detected = DetectLayoutFeatures(build.ExpandedLayout, current);
                if (detected != null && build.ExpandedLayoutFeatures.Any(detected.Contains))
                    return detected;
            }
            if (build.OptionalLayout != null)
            {
                var detected = DetectLayoutFeatures(build.OptionalLayout, current);
                if (detected != null && detected.Contains(build.OptionalFeature))
                    return detected;
            }
            return DetectLayoutFeatures(build, current);
        }

        internal IEnumerable<string> DetectPreviousFeatures(Build build, byte[] source, byte[] current, string checksum,
            out int mapObjectPickerKey)
        {
            ShedCapacities ignored;
            return DetectPreviousOptions(build, source, current, checksum, out mapObjectPickerKey, out ignored);
        }

        internal IEnumerable<string> DetectPreviousOptions(Build build, byte[] source, byte[] current, string checksum,
            out int mapObjectPickerKey, out ShedCapacities shedCapacities)
        {
            mapObjectPickerKey = DefaultMapObjectPickerKey;
            shedCapacities = null;
            string[] known;
            if (build.TryGetLegacyFeatures(checksum, out known))
                return known;
            var history = previousBuilds[build.SourceHash].AsEnumerable();
            if (build.CropLogisticsLayout != null)
                history = build.PreviousCropLogisticsLayouts
                    .Concat(new[] { build.FertilizerShedLayout, build.SprinklerLayout, build.ExpandedLayout }
                        .Where(old => old != null))
                    .Concat(history);
            history = build.PreviousNativeEnhancementLayouts.Concat(history);
            foreach (var previous in history)
            {
                var enabled = DetectFeatures(previous, current);
                if (enabled == null)
                    continue;
                int previousKey = ReadMapObjectPickerKey(previous, current, enabled);
                var previousCapacities = ReadShedCapacities(previous, current, enabled);
                if (Hash(CreateImageWithOptions(previous, source, enabled, previousKey, previousCapacities)) != checksum)
                    continue;
                if (featureIds.Contains(MapObjectPicker))
                    mapObjectPickerKey = previousKey;
                shedCapacities = previousCapacities;
                return featureIds.Where(enabled.Contains);
            }
            return null;
        }

        private static bool UsesCropLogistics(HashSet<string> features)
        {
            return features.Contains(PlantOptions.SprinklerAutoFertilize) || features.Contains(PlantOptions.FertilizerBulkPurchase) ||
                features.Contains(PlantOptions.SprinklerSeedSowing);
        }

        private static HashSet<string> DetectLayoutFeatures(Build build, byte[] current)
        {
            if (current.Length != build.SourceLength + build.OutputTailLength) return null;
            var enabled = new HashSet<string>(StringComparer.Ordinal);
            foreach (var feature in build.Features)
            {
                if (IsTruckModeChoice(feature.Key) || PlantOptions.IsGathererMode(feature.Key))
                    continue;
                if (feature.Value.All(edit => Matches(current, edit.Offset, edit.After)))
                    enabled.Add(feature.Key);
                else if (!feature.Value.All(edit => Matches(current, edit.Offset, edit.Before)))
                    return null;
            }
            if (!DetectExclusiveChoice(build.TruckModes, build, current, enabled) ||
                !DetectExclusiveChoice(build.GathererModes, build, current, enabled) ||
                TruckSelectionError(enabled) != null || HasDetachedSearchCategories(enabled) || HasDetachedSeedSowing(enabled))
                return null;
            if (enabled.Contains(MapObjectPicker) &&
                !MapObjectPickerKeys.Contains(BitConverter.ToInt32(current, build.MapObjectPickerKeyOffset.Value)))
                return null;
            if (enabled.Contains(PlantOptions.FertilizerShedCapacity2000) && build.ShedCapacityOffsets != null &&
                !build.ShedCapacityOffsets.All(offset => ShedCapacities.IsValid(BitConverter.ToInt32(current, offset))))
                return null;
            return enabled.Count == 0 ? null : enabled;
        }

        private static bool DetectExclusiveChoice(string[] choices, Build build, byte[] image, HashSet<string> enabled)
        {
            if (choices.Length == 0)
                return true;
            var edits = choices.SelectMany(id => build.Features[id]).ToArray();
            var active = choices.Where(id => MatchesChoice(image, edits, build.Features[id])).ToArray();
            if (active.Length == 1)
                enabled.Add(active[0]);
            return active.Length == 1 || (active.Length == 0 && MatchesChoice(image, edits, new Edit[0]));
        }

        internal static int ReadMapObjectPickerKey(Build build, byte[] image, HashSet<string> enabled)
        {
            if (!enabled.Contains(MapObjectPicker))
                return DefaultMapObjectPickerKey;
            build = build.LayoutFor(enabled);
            return BitConverter.ToInt32(image, build.MapObjectPickerKeyOffset.Value);
        }

        internal static ShedCapacities ReadShedCapacities(Build build, byte[] image, HashSet<string> enabled)
        {
            if (!enabled.Contains(PlantOptions.FertilizerShedCapacity2000))
                return null;
            var offsets = build.LayoutFor(enabled).ShedCapacityOffsets;
            if (offsets == null)
                return null;
            return new ShedCapacities(BitConverter.ToInt32(image, offsets[0]), BitConverter.ToInt32(image, offsets[1]),
                BitConverter.ToInt32(image, offsets[2]));
        }

        private static bool MatchesChoice(byte[] image, Edit[] alternatives, Edit[] activeEdits)
        {
            // Alternatives can touch shared sites or have their own native hooks. Confirm that
            // each signed alternative's region contains only the selected mode's bytes.
            foreach (var edit in alternatives)
            {
                if ((long)edit.Offset + edit.Before.Length > image.Length)
                    return false;
                for (int i = 0; i < edit.Before.Length; i++)
                {
                    int offset = edit.Offset + i;
                    var active = activeEdits.FirstOrDefault(item => offset >= item.Offset && offset - item.Offset < item.After.Length);
                    byte expected = active == null ? edit.Before[i] : active.After[offset - active.Offset];
                    if (image[offset] != expected)
                        return false;
                }
            }
            return true;
        }

        internal static bool IsTruckCapacityChoice(string id)
        {
            return id == TruckCapacity8 || id == TruckCapacity12 || id == TruckCapacity16;
        }

        internal static bool IsTruckModeChoice(string id)
        {
            return IsTruckCapacityChoice(id) || id == LongTruckFleet;
        }

        private static string TruckSelectionError(IEnumerable<string> enabled)
        {
            if (enabled.Count(IsTruckModeChoice) > 1)
                return "供给货车只能选择一种容量方案。";
            if (enabled.Contains(LongTruckFleet) && !enabled.Contains(NativeRoadDispatch))
                return "原生长车需要启用出货调度台。";
            return null;
        }

        private static bool HasDetachedSearchCategories(HashSet<string> enabled)
        {
            return !enabled.Contains(PlantOptions.SearchProtection) && enabled.Any(PlantOptions.IsSearchCategory);
        }

        private static bool HasDetachedSeedSowing(HashSet<string> enabled)
        {
            return enabled.Contains(PlantOptions.SprinklerSeedSowing) && !enabled.Contains(PlantOptions.AutoReplant);
        }

        private static bool Matches(byte[] data, int offset, byte[] signature)
        {
            if ((long)offset + signature.Length > data.Length) return false;
            for (int i = 0; i < signature.Length; i++)
                if (data[offset + i] != signature[i]) return false;
            return true;
        }

        public byte[] CreateImage(Build build, byte[] source, IEnumerable<string> selected)
        {
            return CreateImageWithPickerKey(build, source, selected, DefaultMapObjectPickerKey);
        }

        internal byte[] CreateImageWithPickerKey(Build build, byte[] source, IEnumerable<string> selected, int pickerKey)
        {
            return CreateImageWithOptions(build, source, selected, pickerKey, null);
        }

        internal byte[] CreateImageWithOptions(Build build, byte[] source, IEnumerable<string> selected, int pickerKey,
            ShedCapacities shedCapacities)
        {
            if (build == null || source == null || source.Length != build.SourceLength || Hash(source) != build.SourceHash)
                throw new InvalidDataException("源游戏文件已变化，应用已取消。");
            return CreateImageFromVerifiedSource(build, source, selected, pickerKey, shedCapacities);
        }

        // The installer has already matched the digest of its private source snapshot to this build.
        internal byte[] CreateImageFromVerifiedSource(Build build, byte[] source, IEnumerable<string> selected, int pickerKey,
            ShedCapacities shedCapacities)
        {
            var enabled = new HashSet<string>(selected, StringComparer.Ordinal);
            if (HasDetachedSearchCategories(enabled))
                throw new InvalidOperationException("单独选择作物保护类别前，请先启用搜查保护。");
            if (HasDetachedSeedSowing(enabled))
                throw new InvalidOperationException("喷洒播种需要启用作物自动补种。");
            build = build.LayoutFor(enabled);
            string truckSelectionError = TruckSelectionError(enabled);
            if (truckSelectionError != null)
                throw new InvalidOperationException(truckSelectionError);
            if (enabled.Count(PlantOptions.IsGathererMode) > 1)
                throw new InvalidOperationException("自动收集器只能选择一种容量倍数。");
            if (build.HasTyrStaffMorale && enabled.Contains(StaffMoraleFeature))
                throw new InvalidOperationException(StaffMoraleConflict);
            if (enabled.Any(id => !build.Features.ContainsKey(id)))
                throw new InvalidDataException("所选功能不在当前游戏版本的补丁数据中。");
            if (enabled.Contains(MapObjectPicker) && !MapObjectPickerKeys.Contains(pickerKey))
                throw new ArgumentOutOfRangeException("pickerKey", "请选择支持的地图物件取样快捷键。");
            if (enabled.Count == 0) return source;

            var shared = UsesCropLogistics(enabled) ? build.CommonEdits.Concat(build.ConditionalCropEdits) : build.CommonEdits;
            var edits = shared.Concat(enabled.SelectMany(id => build.Features[id])).OrderBy(edit => edit.Offset);
            var image = new byte[checked(source.Length + build.OutputTailLength)];
            Buffer.BlockCopy(source, 0, image, 0, source.Length);
            build.CopyTail(source, image);
            int end = 0;
            foreach (var edit in edits)
            {
                if (edit.Offset < end || (long)edit.Offset + edit.Before.Length > source.Length)
                    throw new InvalidDataException("补丁数据包含重叠或超出边界的位置。");
                for (int i = 0; i < edit.Before.Length; i++)
                    if (source[edit.Offset + i] != edit.Before[i])
                        throw new InvalidDataException("游戏的原始指令校验失败。");
                Buffer.BlockCopy(edit.After, 0, image, edit.Offset, edit.After.Length);
                end = edit.Offset + edit.Before.Length;
            }
            int maximum = build.Features.Count - Math.Max(0, build.TruckModes.Length - 1) -
                Math.Max(0, build.GathererModes.Length - 1);
            if (enabled.Count == maximum && (build.GathererModes.Length == 0 || enabled.Contains(build.GathererModes[0])))
            {
                var expectedHash = enabled.Contains(LongTruckFleet) ? build.LongTruckFleetAllFeaturesHash
                    : enabled.Contains(TruckCapacity8) ? build.TruckCapacity8AllFeaturesHash
                    : enabled.Contains(TruckCapacity16) ? build.TruckCapacity16AllFeaturesHash : build.AllFeaturesHash;
                if (Hash(image) != expectedHash)
                    throw new InvalidDataException("已生成的游戏文件未通过校验。");
            }
            if (enabled.Contains(MapObjectPicker) && pickerKey != DefaultMapObjectPickerKey)
                Buffer.BlockCopy(BitConverter.GetBytes(pickerKey), 0, image, build.MapObjectPickerKeyOffset.Value, sizeof(int));
            if (enabled.Contains(PlantOptions.FertilizerShedCapacity2000) && shedCapacities != null &&
                !shedCapacities.SameAs(ShedCapacities.Default))
            {
                if (build.ShedCapacityOffsets == null)
                    throw new InvalidDataException("当前补丁布局不支持调整小屋容量。");
                for (int index = 0; index < build.ShedCapacityOffsets.Length; index++)
                    Buffer.BlockCopy(BitConverter.GetBytes(shedCapacities[index]), 0, image,
                        build.ShedCapacityOffsets[index], sizeof(int));
            }
            return image;
        }

        public static string Hash(byte[] data)
        {
            using (var sha = SHA256.Create())
                return BitConverter.ToString(sha.ComputeHash(data)).Replace("-", "").ToLowerInvariant();
        }

        public sealed class Build
        {
            public string Name { get; private set; }
            internal readonly bool HasTyrStaffMorale;
            internal readonly string SourceHash;
            internal readonly string OptionalFeature;
            internal readonly Build OptionalLayout;
            internal readonly string[] ExpandedLayoutFeatures;
            internal readonly Build ExpandedLayout;
            internal readonly Build SprinklerLayout;
            internal readonly Build FertilizerShedLayout;
            internal readonly Build CropLogisticsLayout;
            internal readonly Build NativeEnhancementLayout;
            internal readonly Build[] PreviousNativeEnhancementLayouts = new Build[0];
            internal readonly string[] NativeEnhancementFeatures;
            private readonly string[] nativeEnhancementTriggers;
            internal readonly Build[] PreviousCropLogisticsLayouts = new Build[0];
            internal readonly string AllFeaturesHash;
            internal readonly string TruckCapacity8AllFeaturesHash;
            internal readonly string TruckCapacity16AllFeaturesHash;
            internal readonly string LongTruckFleetAllFeaturesHash;
            internal readonly bool HasTruckCapacityChoices;
            internal readonly string[] TruckModes;
            internal readonly string[] GathererModes;
            internal readonly int SourceLength;
            internal readonly int? MapObjectPickerKeyOffset;
            internal readonly int[] ShedCapacityOffsets;
            private readonly byte[] tail;
            private readonly SourceSpanRecord appendFromSource;
            private readonly Dictionary<string, string[]> legacyOutputs;
            internal int OutputTailLength {
                get { return checked(tail.Length + (appendFromSource == null ? 0 : appendFromSource.length)); }
            }
            internal readonly Edit[] CommonEdits;
            internal readonly Edit[] ConditionalCropEdits;
            internal readonly Dictionary<string, Edit[]> Features;

            internal Build(BuildRecord record, IEnumerable<string> expected, Func<string, byte[]> readAppend, string optionalFeature = null,
                string[] expandedFeatures = null, string[] enhancements = null, string[] enhancementTriggers = null)
            {
                Name = record.name;
                HasTyrStaffMorale = record.tyrStaffMoraleInstalled;
                SourceHash = record.sourceSha256;
                OptionalFeature = optionalFeature;
                ExpandedLayoutFeatures = expandedFeatures ?? new string[0];
                NativeEnhancementFeatures = enhancements ?? new string[0];
                nativeEnhancementTriggers = enhancementTriggers ?? new string[0];
                if (NativeEnhancementFeatures.Length != 0)
                {
                    NativeEnhancementLayout = LoadExtension(readAppend, record, record.nativeEnhancementLayout, expected);
                    var earlierLayouts = record.previousNativeEnhancementLayouts ?? new BuildRecord[0];
                    if (record.previousNativeEnhancementLayout != null)
                        earlierLayouts = earlierLayouts.Concat(new[] { record.previousNativeEnhancementLayout }).ToArray();
                    PreviousNativeEnhancementLayouts = earlierLayouts.Select(old => LoadExtension(readAppend, record, old,
                        expected.Where(id => (!PlantOptions.IsGathererMode(id) && id != GangDeploymentCategories && id != CheatsPanel &&
                            id != PlantOptions.FarmAutomationInterval && id != PlantOptions.SprinklerSeedSowing &&
                            id != PlantOptions.FarmAutomationPriority) || old != null &&
                            old.features != null && old.features.ContainsKey(id)))).ToArray();
                    if (NativeEnhancementLayout.ConditionalCropEdits.Length == 0 ||
                        NativeEnhancementFeatures.Any(id =>
                            !NativeEnhancementLayout.Features[id].Any(edit => !edit.Before.SequenceEqual(edit.After))))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Except(NativeEnhancementFeatures, StringComparer.Ordinal);
                }
                if (record.cropLogisticsLayout != null)
                {
                    CropLogisticsLayout = LoadExtension(readAppend, record, record.cropLogisticsLayout, expected);
                    var earlierLayouts = record.previousCropLogisticsLayouts ?? new BuildRecord[0];
                    if (record.previousCropLogisticsLayout != null)
                        earlierLayouts = earlierLayouts.Concat(new[] { record.previousCropLogisticsLayout }).ToArray();
                    PreviousCropLogisticsLayouts = earlierLayouts.Select(old => LoadExtension(readAppend, record, old, expected)).ToArray();
                    if (!CropLogisticsLayout.Features[PlantOptions.FertilizerBulkPurchase].Any(edit =>
                        !edit.Before.SequenceEqual(edit.After)))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Where(id => id != PlantOptions.FertilizerBulkPurchase);
                }
                if (record.fertilizerShedLayout != null)
                {
                    FertilizerShedLayout = LoadExtension(readAppend, record, record.fertilizerShedLayout, expected);
                    if (!FertilizerShedLayout.Features[PlantOptions.FertilizerShedCapacity2000].Any(edit =>
                        !edit.Before.SequenceEqual(edit.After)))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Where(id => id != PlantOptions.FertilizerShedCapacity2000);
                }
                if (record.sprinklerLayout != null)
                {
                    SprinklerLayout = LoadExtension(readAppend, record, record.sprinklerLayout, expected);
                    if (!SprinklerLayout.Features[PlantOptions.SprinklerAutoFertilize].Any(edit => !edit.Before.SequenceEqual(edit.After)))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Where(id => id != PlantOptions.SprinklerAutoFertilize);
                }
                if (ExpandedLayoutFeatures.Length != 0)
                {
                    ExpandedLayout = LoadExtension(readAppend, record, record.expandedLayout, expected);
                    if (ExpandedLayoutFeatures.Any(id => !ExpandedLayout.Features[id].Any(edit => !edit.Before.SequenceEqual(edit.After))))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Except(ExpandedLayoutFeatures, StringComparer.Ordinal);
                }
                if (optionalFeature != null)
                {
                    OptionalLayout = LoadExtension(readAppend, record, record.optionalLayout, expected);
                    if (!OptionalLayout.Features[optionalFeature].Any(edit => !edit.Before.SequenceEqual(edit.After)))
                        throw new InvalidDataException("附加补丁缺少用于检测的游戏指令。");
                    expected = expected.Where(id => id != optionalFeature);
                }
                AllFeaturesHash = record.allFeaturesSha256;
                TruckCapacity8AllFeaturesHash = record.truckCapacity8AllFeaturesSha256;
                TruckCapacity16AllFeaturesHash = record.truckCapacity16AllFeaturesSha256;
                LongTruckFleetAllFeaturesHash = record.longTruckFleetAllFeaturesSha256;
                SourceLength = record.sourceLength;
                MapObjectPickerKeyOffset = record.mapObjectPickerKeyOffset;
                tail = readAppend(record.append);
                appendFromSource = record.appendFromSource;
                CommonEdits = record.commonEdits.Select(entry => new Edit(entry)).ToArray();
                ConditionalCropEdits = (record.conditionalCropEdits ?? new EditRecord[0]).Select(entry => new Edit(entry)).ToArray();
                Features = record.features.ToDictionary(
                    pair => pair.Key, pair => pair.Value.Select(entry => new Edit(entry)).ToArray(), StringComparer.Ordinal);
                HasTruckCapacityChoices = Features.ContainsKey(TruckCapacity12) && Features.ContainsKey(TruckCapacity16);
                TruckModes = Features.Keys.Where(IsTruckModeChoice).ToArray();
                GathererModes = PlantOptions.GathererModes.Where(Features.ContainsKey).ToArray();
                legacyOutputs = record.legacyOutputs ?? new Dictionary<string, string[]>(StringComparer.Ordinal);
                var available = expected.Where(id => !HasTyrStaffMorale || id != StaffMoraleFeature);
                if (String.IsNullOrEmpty(Name) || SourceLength <= 0 || SourceHash.Length != 64 ||
                    AllFeaturesHash.Length != 64 || !new HashSet<string>(available, StringComparer.Ordinal).SetEquals(Features.Keys))
                    throw new InvalidDataException("补丁数据中的游戏版本记录无效。");
                if (GathererModes.Any(id => Features[id].Length == 0 ||
                    !Features[id].Any(edit => !edit.Before.SequenceEqual(edit.After))))
                    throw new InvalidDataException("自动收集器容量补丁缺少用于检测的游戏指令。");
                if (HasTruckCapacityChoices)
                {
                    var first = Features[TruckCapacity12];
                    var second = Features[TruckCapacity16];
                    if (String.IsNullOrEmpty(TruckCapacity16AllFeaturesHash) || TruckCapacity16AllFeaturesHash.Length != 64 ||
                        first.Length == 0 || first.Length != second.Length ||
                        first.Where((item, index) => item.Offset != second[index].Offset || !item.Before.SequenceEqual(second[index].Before)).Any() ||
                        !first.Where((item, index) => !item.After.SequenceEqual(second[index].After)).Any())
                        throw new InvalidDataException("货车容量补丁的备选指令范围无效。");
                }
                else if (Features.Keys.Any(IsTruckCapacityChoice))
                    throw new InvalidDataException("货车容量补丁缺少备选项。");
                if (Features.ContainsKey(TruckCapacity8) &&
                    (String.IsNullOrEmpty(TruckCapacity8AllFeaturesHash) || TruckCapacity8AllFeaturesHash.Length != 64 ||
                    Features[TruckCapacity8].Length == 0))
                    throw new InvalidDataException("原版 8 格容量补丁的校验记录无效。");
                if (Features.ContainsKey(LongTruckFleet) && (!Features.ContainsKey(NativeRoadDispatch) ||
                    String.IsNullOrEmpty(LongTruckFleetAllFeaturesHash) || LongTruckFleetAllFeaturesHash.Length != 64 ||
                    Features[LongTruckFleet].Length == 0))
                    throw new InvalidDataException("原生长车补丁的依赖或校验记录无效。");
                if (legacyOutputs.Any(entry => entry.Key.Length != 64 || entry.Value == null ||
                    entry.Value.Any(id => !Features.ContainsKey(id)) || TruckSelectionError(entry.Value) != null))
                    throw new InvalidDataException("旧补丁校验记录无效。");
                if (appendFromSource != null && (appendFromSource.sourceOffset < 0 || appendFromSource.length <= 0 ||
                    (long)appendFromSource.sourceOffset + appendFromSource.length > SourceLength ||
                    appendFromSource.tailOffset < 0 || appendFromSource.tailOffset > tail.Length))
                    throw new InvalidDataException("补丁数据中的本地游戏数据范围无效。");
                if (Features.ContainsKey(MapObjectPicker) != MapObjectPickerKeyOffset.HasValue ||
                    MapObjectPickerKeyOffset.HasValue && !HasValidTailDword(MapObjectPickerKeyOffset.Value, DefaultMapObjectPickerKey))
                    throw new InvalidDataException("地图物件取样的快捷键记录无效。");
                if (record.shedCapacityOffsets != null)
                {
                    var offsets = record.shedCapacityOffsets;
                    if (!Features.ContainsKey(PlantOptions.FertilizerShedCapacity2000) ||
                        !new HashSet<string>(offsets.Keys, StringComparer.Ordinal).SetEquals(ShedCapacities.Keys))
                        throw new InvalidDataException("小屋容量记录无效。");
                    ShedCapacityOffsets = ShedCapacities.Keys.Select(key => offsets[key]).ToArray();
                    var orderedOffsets = ShedCapacityOffsets.OrderBy(offset => offset).ToArray();
                    if (ShedCapacityOffsets.Where((offset, index) =>
                        (MapObjectPickerKeyOffset.HasValue && Math.Abs((long)offset - MapObjectPickerKeyOffset.Value) < sizeof(int)) ||
                        !HasValidTailDword(offset, ShedCapacities.Default[index])).Any() ||
                        orderedOffsets.Skip(1).Where((offset, index) => (long)offset - orderedOffsets[index] < sizeof(int)).Any())
                        throw new InvalidDataException("小屋容量记录无效。");
                }
            }

            internal bool HasShedCapacitySlots
            {
                get {
                    return ShedCapacityOffsets != null || FertilizerShedLayout != null && FertilizerShedLayout.ShedCapacityOffsets != null ||
                        CropLogisticsLayout != null && CropLogisticsLayout.ShedCapacityOffsets != null ||
                        NativeEnhancementLayout != null && NativeEnhancementLayout.ShedCapacityOffsets != null;
                }
            }

            private static Build LoadExtension(Func<string, byte[]> readAppend, BuildRecord record, BuildRecord extension, IEnumerable<string> expected)
            {
                if (extension == null || extension.optionalLayout != null || extension.expandedLayout != null ||
                    extension.sprinklerLayout != null || extension.fertilizerShedLayout != null || extension.cropLogisticsLayout != null ||
                    extension.nativeEnhancementLayout != null || extension.previousNativeEnhancementLayout != null ||
                    extension.previousNativeEnhancementLayouts != null ||
                    extension.previousCropLogisticsLayout != null || extension.previousCropLogisticsLayouts != null ||
                    extension.sourceSha256 != record.sourceSha256 || extension.sourceLength != record.sourceLength ||
                    extension.tyrStaffMoraleInstalled != record.tyrStaffMoraleInstalled ||
                    extension.legacyOutputIndices != null || (extension.legacyOutputs != null && extension.legacyOutputs.Count > 0))
                    throw new InvalidDataException("附加补丁布局与原始游戏版本不一致。");
                return new Build(extension, expected, readAppend);
            }

            internal Build LayoutFor(HashSet<string> enabled)
            {
                if (NativeEnhancementLayout != null && UsesNativeEnhancements(enabled))
                    return NativeEnhancementLayout;
                if (CropLogisticsLayout != null && UsesCropLogistics(enabled))
                    return CropLogisticsLayout;
                if (FertilizerShedLayout != null && enabled.Contains(PlantOptions.FertilizerShedCapacity2000))
                    return FertilizerShedLayout;
                if (SprinklerLayout != null && enabled.Contains(PlantOptions.SprinklerAutoFertilize))
                    return SprinklerLayout;
                if (ExpandedLayout != null && ExpandedLayoutFeatures.Any(enabled.Contains))
                    return ExpandedLayout;
                if (OptionalLayout != null && enabled.Contains(OptionalFeature))
                    return OptionalLayout;
                return this;
            }

            internal bool UsesNativeEnhancements(HashSet<string> enabled)
            {
                return NativeEnhancementFeatures.Any(enabled.Contains) || nativeEnhancementTriggers.Any(enabled.Contains);
            }

            private bool HasValidTailDword(int offset, int expected)
            {
                if (offset < SourceLength || (long)offset + sizeof(int) > (long)SourceLength + OutputTailLength)
                    return false;
                var index = offset - SourceLength;
                if (appendFromSource != null && (long)index + sizeof(int) > appendFromSource.tailOffset)
                {
                    if (index < (long)appendFromSource.tailOffset + appendFromSource.length)
                        return false;
                    index -= appendFromSource.length;
                }
                return BitConverter.ToInt32(tail, index) == expected;
            }

            internal bool TryGetLegacyFeatures(string checksum, out string[] selected)
            {
                return legacyOutputs.TryGetValue(checksum, out selected);
            }

            internal void CopyTail(byte[] source, byte[] output)
            {
                if (appendFromSource == null)
                {
                    Buffer.BlockCopy(tail, 0, output, SourceLength, tail.Length);
                    return;
                }
                // Keep the existing runtime table in the player's installation.
                int offset = appendFromSource.tailOffset;
                int count = appendFromSource.length;
                Buffer.BlockCopy(tail, 0, output, SourceLength, offset);
                Buffer.BlockCopy(source, appendFromSource.sourceOffset, output, SourceLength + offset, count);
                Buffer.BlockCopy(tail, offset, output, SourceLength + offset + count, tail.Length - offset);
            }
        }

        internal sealed class Edit
        {
            public readonly int Offset;
            public readonly byte[] Before;
            public readonly byte[] After;

            public Edit(EditRecord record)
            {
                Offset = record.offset;
                Before = Convert.FromBase64String(record.before);
                After = Convert.FromBase64String(record.after);
                if (Offset < 0 || Before.Length == 0 || Before.Length != After.Length)
                    throw new InvalidDataException("补丁数据中的指令长度无效。");
            }
        }

        private sealed class OffsetSignature
        {
            internal readonly int Offset;
            internal readonly byte[][] Variants;

            internal OffsetSignature(SignatureRecord row)
            {
                Offset = row.offset;
                Variants = row.variants.Select(Convert.FromBase64String).ToArray();
                if (Offset < 0 || Variants.Length == 0 || Variants.Any(signature => signature.Length == 0))
                    throw new InvalidDataException("Tyr 冲突检测签名无效。");
            }
        }

        public sealed class CatalogRecord
        {
            public int schema { get; set; }
            public string[] featureOrder { get; set; }
            public string optionalFeature { get; set; }
            public string[] expandedLayoutFeatures { get; set; }
            public string[] nativeEnhancementFeatures { get; set; }
            public string[] nativeEnhancementTriggers { get; set; }
            public BuildRecord[] builds { get; set; }
            public SignatureRecord[] tyrStaffMoraleSignatures { get; set; }
            public CatalogRecord[] previousCatalogs { get; set; }
            public CatalogRecord previousCatalog { get; set; }
        }

        public sealed class BuildRecord
        {
            public string name { get; set; }
            public string sourceSha256 { get; set; }
            public int sourceLength { get; set; }
            public int? mapObjectPickerKeyOffset { get; set; }
            public Dictionary<string, int> shedCapacityOffsets { get; set; }
            public string allFeaturesSha256 { get; set; }
            public string truckCapacity8AllFeaturesSha256 { get; set; }
            public string truckCapacity16AllFeaturesSha256 { get; set; }
            public string longTruckFleetAllFeaturesSha256 { get; set; }
            public string append { get; set; }
            public SourceSpanRecord appendFromSource { get; set; }
            public EditRecord[] commonEdits { get; set; }
            public EditRecord[] conditionalCropEdits { get; set; }
            public Dictionary<string, EditRecord[]> features { get; set; }
            public Dictionary<string, string[]> legacyOutputs { get; set; }
            public Dictionary<string, int[]> legacyOutputIndices { get; set; }
            public bool tyrStaffMoraleInstalled { get; set; }
            public BuildRecord optionalLayout { get; set; }
            public BuildRecord expandedLayout { get; set; }
            public BuildRecord sprinklerLayout { get; set; }
            public BuildRecord fertilizerShedLayout { get; set; }
            public BuildRecord cropLogisticsLayout { get; set; }
            public BuildRecord nativeEnhancementLayout { get; set; }
            public BuildRecord previousNativeEnhancementLayout { get; set; }
            public BuildRecord[] previousNativeEnhancementLayouts { get; set; }
            public BuildRecord previousCropLogisticsLayout { get; set; }
            public BuildRecord[] previousCropLogisticsLayouts { get; set; }
        }

        public sealed class SignatureRecord
        {
            public int offset { get; set; }
            public string[] variants { get; set; }
        }

        public sealed class SourceSpanRecord
        {
            public int sourceOffset { get; set; }
            public int tailOffset { get; set; }
            public int length { get; set; }
        }

        public sealed class EditRecord
        {
            public int offset { get; set; }
            public string before { get; set; }
            public string after { get; set; }
        }
    }
}
