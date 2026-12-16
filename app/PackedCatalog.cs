using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;
using System.Security.Cryptography;
using System.Text;
using System.Web.Script.Serialization;

namespace PrisonQoL
{
    // QCP1 frames one trusted-encoder gzip payload by exact length and SHA256.
    // Its QCD1 body is an ordered JSON DAG with a binary block dictionary.
    // Child nodes precede their parents. Binary references address dictionary blocks.
    public static class PackedCatalog
    {
        private const int MaximumPackedBytes = 64 * 1024 * 1024;
        private const int MaximumExpandedBytes = 144 * 1024 * 1024;
        private const int MaximumEntries = 1000000;
        private const int MaximumReferences = 8000000;
        private const int MaximumDepth = 128;
        private static readonly byte[] Quote = { 34 }, Comma = { 44 }, Colon = { 58 };
        private static readonly byte[] OpenObject = { 123 }, CloseObject = { 125 };
        private static readonly byte[] OpenArray = { 91 }, CloseArray = { 93 };
        private static readonly UTF8Encoding StrictUtf8 = new UTF8Encoding(false, true);

        private sealed class Node
        {
            internal byte Tag;
            internal byte[] Literal;
            internal int[] References;
            internal long Length;
            internal int Depth;
        }

        public static PatchCatalog LoadEmbedded(Stream resource)
        {
            Node[] nodes;
            byte[][] blocks;
            int root;
            ReadGraph(resource, out nodes, out blocks, out root);
            // Read the same JSON structure with short references for long binary strings.
            // The Framework parser still enforces its configured member and recursion limits.
            if (CanUseBinaryReferences(nodes))
            {
                var references = new BinaryReferences();
                try
                {
                    using (var json = new JsonStream(Expand(root, nodes, blocks, references).GetEnumerator(), -1))
                    using (var reader = new StreamReader(json, Encoding.UTF8))
                    {
                        var serializer = new JavaScriptSerializer { MaxJsonLength = MaximumExpandedBytes };
                        var model = references.Restore(serializer.DeserializeObject(reader.ReadToEnd()));
                        var record = serializer.ConvertToType<PatchCatalog.CatalogRecord>(model);
                        return PatchCatalog.FromRecord(record, references.ReadAppend);
                    }
                }
                // Framework diagnostics can quote the JSON and its character positions.
                // Repeat a rejected conversion on the original text to preserve those diagnostics.
                catch (ArgumentException) { }
                catch (InvalidOperationException) { }
            }
            using (var json = OpenJson(root, nodes, blocks))
                return PatchCatalog.Load(json);
        }

        public static Stream Decode(Stream resource)
        {
            Node[] nodes;
            byte[][] blocks;
            int root;
            ReadGraph(resource, out nodes, out blocks, out root);
            return OpenJson(root, nodes, blocks);
        }

        private static Stream OpenJson(int root, Node[] nodes, byte[][] blocks)
        {
            return new JsonStream(Expand(root, nodes, blocks).GetEnumerator(), nodes[root].Length);
        }

