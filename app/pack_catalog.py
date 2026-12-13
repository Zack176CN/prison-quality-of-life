"""Pack the complete catalog as QCP1-framed gzip of the QCD1 dictionary format.

Only representation changes: object order, every layout and every history entry
survive a byte-checked round trip to canonical UTF-8 JSON. No third-party modules.
"""

from __future__ import annotations

import argparse
import base64
import gzip
import hashlib
import io
import json
import os
from pathlib import Path
import struct
import tempfile


MAGIC = b"QCD1"
FRAME_MAGIC = b"QCP1"
FRAME_BYTES = 40  # magic, uint32 LE gzip length, SHA-256 of the exact gzip bytes
BLOCK_BYTES = 96
MAX_JSON_BYTES = 128 * 1024 * 1024
MAX_NODES = 1_000_000
MAX_CHUNKS = 2_000_000
MAX_DEPTH = 128
EXE_BUDGET_BYTES = 10_000_000
U32 = struct.Struct("<I")


def json_bytes(value):
    return json.dumps(value, ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode("utf-8")


def unique_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise ValueError(f"Duplicate JSON property: {key}")
        result[key] = value
    return result


def reject_constant(value):
    raise ValueError(f"Non-standard JSON number: {value}")


def encode(document):
    nodes, node_ids, chunks, chunk_ids, append_ids = [], {}, [], {}, {}

    def intern(key, node):
        if key not in node_ids:
            node_ids[key] = len(nodes)
            nodes.append(node)
        return node_ids[key]

    def visit(value, field=None, depth=0):
        if depth > MAX_DEPTH:
            raise ValueError("Catalog nesting exceeds the decoder limit")
        if isinstance(value, dict):
            pairs = tuple((visit(key, depth=depth + 1), visit(item, key, depth + 1))
                          for key, item in value.items())
            refs = tuple(index for pair in pairs for index in pair)
            return intern((b"o", refs), (b"o", refs))
        if isinstance(value, list):
            refs = tuple(visit(item, depth=depth + 1) for item in value)
            return intern((b"a", refs), (b"a", refs))
        if isinstance(value, str) and field == "append":
            if value not in append_ids:
                data = base64.b64decode(value, validate=True)
                if base64.b64encode(data).decode("ascii") != value:
                    raise ValueError("Catalog append is not canonical Base64")
                refs = []
                for offset in range(0, len(data), BLOCK_BYTES):
                    part = data[offset:offset + BLOCK_BYTES]
                    if part not in chunk_ids:
                        chunk_ids[part] = len(chunks)
                        chunks.append(part)
                    refs.append(chunk_ids[part])
                refs = tuple(refs)
                append_ids[value] = intern((b"b", refs), (b"b", refs))
            return append_ids[value]
        if isinstance(value, str):
            if value not in node_ids:
                return intern(value, (b"s", json_bytes(value)))
            return node_ids[value]
        literal = json_bytes(value)
        return intern((b"v", literal), (b"v", literal))

    root = visit(document)
    if not 1 <= len(nodes) <= MAX_NODES or len(chunks) > MAX_CHUNKS:
        raise ValueError("Catalog dictionary exceeds the decoder limits")
    # Historical layouts share code sequences even when their 96-byte boundaries
    # shift. Keep blocks with the same smallest 12-byte window near each other
    # so gzip can reuse those sequences within its 32 KiB history.
    def chunk_key(block):
        return min((block[i:i + 12] for i in range(len(block) - 11)), default=block)

    chunks.sort(key=chunk_key)
    wire_ids = [0] * len(chunks)
    for wire_id, block in enumerate(chunks):
        wire_ids[chunk_ids[block]] = wire_id
    output = io.BytesIO()
    output.write(MAGIC)
    output.write(U32.pack(root) + U32.pack(len(nodes)) + U32.pack(len(chunks)))
    for tag, value in nodes:
        output.write(tag + U32.pack(len(value)))
        if tag in (b"s", b"v"):
            output.write(value)
        else:
            if tag == b"b":
                value = (wire_ids[index] for index in value)
            for index in value:
                output.write(U32.pack(index))
    for chunk in chunks:
        output.write(bytes((len(chunk),)) + chunk)
    return output.getvalue(), len(nodes), len(chunks)


def verify_roundtrip(binary, expected):
    """Independently read the wire representation and compare every JSON byte."""
    stream = io.BytesIO(binary)

    def read(size):
        value = stream.read(size)
        if len(value) != size:
            raise ValueError("Truncated catalog representation")
        return value

    def integer():
        return U32.unpack(read(4))[0]

    if read(4) != MAGIC:
        raise ValueError("Unexpected catalog representation")
    root, node_count, chunk_count = integer(), integer(), integer()
    if not 1 <= node_count <= MAX_NODES or chunk_count > MAX_CHUNKS or root >= node_count:
        raise ValueError("Invalid catalog dictionary counts")
    nodes = []
    for index in range(node_count):
        tag, count = read(1), integer()
        if tag in (b"s", b"v"):
            if count > MAX_JSON_BYTES:
                raise ValueError("Oversized JSON literal")
            value = read(count)
        elif tag in (b"o", b"a", b"b"):
            if tag == b"o" and count % 2:
                raise ValueError("Invalid object pairs")
            if count > len(binary) // 4:
                raise ValueError("Oversized reference array")
            value = struct.unpack(f"<{count}I", read(count * U32.size))
            limit = chunk_count if tag == b"b" else index
            if any(ref >= limit for ref in value):
                raise ValueError("Invalid or cyclic catalog reference")
        else:
            raise ValueError("Unknown catalog node tag")
        nodes.append((tag, value))
    chunks = []
    for _ in range(chunk_count):
        size = read(1)[0]
        if not 1 <= size <= BLOCK_BYTES:
            raise ValueError("Invalid binary chunk length")
        chunks.append(read(size))
    if stream.read(1):
        raise ValueError("Trailing catalog data")

    cursor = 0
    digest = hashlib.sha256()

    def write(piece):
        nonlocal cursor
        if expected[cursor:cursor + len(piece)] != piece:
            raise ValueError("Catalog round trip changed JSON bytes")
        cursor += len(piece)
        digest.update(piece)

    def emit(index, depth=0):
        if depth > MAX_DEPTH:
            raise ValueError("Catalog nesting exceeds the decoder limit")
        tag, value = nodes[index]
        if tag in (b"s", b"v"):
            write(value)
        elif tag == b"b":
            write(b'"' + base64.b64encode(b"".join(chunks[ref] for ref in value)) + b'"')
        else:
            is_object = tag == b"o"
            write(b"{" if is_object else b"[")
            for offset, ref in enumerate(value):
                if offset:
                    write(b":" if is_object and offset % 2 else b",")
                emit(ref, depth + 1)
            write(b"}" if is_object else b"]")

    emit(root)
    if cursor != len(expected):
        raise ValueError("Catalog round trip changed JSON length")
    return digest.hexdigest()


def atomic_write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile(dir=path.parent, prefix=".catalog-", suffix=".tmp", delete=False) as file:
            temporary = Path(file.name)
            file.write(data)
            file.flush()
            os.fsync(file.fileno())
        if temporary.read_bytes() != data:
            raise OSError("Written catalog resource failed verification")
        os.replace(temporary, path)
    finally:
        if temporary is not None and temporary.exists():
            temporary.unlink()


def pack(source, destination):
    source, destination = source.resolve(), destination.resolve()
    if source == destination:
        raise ValueError("Catalog input and packed output must be different files")
    original = source.read_bytes()
    document = json.loads(original.decode("utf-8-sig"), object_pairs_hook=unique_object,
                          parse_constant=reject_constant)
    canonical = json_bytes(document)
    if len(canonical) > MAX_JSON_BYTES:
        raise ValueError("Expanded catalog exceeds the 128 MiB decoder limit")
    binary, node_count, chunk_count = encode(document)
    canonical_hash = verify_roundtrip(binary, canonical)
    payload = gzip.compress(binary, compresslevel=9, mtime=0)
    packed = FRAME_MAGIC + U32.pack(len(payload)) + hashlib.sha256(payload).digest() + payload
    if len(packed) >= EXE_BUDGET_BYTES:
        raise ValueError("Packed catalog alone reaches the 10,000,000-byte EXE budget")
    if (packed[:4] != FRAME_MAGIC or U32.unpack(packed[4:8])[0] != len(packed) - FRAME_BYTES or
            hashlib.sha256(packed[FRAME_BYTES:]).digest() != packed[8:FRAME_BYTES]):
        raise ValueError("Catalog frame round trip failed")
    if gzip.decompress(packed[FRAME_BYTES:]) != binary:
        raise ValueError("Catalog gzip round trip failed")
    if source.read_bytes() != original:
        raise ValueError("Catalog source changed while packing")
    atomic_write(destination, packed)
    return {
        "format": "QCP1/QCD1+gzip", "frameBytes": FRAME_BYTES, "blockBytes": BLOCK_BYTES,
        "sourceBytes": len(original), "sourceSha256": hashlib.sha256(original).hexdigest(),
        "canonicalBytes": len(canonical), "canonicalSha256": canonical_hash,
        "binaryBytes": len(binary), "nodeCount": node_count, "chunkCount": chunk_count,
        "gzipBytes": len(payload), "gzipSha256": hashlib.sha256(payload).hexdigest(),
        "packedBytes": len(packed), "packedSha256": hashlib.sha256(packed).hexdigest(),
        "roundtripBytesEqual": True,
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Complete original catalog JSON")
    parser.add_argument("destination", type=Path, help="QCP1-framed catalog resource")
    parser.add_argument("--receipt", type=Path, help="Optional local JSON verification receipt")
    args = parser.parse_args()
    try:
        if args.receipt and args.receipt.resolve() in (args.source.resolve(), args.destination.resolve()):
            raise ValueError("Receipt must not replace an input or packed resource")
        result = pack(args.source, args.destination)
        if args.receipt:
            atomic_write(args.receipt.resolve(), (json.dumps(result, indent=2) + "\n").encode("utf-8"))
        print(json.dumps(result))
    except (OSError, ValueError, RecursionError) as error:
        parser.exit(1, f"Catalog packing failed: {error}\n")


if __name__ == "__main__":
    main()
