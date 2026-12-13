# 1.6.21 管理器源码构建 / Build the 1.6.21 manager

[简体中文](../README.md) · [English](../README.en.md) · [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)

本步骤供开发者编译 Windows 管理器。请准备对应版本源码和从创意工坊取得的原始 1.6.21 管理器。需要 64 位 Windows PowerShell 5.1、Windows .NET Framework 4.x 的 64 位 C# 编译器和可通过 `python` 调用的 Python 3.10 或更高版本。进入仓库根目录，用下方命令指定本机的工坊文件。

Developers need the matching sources, the original 1.6.21 Workshop manager, Windows PowerShell 5.1 x64, the .NET Framework 4.x x64 C# compiler and Python 3.10 or later on PATH as `python`. Run this in the repository root. Adjust the Workshop path if needed.

```powershell
$manager = Join-Path $env:LOCALAPPDATA 'Introversion\Prison Architect\mods\-451698453\data\prisonqol\Prison QoL.exe'
.\tools\Prepare-1621.ps1 -Manager $manager
```

**1.6.21 Workshop SHA-256**

`19D34BDEFB48F6F01343D350A78FF5A632AD74B1C44D88C6358580300D1BBE1E`

脚本拒绝其他版本和已修改的文件。它先核验输入文件，再从相同字节读取 14 档图标和完整目录，核对二者哈希。每次在 `build/manager-1.6.21-<id>/` 新建一份源码副本，调用其中的 `app/Build-App.ps1` 编译并验证，输出 `Prison QoL.exe`。本地构建目录只供开发使用，请勿提交。脚本不运行管理器主界面或游戏，也不修改游戏文件。原生补丁沿用已发布的内容，修改原生源码需要另外构建。编译结果的文件哈希可能与发行版不同。

The helper rejects modified or different versions. It verifies the input hash, extracts the 14-size icon and full catalog from those same bytes, then verifies both resources. Each invocation copies sources into a new `build/manager-1.6.21-<id>/` folder. Its copy of `app/Build-App.ps1` builds and verifies `Prison QoL.exe` there. Keep generated files local. The script never starts the manager UI or the game, and leaves the game installation untouched. It reuses the shipped native patches. Native source changes need a separate build. The rebuilt executable may have a different file hash.
