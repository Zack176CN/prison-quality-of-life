# Prison Quality of Life 1.6.16

[简体中文](README.md)

<img src="docs/workshop-cover.png" alt="Bilingual Prison Quality of Life cover" width="420">

A Windows patch manager for Prison Architect. It supports **Steam x64 build 10630057** with the stock executable, Tyr 1.5.0's default fixes, and those fixes with Tyr's optional staff-morale tweak. Apply your choices in the manager, then launch the game through Steam as usual.

## What's new in 1.6.16

The first public in-game cheat panel has 15 categories, compact and manual wide layouts, independent numeric fields, scoped actions and three-column needs. The manager is about 7.64 MiB while retaining every supported historical layout and current feature. Collector restart, independent unlimited-water sprinkler support and ordinary-view electricity warnings are corrected. See the controls below and the bilingual guide for action-specific requirements.

## Download and installation

### From GitHub

1. Save your prison and close the game.
2. Download and extract **Prison-QoL-1.6.16-Windows-x64.zip**, then open **Prison QoL.exe**. [GitHub release 1.6.16](https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.16)
3. Check the detected Steam path and game build. To select it yourself, right-click Prison Architect in the Steam Library and choose **Manage → Browse local files**. Point the manager to the folder containing `Prison Architect64.exe`.
4. Select the options you want and click **Apply**. After the manager confirms the change, close it and launch through Steam.

### From Steam Workshop

1. Subscribe to the Workshop item and launch the game once. When **Prison Quality of Life** appears under **Extras → Mods**, save and exit. [Steam Workshop item](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843)
2. Press **Win + E**, paste the path below into the address bar, and open **Prison QoL.exe**. If the folder is missing, use the GitHub download above.

   ```text
   %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
   ```

3. Verify the game path, select the patches and click **Apply**. After it succeeds, launch the game through Steam.

Use the button in the top-right corner to switch between Simplified Chinese and English. Keep the game's `Prison QoL Backup` folder when upgrading. With the game closed, the manager reads previous selections, applies a different combination, or restores the stock or Tyr executable from before you applied the patches.

## Features and controls

- **Crop management.** In **Reports → Policy → Farming Policy**, set automatic seed quantities from 1 to 100 per species per shed and choose a frequency of 30 in-game minutes or 1–24 hours. Use the same policy page to set automatic fertilizer orders and to choose compost or high-quality fertilizer under **Continuous Fertilizer**. Purchases respect each type's free capacity, shared box slots, and cash on hand. Under **Manual fertilizer reserve** and **Seed reserve per type**, choose 0–100 for each stock type at each eligible shed. Defaults are 100 bags and 10 seeds per type, and a shed's options can override the policy. With water and matching stock, sprinklers fertilize or sow recorded plots using one matching unit per completed tile. Staff can handle eligible work once a machine cannot serve it. The full guide covers post-harvest watering, capacity, and persistence.
- **Prisoner gang categories.** Set access for one of the three gangs or **All Gangs** in Deployment. These categories also appear under Custom Sector, emergency commands, scheduled searches and the Program Scheduler. Cell assignment and automatic canteen allocation respect gang sectors.
- **Staff overview.** Find the standby and total counts for other employees between the guard and prisoner counters. Hover to see busy, break needed, resting and standby counts for each role.
- **Bulk cloning and save performance.** The construction marker fix releases temporary OpenGL buffers after drawing. Autosave writing and reform instructor lookup are separate performance options that start off.
- **Map object picker.** Point at a placed object, wall, door or floor and press the middle mouse button. You can change the shortcut in the manager. The game opens the appropriate construction palette and tab, selects the item and scrolls it into view. It adjusts an existing search or filter only if that filter hides the selected item.
- **Pinyin search.** Type full Pinyin or initials in the existing search fields for objects, rooms, walls, floors and Quick Builds. Use `guidian` or `gd` to find the Chinese Prayer Mat label, or `xing xing shi` or `xxs` for the Execution room label. The original name search is still available.
- **Right-click to deselect a build item.** Right-click the map while a supported build preview is selected. The game first handles any stock job cancellation for that click, then clears the build preview and highlight. The palette, tab and filters remain open. Right-button drags, moving objects, and connecting utilities keep their stock controls.
- **Construction and management.** Remove trees without leaving new stumps. Replace an installed door with another door or wall. With **Clear Trees Before Building**, clear wall tiles enter the queue while workers clear any remaining trees and stumps. Doors wait for their full footprint to clear. Bug fixes cover reform-program progress and gradual staff morale recovery while preserving native incident statistics.
- **Outbound dispatch.** Build the Outbound Dispatch Console from Objects for 200. Queue trucks manually, schedule dispatch based on backlog, and control the number of simultaneous trucks. Balanced pickups alternate extra trucks when both waste and exports are backed up. Console preferences are stored with the prison save.
- **Supply truck capacity.** The preferred mode lets the console select an 8-, 12- or 16-slot truck for dispatch. The fallback mode sets a fixed capacity in the manager. Follow the guide's instructions for in-progress dispatches before switching modes or disabling the console.
- **Logic bridge signal propagation.** This performance option is off by default and can be enabled on its own. See the guide for its measured effects and the workloads where it is useful.