        private static void ReadGraph(Stream resource, out Node[] nodes, out byte[][] blocks, out int root)
        {
            if (resource == null) throw Invalid("Missing embedded catalog.");
            try
            {
                int payloadLength;
                byte[] payloadHash;
                using (var frame = new BinaryReader(resource, Encoding.UTF8, true))
                {
                    if (frame.ReadUInt32() != 0x31504351) throw Invalid("Unknown catalog frame.");
                    payloadLength = ReadCount(frame, MaximumPackedBytes);
                    if (payloadLength < 18) throw Invalid("Invalid gzip payload length.");
                    payloadHash = ReadExactly(frame, 32);
                }
                using (var compressed = new TrailerStream(resource, payloadLength, payloadHash))
                using (var gzip = new GZipStream(compressed, CompressionMode.Decompress, true))
                using (var checkedData = new CheckedStream(gzip))
                using (var reader = new BinaryReader(checkedData, Encoding.UTF8, true))
                {
                    if (reader.ReadUInt32() != 0x31444351) throw Invalid("Unknown catalog format.");
                    root = ReadCount(reader, MaximumEntries);
                    int nodeCount = ReadCount(reader, MaximumEntries);
                    int blockCount = ReadCount(reader, MaximumEntries);
                    if (nodeCount == 0 || root >= nodeCount) throw Invalid("Invalid catalog root.");
                    nodes = new Node[nodeCount];
                    blocks = new byte[blockCount][];
                    int references = 0;
                    for (int index = 0; index < nodeCount; index++)
                    {
                        var node = new Node { Tag = reader.ReadByte() };
                        int count = ReadCount(reader, MaximumPackedBytes);
                        if (node.Tag == 's' || node.Tag == 'v')
                        {
                            if (count == 0) throw Invalid("Empty JSON literal.");
                            node.Literal = ReadExactly(reader, count);
                            ValidateLiteral(node);
                        }
                        else if (node.Tag == 'a' || node.Tag == 'o' || node.Tag == 'b')
                        {
                            if (count > MaximumReferences - references) throw Invalid("Too many references.");
                            references += count;
                            if (node.Tag == 'o' && count % 2 != 0) throw Invalid("Incomplete object pair.");
                            node.References = new int[count];
                            for (int item = 0; item < count; item++)
                            {
                                int target = ReadCount(reader, node.Tag == 'b' ? blockCount : index);
                                if (target >= (node.Tag == 'b' ? blockCount : index))
                                    throw Invalid("Invalid or cyclic catalog reference.");
                                if (node.Tag == 'o' && item % 2 == 0 && nodes[target].Tag != 's')
                                    throw Invalid("Object key must be a string.");
                                node.References[item] = target;
                            }
                        }
                        else throw Invalid("Unknown catalog node.");
                        nodes[index] = node;
                    }
                    for (int index = 0; index < blockCount; index++)
                    {
                        int length = reader.ReadByte();
                        if (length == 0 || length > 96) throw Invalid("Invalid binary block length.");
                        blocks[index] = ReadExactly(reader, length);
                    }
                    if (checkedData.ReadByte() != -1) throw Invalid("Trailing catalog data.");
                    // GZipStream on some Framework versions tolerates a truncated footer.
                    // Independently require the actual gzip trailer and verify CRC/ISIZE.
                    compressed.Finish();
                    if (compressed.BytesRead < 18 || compressed.FooterValue(0) != checkedData.Crc ||
                        compressed.FooterValue(4) != (uint)checkedData.BytesRead)
                        throw Invalid("Truncated or damaged gzip catalog.");
                }
                ValidateGraph(nodes, blocks);
                if (nodes[root].Tag != 'o') throw Invalid("Catalog root must be an object.");
            }
            catch (EndOfStreamException error) { throw Invalid("Truncated catalog.", error); }
            catch (DecoderFallbackException error) { throw Invalid("Invalid catalog text.", error); }
            catch (OverflowException error) { throw Invalid("Catalog size overflow.", error); }
            catch (IOException error)
            {
                throw Invalid("Cannot read embedded catalog.", error);
            }
            finally { resource.Dispose(); }
        }

        private static bool CanUseBinaryReferences(Node[] nodes)
        {
            foreach (var node in nodes)
            {
                if (node.Tag != 's') continue;
                // An input string must never be mistaken for a generated reference. Escapes
                // may spell the prefix or the Framework's special type and date syntax.
                if (node.Literal[1] == '~' || Array.IndexOf(node.Literal, (byte)'\\') >= 0 ||
                    (node.Literal.Length == 8 && StrictUtf8.GetString(node.Literal) == "\"__type\""))
                    return false;
            }
            return true;
        }

        private sealed class BinaryReferences
        {
            private readonly Dictionary<string, string> encodedByReference = new Dictionary<string, string>(StringComparer.Ordinal);
            private readonly Dictionary<string, byte[]> bytesByValue = new Dictionary<string, byte[]>(StringComparer.Ordinal);

