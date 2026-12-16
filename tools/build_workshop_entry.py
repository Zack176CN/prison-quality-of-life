"""Build the local Windows Workshop candidate only. No Steam credentials or upload."""
import argparse
import re
from pathlib import Path
from hashlib import sha256
import zipfile
from io import BytesIO

MANAGER = "Prison QoL.exe"
GUIDE = "README - Prison QoL.txt"
DIALOG = "data/dialogs/codex-mods.txt"
BOARDS = tuple(f"Guide/{language}/{subject}.png" for language in ("zh-CN", "en")
               for subject in ("farm", "staff", "cheats"))
FILES = ("manifest.txt", MANAGER, GUIDE, DIALOG, "README.zh-CN.txt", "Guide.html", *BOARDS)


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate_listing(folder, manifest):
    # Steam metadata can replace manifest.txt. The stock game separates Mods with ASCII commas.
    name = re.search(r'(?m)^Name\s+"([^"\r\n]+)"', manifest.decode("utf-8-sig"))
    require(name and "," not in name[1], "Use one name without commas")
    for suffix in ("", ".schinese"):
        title = (folder.parent / f"Workshop Title{suffix}.txt").read_text(encoding="utf-8-sig").strip()
        desc = (folder.parent / f"Workshop Description{suffix}.txt").read_text(encoding="utf-8-sig")
        require("," not in title and title == name[1], "Steam title must match the mod name and contain no comma")
        require(len(desc.replace("\n", "\r\n").encode("utf8")) < 8000, "Workshop description exceeds limit")
        require(r"mods\-451698453\data" not in desc, "Outdated installation path")
        chinese = suffix == ".schinese"
        action = "打开模组文件夹" if chinese else "Open Mods Folder"
        alternate = "Open Mods Folder" if chinese else "打开模组文件夹"
        require(alternate not in desc and '"' not in desc, "Mixed languages or invalid manifest quotes")
        require(("&l=english]" if chinese else "&l=schinese]") in desc, "Missing language switch")
        require(("Features.zh-CN.md" if chinese else "Features.en.md") in desc, "Wrong feature guide")
        for term in (action, title, "Prison QoL.exe", "-451698453"):
            require(term in desc[:350], f"Missing opening instructions for {term}")


def build(folder, output, manager):
    """Use an explicit list so old nested executables and private data cannot slip in."""
    folder = folder.resolve(strict=True)
    require(not output.exists() and not output.resolve().is_relative_to(folder), "Choose a new file outside the staging directory")
    executables = [p.relative_to(folder).as_posix() for p in folder.rglob("*") if p.suffix.lower() == ".exe"]
    require(executables == [MANAGER], "There must be exactly one manager at the mod root")
    data = {}
    for name in FILES:
        src = folder / name
        require(src.resolve(strict=True).is_relative_to(folder) and src.is_file(), name)
        data[name] = src.read_bytes()
        require(data[name], f"Empty {name}")
    require(data[MANAGER] == manager.read_bytes() and data[MANAGER].startswith(b"MZ"), "Manager does not match the build")
    validate_listing(folder, data["manifest.txt"])
    require(b"F3843268843" in data["manifest.txt"] and b"Open Mods Folder" in data["manifest.txt"], "Unexpected manifest")
    require(sha256(data[DIALOG]).hexdigest() == 'b136749536c20b1a4e0dc70e9f0723abcc980e1dc6f14172445144b434510add', "Revalidate the stock menu layout for build 10630057")
    require(b"Open Mods Folder" in data[GUIDE] and "打开模组文件夹" in data["README.zh-CN.txt"].decode("utf8"), "Guide mismatch")
    require(b"navigator.language" in data["Guide.html"] and b"button.onclick" in data["Guide.html"], "Guide switch missing")
    require(len({data[key] for key in BOARDS}) == len(BOARDS), "Duplicate gallery board")
    for key in BOARDS:
        require(data[key].startswith(b"\x89PNG\r\n\x1a\n") and key.encode() in data["Guide.html"], key)
    # Steam supplies thumbnail.png independently of the .mod.
    buf = BytesIO()
    with zipfile.ZipFile(buf, "w") as archive:
        for key in FILES:
            entry = zipfile.ZipInfo(key, (2026, 12, 16, 0, 0, 0))
            entry.create_system = 0
            entry.external_attr = 0x20
            archive.writestr(entry, data[key], zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(buf) as archive:
        require(archive.testzip() is None and list(FILES) == archive.namelist(), "Archive integrity failure")
        for key in FILES:
            require(archive.read(key) == data[key], key)
    payload = buf.getvalue()
    require(len(payload) < 10_000_000, "Workshop size target exceeded")
    with output.open("xb") as fp:
        fp.write(payload)
    print(output.name, len(payload), sha256(payload).hexdigest())


if __name__ == "__main__":
    project = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--folder", type=Path, default=project / "workshop" / "PAQualityOfLife")
    args = parser.parse_args()
    build(args.folder, args.output, project / MANAGER)
