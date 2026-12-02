using System;
using System.Collections.Generic;
using System.Linq;

namespace PrisonQoL
{
    internal sealed class PlantOptions
    {
        internal const string AutoReplant = "plantAutoReplant";
        internal const string SearchProtection = "plantSearchProtection";
        internal const string SprinklerAutoFertilize = "sprinklerAutoFertilize";
        internal const string FertilizerShedCapacity2000 = "fertilizerShedCapacity2000";
        internal const string FertilizerBulkPurchase = "fertilizerBulkPurchase";
        internal const string FarmAutomationInterval = "farmAutomationInterval";
        internal const string SprinklerSeedSowing = "sprinklerSeedSowing";
        internal const string FarmAutomationPriority = "farmAutomationPriority";
        internal static readonly string[] GathererModes = Enumerable.Range(2, 9)
            .Select(multiplier => "autoGathererCapacity" + multiplier).ToArray();

        internal static bool IsGathererMode(string id)
        {
            return Array.IndexOf(GathererModes, id) >= 0;
        }
        internal static readonly string[] SearchCategoryIds = {
            "cropSearchProtectField", "cropSearchProtectAllotment", "cropSearchProtectFlowers", "cropSearchProtectFruit"
        };

        private const int AllCategories = (1 << 4) - 1;
        private const int ReplantBit = 1 << 4;
        private const int SearchProtectionBit = 1 << 5;
        private const int AllBits = AllCategories | ReplantBit | SearchProtectionBit;

        private readonly int value;

        internal PlantOptions(bool replant, bool searchProtection, int categories)
        {
            value = categories | (replant ? ReplantBit : 0) | (searchProtection ? SearchProtectionBit : 0);
        }

        private PlantOptions(int value)
        {
            this.value = value;
        }

        internal int Categories { get { return value & AllCategories; } }
        internal int PreferenceValue { get { return value; } }

        internal static PlantOptions ParsePreference(int value)
        {
            return value >= 0 && (value & ~AllBits) == 0 ? new PlantOptions(value) : null;
        }

        internal static bool IsSearchCategory(string id)
        {
            return Array.IndexOf(SearchCategoryIds, id) >= 0;
        }

        internal static bool IsPlantFeature(string id)
        {
            return id == AutoReplant || id == SearchProtection || IsSearchCategory(id);
        }

        internal static bool IsCropManagementFeature(string id)
        {
            return IsPlantFeature(id) || id == SprinklerAutoFertilize || id == FertilizerShedCapacity2000 ||
                id == FertilizerBulkPurchase || id == FarmAutomationInterval || id == SprinklerSeedSowing ||
                id == FarmAutomationPriority || IsGathererMode(id);
        }

        internal static int ReadCategories(Func<string, bool> isChecked)
        {
            int categories = 0;
            for (int index = 0; index < SearchCategoryIds.Length; index++)
                if (isChecked(SearchCategoryIds[index]))
                    categories |= 1 << index;
            return categories;
        }

        internal static PlantOptions ForDisplay(InstallStatus status)
        {
            if (status.PlantPreference != null)
                return status.PlantPreference;
            return status.Enabled.Any(IsPlantFeature) ? FromSelection(status.Enabled, null) : new PlantOptions(AllBits);
        }

        internal static PlantOptions FromSelection(HashSet<string> selection, PlantOptions previous)
        {
            bool protect = selection.Contains(SearchProtection);
            int categories = protect ? ReadCategories(selection.Contains) : previous == null ? AllCategories : previous.Categories;
            return new PlantOptions(selection.Contains(AutoReplant), protect, categories);
        }

        internal bool IsChecked(string id)
        {
            if (id == AutoReplant)
                return (value & ReplantBit) != 0;
            if (id == SearchProtection)
                return (value & SearchProtectionBit) != 0;
            int index = Array.IndexOf(SearchCategoryIds, id);
            return index >= 0 && (Categories & (1 << index)) != 0;
        }

        internal bool MatchesSelection(HashSet<string> selection)
        {
            bool protect = IsChecked(SearchProtection);
            return IsChecked(AutoReplant) == selection.Contains(AutoReplant) &&
                protect == selection.Contains(SearchProtection) &&
                (protect ? Categories : 0) == ReadCategories(selection.Contains);
        }

        internal bool SameAs(PlantOptions other)
        {
            return other != null && value == other.value;
        }
    }
}
