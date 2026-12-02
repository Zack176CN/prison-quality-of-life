using System;
using System.Globalization;
using System.Linq;

namespace PrisonQoL
{
    internal sealed class ShedCapacities
    {
        internal const int Minimum = 1;
        internal const int Maximum = 5000;
        internal static readonly string[] Keys = { "fertilizer", "fruitSeeds", "cropSeeds" };
        internal static readonly ShedCapacities Default = new ShedCapacities(2000, 200, 500);
        private readonly int[] values;

        internal ShedCapacities(int fertilizer, int fruitSeeds, int cropSeeds)
        {
            values = new[] { fertilizer, fruitSeeds, cropSeeds };
            if (!values.All(IsValid))
                throw new ArgumentOutOfRangeException("capacities");
        }

        internal int this[int index] { get { return values[index]; } }

        internal static bool IsValid(int capacity)
        {
            return capacity >= Minimum && capacity <= Maximum;
        }

        internal bool SameAs(ShedCapacities other)
        {
            return other != null && values.SequenceEqual(other.values);
        }

        internal string PreferenceValue
        {
            get { return String.Join(",", values.Select(value => value.ToString(CultureInfo.InvariantCulture))); }
        }

        internal static ShedCapacities ParsePreference(string value)
        {
            if (value == null)
                return null;
            var parts = value.Split(',');
            var parsed = new int[Keys.Length];
            if (parts.Length != parsed.Length)
                return null;
            for (int index = 0; index < parts.Length; index++)
            {
                if (!Int32.TryParse(parts[index], NumberStyles.None, CultureInfo.InvariantCulture, out parsed[index]) ||
                    !IsValid(parsed[index]))
                    return null;
            }
            return new ShedCapacities(parsed[0], parsed[1], parsed[2]);
        }
    }
}