            internal byte[] Reference(int index, Node node, byte[][] blocks)
            {
                string key = "~" + index.ToString(System.Globalization.CultureInfo.InvariantCulture);
                if (!encodedByReference.ContainsKey(key))
                {
                    int length = 0;
                    foreach (int target in node.References) length += blocks[target].Length;
                    var bytes = new byte[length];
                    int offset = 0;
                    foreach (int target in node.References)
                    {
                        byte[] block = blocks[target];
                        Buffer.BlockCopy(block, 0, bytes, offset, block.Length);
                        offset += block.Length;
                    }
                    string encoded = Convert.ToBase64String(bytes);
                    encodedByReference.Add(key, encoded);
                    bytesByValue[encoded] = bytes;
                }
                return Encoding.ASCII.GetBytes("\"" + key + "\"");
            }

            internal object Restore(object value)
            {
                var text = value as string;
                string encoded;
                if (text != null && text.Length != 0 && text[0] == '~' && encodedByReference.TryGetValue(text, out encoded))
                    return encoded;
                var items = value as object[];
                if (items != null)
                    for (int i = 0; i < items.Length; ++i) items[i] = Restore(items[i]);
                var members = value as Dictionary<string, object>;
                if (members != null)
                    foreach (string key in new List<string>(members.Keys)) members[key] = Restore(members[key]);
                return value;
            }

            internal byte[] ReadAppend(string encoded)
            {
                byte[] bytes;
                return encoded != null && bytesByValue.TryGetValue(encoded, out bytes) ? bytes : Convert.FromBase64String(encoded);
            }
        }

        private static int ReadCount(BinaryReader reader, int maximum)
        {
            uint value = reader.ReadUInt32();
            if (value > maximum) throw Invalid("Catalog count exceeds its limit.");
            return (int)value;
        }

        private static byte[] ReadExactly(BinaryReader reader, int count)
        {
            byte[] bytes = reader.ReadBytes(count);
            if (bytes.Length != count) throw new EndOfStreamException();
            return bytes;
        }

        private static void ValidateLiteral(Node node)
        {
            string text = StrictUtf8.GetString(node.Literal);
            if (node.Tag == 's')
            {
                // Validate all string escapes and controls, without allocating parsed strings.
                if (text.Length < 2 || text[0] != '"' || text[text.Length - 1] != '"')
                    throw Invalid("Invalid string literal.");
                for (int i = 1; i < text.Length - 1; i++)
                {
                    char c = text[i];
                    if (c < 32 || c == '"') throw Invalid("Invalid string character.");
                    if (c != '\\') continue;
                    if (++i >= text.Length - 1) throw Invalid("Incomplete string escape.");
                    c = text[i];
                    if (c == 'u')
                    {
                        for (int digit = 0; digit < 4; digit++)
                        {
                            if (++i >= text.Length - 1 || !Uri.IsHexDigit(text[i]))
                                throw Invalid("Invalid Unicode escape.");
                        }
                    }
                    else if ("\"\\/bfnrt".IndexOf(c) < 0) throw Invalid("Invalid string escape.");
                }
            }
            else if (text != "true" && text != "false" && text != "null" &&
                !System.Text.RegularExpressions.Regex.IsMatch(text,
                    @"\A-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?\z"))
                throw Invalid("Invalid scalar literal.");
        }

        private static void ValidateGraph(Node[] nodes, byte[][] blocks)
        {
            foreach (var node in nodes)
            {
                long length = node.Literal == null ? 2 : node.Literal.Length;
                int depth = 1;
                if (node.Tag == 'b')
                {
                    long binary = 0;
                    foreach (int target in node.References) binary += blocks[target].Length;
                    length += ((binary + 2) / 3) * 4;
                }
                else if (node.References != null)
                {
                    foreach (int target in node.References)
                    {
                        length += nodes[target].Length;
                        depth = Math.Max(depth, nodes[target].Depth + 1);
                    }
                    length += Math.Max(0, node.References.Length - 1);
                }
                if (length > MaximumExpandedBytes || depth > MaximumDepth)
                    throw Invalid("Expanded catalog exceeds its limit.");
                node.Length = length;
                node.Depth = depth;
            }
        }