The bilingual guide includes step-by-step controls, option limits, migration from older logistics mods, and how to switch from Tyr's staff-morale option. [Full user guide](docs/README%20-%20Prison%20QoL.txt)


## Reproduce this release

The repository keeps the complete, losslessly packed release catalog in `catalog/releases/v1.6.16.qcp`, including every historical layout. The 124 MB formatted JSON is generated data and is not stored as one Git blob. On Windows, restore the exact canonical JSON and exercise both the raw and packed production loaders, then rebuild the manager:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\tools\Restore-ReleaseCatalog.ps1
powershell -NoProfile -ExecutionPolicy Bypass -File .\app\Build-App.ps1 -CatalogPath .\catalog\patches.json -OutputPath '.\build\Prison QoL.exe'
python .\tools\verify_release_source.py
```

The restore step validates the packed SHA256 and exact 117,106,392-byte canonical JSON. All source files and full compatibility data are included; no game executable or save is distributed. The existing build-from-source command can also regenerate the original formatted catalog using your own supported stock and Tyr inputs. This release's regeneration matched the shipped source catalog byte for byte. See [release provenance](docs/release-1.6.16-provenance.json). PE timestamps may change a rebuilt EXE hash; the reconstructed catalog/resource and generated game patch outputs remain verifiable.

## Build from source

Use Windows x64, Python 3.10 or later, PowerShell, and .NET Framework 4.x with its x64 `csc.exe`. Prepare executable copies from your own game installation for the supported Steam build and the same build with Tyr 1.5.0 installed. The Tyr copy can have its staff-morale tweak enabled or disabled.

```powershell
$stockExe = 'C:\PA-build-inputs\stock\Prison Architect64.exe'
$tyrExe = 'C:\PA-build-inputs\tyr-1.5.0\Prison Architect64.exe'
python .\build_patch_catalog.py --steam $stockExe --tyr $tyrExe --output .\catalog\patches.json
if ($LASTEXITCODE -ne 0) { throw 'Patch catalog generation failed' }
& .\app\Build-App.ps1 -CatalogPath .\catalog\patches.json
```

The build places `Prison QoL.exe` in the repository root and embeds the generated catalog. The checkout includes the manager, native patch sources, build data, and migration data. Supply the game executables locally.

## Feedback and credits

When reporting a problem, include the game build shown by the manager, your Tyr configuration, the selected patches, and in-game steps. For picker or search issues, include the target name and input. For dispatch issues, include the truck capacity mode and size.

- Tyr's public definitions inform compatibility checks. Its MIT notice applies to the corresponding third-party material. [Tyr 1.5.0](https://github.com/Tyr077/tyrs-prison-architect-community-patch/tree/v1.5.0) · [Tyr MIT notice](features/staff_morale_decay/TYR-LICENSE.txt)
- The Pinyin data was generated from Unicode 17.0.0 Unihan. [Unicode notice](features/pinyin_search/LICENSE-UNICODE.txt)
- Thanks to wackypanda for reporting the reform-program issue and providing a reference workaround. [Original Workshop item](https://steamcommunity.com/sharedfiles/filedetails/?id=3458434752)

The project has no project-wide license at present. The linked notices cover the relevant third-party components.

## In-game cheat tools

Enable **In-game cheat tools** on the manager’s **Cheats** page, apply, and start the game. The launcher starts near the bottom center of the map. The panel initially uses the compact two-column layout in **Construction**. The category selector and its arrows reach all **15 categories and 89 ordinary entries**, with **106 searchable action names** that lead to their corresponding settings. It is off on first use; the manager’s **Select all** includes this option.

- **Layout and navigation**. Two columns show functions and settings by default. Choose the **large-window icon** to manually show systems, functions and settings; the **small-window icon** returns to compact mode. The control is disabled when three columns will not fit, and an active wide layout falls back to two columns when the window shrinks. Changing layouts keeps fields, selections and drafts. Each category remembers its selection and list page. The top search finds functions across every category by English or Chinese name and Pinyin; click it to type, and press Esc to clear it. **Enabled cheats** expands a separate list with its own pages and leaves the ordinary directory visible. A fixed **Active** badge identifies ongoing rules; one-time actions are excluded.
- **Prison funds**. The `+10,000` and `−10,000` shortcuts below every category use the native ledger. **Finance** has separate entries for adding, withdrawing, setting, locking and maintaining a minimum balance. Each entry submits its own operation, and locks and minimums have a separate restore action. Deposit and withdraw pages each offer 10,000, 20,000, 50,000 and 100,000 presets. Each click makes one transaction; custom amounts and the original bottom shortcuts remain available. The current balance preserves its sign and native fractional precision.
- **Move the launcher**. Hold the left mouse button on **Cheats**, drag it to a convenient spot, then release to save its position. Click to open or close the panel. Click **Reset entry position** at the bottom of the action list to return it to its original position.
- **Pick an item and quantity**. Click the item, shed supply, staff role, program or event to search. Chinese names also accept full Pinyin and initials. For example, `yzfl` finds 优质肥料 (High Quality Fertilizer) in Simplified Chinese. Click a result or press Enter, then click the number to enter a quantity. Each action remembers its own search, fields and map selection while the prison is open, including when you close and reopen the panel. Select map targets again after loading a prison.
- **Batch actions**. For example, in **Farming → Refill high-quality fertilizer**, enter 100 units per shed and draw an area around the sheds. The form shows how many sheds qualify, how many units will fit and how many sheds will be skipped. Click **Apply** there. You can check door controls and return to the same sheds and quantity. **Whole map** shows the totals immediately. If targets or available capacity change before you apply, review the updated totals first.
- **Map selection**. Click **Point** or **Area**, pick on the map and review the preview in the panel. **Whole map** previews immediately. Esc during selection returns to your previous scope. Click **Apply** at the bottom to commit.
- **Needs and switches**. **People** has separate staff, prisoner, staff-freeze and prisoner-freeze entries. Staff and prisoner satisfaction pages each have one page-wide Keep satisfied switch and one shared hours field. Keep satisfied starts off: Apply satisfies checked needs once. Turn it on and enter 1–720 game hours to give all checked needs in that submission the same duration. Frozen needs have no duration field. Browse needs in three columns; arrows move one column at a time and keep the last group in view. **Select all** and **Clear** edit the current group. **Apply** commits the selection and **Cancel selected** removes rules for checked needs in the selected people, preserving other needs and the other group. Switches such as **Free construction** show their current state in the action list.
- **Fields and checkboxes**. Construction, dismantling and installation each have their own 1–10 multiplier. Checkboxes select the fields to apply or cancel; Select all and Clear never change their numbers. Income (intake, exports, power sales), growth and yield fields are independent and submit changed fields only. Unsubmitted drafts survive category and layout changes. Building protection, contraband blocking and unlimited use apply checked options only; Select all and Clear edit drafts. Unlimited power and water have independent switches. Cancel applied removes the selected scope or fields without clearing unrelated settings. Multiplier and hour units sit outside numeric inputs.
- **Appearance**. Use the gear to set the font size and enter six-digit RGB hex values for the background, text and selection colors. The panel previews your edits, and **Apply** saves them for your profile. Search uses the same settings. Use **Defaults** and **Apply** to restore the original settings.


The categories are Construction, Map, Finance, Power, Water, Farming, Logistics, Supplies, People, Research, Reform, Security, Time, Weather and Events. Current values and unsubmitted drafts are distinct; use Apply to commit and Cancel applied/Cancel selected to remove the indicated ongoing rules.
