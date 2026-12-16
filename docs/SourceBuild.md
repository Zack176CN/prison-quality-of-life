# 1.6.23 管理器源码构建 / Build the 1.6.23 manager

[简体中文](../README.md) · [English](../README.en.md) · [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)

本步骤供开发者编译 Windows 管理器。请准备对应版本源码和从创意工坊取得的原始 1.6.23 管理器。需要 64 位 Windows PowerShell 5.1、Windows .NET Framework 4.x 的 64 位 C# 编译器和可通过 `python` 调用的 Python 3.10 或更高版本。进入仓库根目录，用下方命令指定本机的工坊文件。

Developers need the matching sources, the original 1.6.23 Workshop manager, Windows PowerShell 5.1 x64, the .NET Framework 4.x x64 C# compiler and Python 3.10 or later on PATH as `python`. Run this in the repository root. Adjust the Workshop path if needed.

```powershell
$manager = Join-Path $env:LOCALAPPDATA 'Introversion\Prison Architect\mods\-451698453\Prison QoL.exe'
.\tools\Prepare-1623.ps1 -Manager $manager
```

**1.6.23 Workshop SHA-256**

`CE6DBD329747019D882F5B623F9BE270AC0679D2C9873CD7862EE4264B3113F6`

脚本拒绝其他版本和已修改的文件。它先核验输入文件，再从相同字节读取 14 档图标和完整目录，核对二者哈希。每次在 `build/manager-1.6.23-<id>/` 新建一份源码副本，调用其中的 `app/Build-App.ps1` 编译并验证，输出 `Prison QoL.exe`。本地构建目录只供开发使用，请勿提交。脚本不运行管理器主界面或游戏，也不修改游戏文件。原生补丁沿用已发布的内容，修改原生源码需要另外构建。编译结果的文件哈希可能与发行版不同。

The helper rejects modified or different versions. It verifies the input hash, extracts the 14-size icon and full catalog from those same bytes, then verifies both resources. Each invocation copies sources into a new `build/manager-1.6.23-<id>/` folder. Its copy of `app/Build-App.ps1` builds and verifies `Prison QoL.exe` there. Keep generated files local. The script never starts the manager UI or the game, and leaves the game installation untouched. It reuses the shipped native patches. Native source changes need a separate build. The rebuilt executable may have a different file hash.

## 核对下载文件 / Verify your download

在管理器所在的文件夹打开 PowerShell，运行下方命令，将输出与上面的 SHA-256 逐字核对。不同请先核对版本和下载来源。哈希只用于核对文件，不是数字签名。

Open PowerShell in the manager folder. Compare the result with the SHA-256 above. If it differs, check the release and source before proceeding. This is a file comparison, not a digital signature.

~~~powershell
(Get-FileHash -Algorithm SHA256 -LiteralPath ".\Prison QoL.exe").Hash
~~~


## 工坊源码 / Workshop sources

游戏里的文件夹按钮由 `workshop/PAQualityOfLife/data/dialogs/codex-mods.txt` 定义。这个仓库只提供源码和必要说明。工坊包内的管理器、插图、生成的机器码及历史布局数据不随本次提交上传。旧版数据不能直接用于生成 1.6.23 的目录。上面的命令用已发布的原生补丁重新编译管理器。

The Mods screen uses the dialog definition in `workshop/PAQualityOfLife/data/dialogs/codex-mods.txt`. This source update omits executables, screenshots, generated machine code and migration snapshots. Use the verified 1.6.23 manager for its catalog. Older generated files in this repository belong to earlier versions.

To check the packaging tool, run `python tools/tests/test_workshop_entry.py`. For a byte-for-byte package check, use a local copy of the Workshop files in the layout expected by `tools/build_workshop_entry.py`. Place the verified manager at the repository root and in the staging folder beside manifest.txt. Keep both text guides and both Guide image folders there. Copy the two descriptions from docs to workshop as Workshop Description.txt (English) and Workshop Description.schinese.txt (Chinese). Use Prison QoL Manager in both Workshop Title.txt and Workshop Title.schinese.txt. The packaging tool writes a local archive only.