        private static IEnumerable<byte[]> Expand(int index, Node[] nodes, byte[][] blocks, BinaryReferences references = null)
        {
            Node node = nodes[index];
            if (node.Literal != null) { yield return node.Literal; yield break; }
            if (node.Tag == 'b')
            {
                // Even the longest reference is shorter than this JSON value.
                if (references != null && node.Length >= 16)
                {
                    yield return references.Reference(index, node, blocks);
                    yield break;
                }
                yield return Quote;
                // Encode concatenated blocks in bounded, three-byte-aligned batches.
                byte[] buffer = new byte[3072];
                int used = 0;
                foreach (int target in node.References)
                {
                    byte[] block = blocks[target];
                    int position = 0;
                    while (position < block.Length)
                    {
                        int count = Math.Min(buffer.Length - used, block.Length - position);
                        Buffer.BlockCopy(block, position, buffer, used, count);
                        used += count;
                        position += count;
                        if (used == buffer.Length)
                        {
                            yield return Encoding.ASCII.GetBytes(Convert.ToBase64String(buffer));
                            used = 0;
                        }
                    }
                }
                if (used != 0) yield return Encoding.ASCII.GetBytes(Convert.ToBase64String(buffer, 0, used));
                yield return Quote;
                yield break;
            }
            bool obj = node.Tag == 'o';
            yield return obj ? OpenObject : OpenArray;
            for (int item = 0; item < node.References.Length; item++)
            {
                if (item != 0) yield return obj && item % 2 == 1 ? Colon : Comma;
                foreach (byte[] segment in Expand(node.References[item], nodes, blocks, references)) yield return segment;
            }
            yield return obj ? CloseObject : CloseArray;
        }

        private sealed class JsonStream : Stream
        {
            private IEnumerator<byte[]> segments;
            private byte[] current;
            private int offset;
            private long position;
            private readonly long length;
            internal JsonStream(IEnumerator<byte[]> segments, long length) { this.segments = segments; this.length = length; }
            public override int Read(byte[] buffer, int start, int count)
            {
                if (segments == null) throw new ObjectDisposedException("JsonStream");
                if (buffer == null) throw new ArgumentNullException("buffer");
                if (start < 0 || count < 0 || start > buffer.Length - count) throw new ArgumentOutOfRangeException();
                int copied = 0;
                while (copied < count)
                {
                    if (current == null || offset == current.Length)
                    {
                        if (!segments.MoveNext()) break;
                        current = segments.Current;
                        offset = 0;
                    }
                    int take = Math.Min(count - copied, current.Length - offset);
                    Buffer.BlockCopy(current, offset, buffer, start + copied, take);
                    offset += take;
                    copied += take;
                }
                position += copied;
                return copied;
            }
            protected override void Dispose(bool disposing)
            {
                if (disposing && segments != null) segments.Dispose();
                segments = null;
                current = null;
                base.Dispose(disposing);
            }
            public override bool CanRead { get { return segments != null; } }
            public override bool CanSeek { get { return false; } }
            public override bool CanWrite { get { return false; } }
            public override long Length { get { if (length < 0) throw new NotSupportedException(); return length; } }
            public override long Position { get { return position; } set { throw new NotSupportedException(); } }
            public override void Flush() { }
            public override long Seek(long value, SeekOrigin origin) { throw new NotSupportedException(); }
            public override void SetLength(long value) { throw new NotSupportedException(); }
            public override void Write(byte[] buffer, int start, int count) { throw new NotSupportedException(); }
        }

        private abstract class ReadOnlyStream : Stream
        {
            protected readonly Stream Inner;
            protected ReadOnlyStream(Stream inner) { Inner = inner; }
            public override bool CanRead { get { return true; } }
            public override bool CanSeek { get { return false; } }
            public override bool CanWrite { get { return false; } }
            public override long Length { get { throw new NotSupportedException(); } }
            public override long Position { get { throw new NotSupportedException(); } set { throw new NotSupportedException(); } }
            public override void Flush() { }
            public override long Seek(long value, SeekOrigin origin) { throw new NotSupportedException(); }
            public override void SetLength(long value) { throw new NotSupportedException(); }
            public override void Write(byte[] buffer, int start, int count) { throw new NotSupportedException(); }
        }

        private sealed class TrailerStream : ReadOnlyStream
        {
            private readonly byte[] tail = new byte[8];
            private readonly int payloadLength;
            private readonly byte[] expectedHash;
            private readonly SHA256 hash = SHA256.Create();
            internal long BytesRead;
            internal TrailerStream(Stream inner, int payloadLength, byte[] expectedHash) : base(inner)
            {
                this.payloadLength = payloadLength;
                this.expectedHash = expectedHash;
            }
            public override int Read(byte[] buffer, int start, int count)
            {
                int wanted = (int)Math.Min(count, payloadLength - BytesRead);
                if (wanted == 0) return 0;
                int read = Inner.Read(buffer, start, wanted);
                if (read == 0) throw new EndOfStreamException();
                BytesRead += read;
                hash.TransformBlock(buffer, start, read, buffer, start);
                if (read >= 8) Buffer.BlockCopy(buffer, start + read - 8, tail, 0, 8);
                else if (read != 0)
                {
                    Buffer.BlockCopy(tail, read, tail, 0, 8 - read);
                    Buffer.BlockCopy(buffer, start, tail, 8 - read, read);
                }
                return read;
            }
            internal void Finish()
            {
                byte[] buffer = new byte[4096];
                while (Read(buffer, 0, buffer.Length) != 0) { }
                if (BytesRead != payloadLength || Inner.ReadByte() != -1)
                    throw Invalid("Truncated or trailing framed catalog data.");
                hash.TransformFinalBlock(new byte[0], 0, 0);
                int difference = 0;
                for (int i = 0; i < expectedHash.Length; i++) difference |= expectedHash[i] ^ hash.Hash[i];
                if (difference != 0) throw Invalid("Catalog payload checksum mismatch.");
            }
            internal uint FooterValue(int offset)
            {
                return (uint)(tail[offset] | tail[offset + 1] << 8 | tail[offset + 2] << 16 | tail[offset + 3] << 24);
            }
            protected override void Dispose(bool disposing)
            {
                if (disposing) { hash.Dispose(); Inner.Dispose(); }
                base.Dispose(disposing);
            }
        }

        private sealed class CheckedStream : ReadOnlyStream
        {
            private static readonly uint[] CrcTable = MakeCrcTable();
            private uint crc = 0xffffffff;
            internal long BytesRead;
            internal uint Crc { get { return ~crc; } }
            internal CheckedStream(Stream inner) : base(inner) { }
            public override int Read(byte[] buffer, int start, int count)
            {
                int read = Inner.Read(buffer, start, count);
                BytesRead += read;
                if (BytesRead > MaximumPackedBytes) throw Invalid("Packed catalog exceeds its limit.");
                for (int i = start; i < start + read; i++) crc = CrcTable[(crc ^ buffer[i]) & 255] ^ (crc >> 8);
                return read;
            }
            private static uint[] MakeCrcTable()
            {
                var table = new uint[256];
                for (uint index = 0; index < table.Length; index++)
                {
                    uint value = index;
                    for (int bit = 0; bit < 8; bit++) value = (value & 1) != 0 ? 0xedb88320 ^ (value >> 1) : value >> 1;
                    table[index] = value;
                }
                return table;
            }
        }

        private static InvalidDataException Invalid(string message) { return new InvalidDataException(message); }
        private static InvalidDataException Invalid(string message, Exception error) { return new InvalidDataException(message, error); }
    }
}
