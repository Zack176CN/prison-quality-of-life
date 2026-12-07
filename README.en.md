# Prison Quality of Life 1.6.17

[简体中文](README.md)

<img src="docs/workshop-cover.png" alt="Bilingual Prison Quality of Life cover" width="420">

A Windows patch manager for Prison Architect. It supports **Steam x64 build 10630057** with the stock executable, Tyr 1.5.0's default fixes, and those fixes with Tyr's optional staff-morale tweak. Apply your choices in the manager, then launch the game through Steam as usual.

## 1.6.17: Automatically save enabled cheats

The game’s normal manual saves and autosaves now automatically include applied ongoing cheats in the current `.prison`: balance mode and exact target, independent multipliers, category switches, actor and electrical-object targets, timed needs and agricultural regions. Save normally, quit and reload to continue; opening the cheat panel first is unnecessary. Switching or creating prisons clears the previous prison’s rules. Actor, door, battery, transformer and wireless rules use object identity. Removed, missing or wrong-type power targets are discarded after loading is ready and no longer occupy rule slots.

Timed satisfaction expires against saved in-game time instead of restarting its duration on reload. Cancel applied / Cancel selected removes only the indicated fields, scope or needs; unrelated rules remain. Save again to retain a cancellation. Numeric edits, checkboxes, Select all, Clear and map previews are drafts until Apply. Drafts and editor selections are not restored as enabled rules; pick an object again to edit its rule.

Deposits, withdrawals, one-time balance or battery settings, refills, harvests and prisoner edits execute once and are not replayed on reload. Their completed results are saved through normal game data. Older prisons without rule records begin with cheats off and stock multipliers; existing research-waiver records remain compatible. To upgrade, quit the game, keep `Prison QoL Backup`, review the options in the new manager and click Apply. This remains a reversible game-executable patch.

## Download and installation

### From GitHub

1. Save your prison and close the game.
2. Download and extract **Prison-QoL-1.6.17-Windows-x64.zip**, then open **Prison QoL.exe**. [GitHub release 1.6.17](https://github.com/Zack176CN/prison-quality-of-life/releases/tag/v1.6.17)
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

Version 1.6.17 stores applied ongoing cheat rules in the current `.prison` and restores them on reload. Draft inputs and map selections are not saved. Older prisons without rule records start with rules off, switching prisons clears the previous prison's rules, and existing research prerequisite waiver records remain compatible. Completed one-time actions are not repeated on load.


## Complete manager option and sub-option index

This lists the current visible manager pages, toggles and subordinate settings. Close the game before changing them and click Apply; Details explains requirements. Manager choices control the game installation, while ongoing cheat rules belong to each prison. Farming Policy, console and shed settings remain in-game controls saved with the prison.

| Manager location and option | Effect, subordinate controls and in-game entry |
| --- | --- |
| General → Remove tree stumps | Use normal tree dismantling; wood remains, new stumps do not. |
| General → Replace installed doors | Click an old door with a new one/two-tile door, or click/drag a wall; box the old door after completion. |
| General → Clear trees before building | Clear wall cells incrementally and entire door footprints; finish or cancel related construction before disabling. |
| General → Pick map object | Point at a map target and press Middle Mouse, or I/J/K/L/M/N/U/V/Y; opens and locates the matching build entry. |
| General → Pinyin search | Use Chinese, toneless Pinyin or initials in native build-menu search. |
| General → Right-click deselect | A map right-click processes native cancellation, then clears the build preview while retaining menus and filters. |
| General → Staff overview | Off initially; top HUD shows other staff standby/total, with role status on hover. |
| General → Gang deployment categories | Off initially; gang scopes appear in Deployment, Custom Sector, emergency commands, scheduled searches and Program Scheduler. |
| Dispatch → Outbound Dispatch group | Controls this group and retains subordinate choices; Apply with the game closed. |
| Dispatch → Outbound Dispatch Console | Build for 200 in Objects; queue 1/2 trucks, five queued, five-minute separation, limit 1–5; automatic off/15/30/60 minutes, backlog 4/8/16 stacks. |
| Dispatch → Balanced pickups | Enable on the console; extra trucks alternate waste and exports while both are backed up. |
| Dispatch → Supply truck capacity: Preferred / Fallback | Preferred selects 8/12/16 slots on the console for new dispatched trucks. Fallback selects stock 8 or fixed 12/16 in the manager for all supply trucks. Drain requests and let trucks leave before switching. |
| Crops → Crop Management group | Controls nine farming options while retaining their choices and capacities. |
| Crops → Automatic replanting | Enable Continuous Planting in Farming Policy; records species and replants when plot and stock conditions permit. |
| Crops → Plant search protection | Four independent subcategories: field crops, allotment crops, flowers and fruit trees; searches and confiscation continue. |
| Crops → Sprinkler automatic fertilizing | Choose compost/premium fertilizer in Farming Policy; one matching bag per successful tile from its area’s shed, with watering retained when stock is absent. |
| Crops → Custom shed capacities | Three independent 1–5000 limits, default fertilizer/fruit seeds/crop seeds 2000/200/500; six shared box slots. |
| Crops → Automatic fertilizer purchases | Set quantity/frequency in Farming Policy; successful shed intake charges cash subject to capacity, box slots and funds; includes manual fertilizer reserve. |
| Crops → Farm equipment interval | In Farming Policy choose native, 30 game minutes or 1–24 game hours; saved with the prison. |
| Crops → Sprinkler sowing and seed purchases | Requires replanting; policy sets off or 1–100 seeds per type/shed and 30-minute/1–24-hour frequency; uses one matching-area seed per tile, with post-harvest watering and manual per-type seed reserve. |
| Crops → Prioritize farm automation | Eligible machines act first when they can finish on time; staff cover unavailable water, stock or coverage without taking over claimed work. |
| Crops → Expand collector box slots | Basic/advanced collectors share the multiplier; current release offers 2×/3×/4×, or 10/15/20 box slots, without changing each box’s capacity. |
| Performance → Logic bridge propagation | Off initially; reduces repeated lookups during broad circuit propagation, preserving native signal-write order. |
| Performance → Autosave text writing | Off initially; batches save-format padding writes and retains the native autosave interval. |
| Performance → Reform instructor lookup | Off initially; filters unrelated objects early while retaining native instructor selection order. |
| Bug fixes → Fix FPS loss after bulk cloning | On initially; releases temporary OpenGL buffers after construction-marker drawing. |
| Bug fixes → Retain reform program progress | Retains Second Chances and Going Green course progress; schedule courses normally. |
| Bug fixes → Gradual staff-death morale recovery | Reduces the penalty by one per 1440 game minutes; unavailable when Tyr already enables its counterpart. |
| Cheats → Enable in-game cheat tools | Off initially; Apply, then open the map Cheats launcher for the directory and subordinate controls below. |

## All 106 searchable in-game catalog records

These are 106 searchable records across 15 categories, not 106 unrelated systems. The normal list groups related fields into 89 entries; search still reaches each named detail. Normally use Apply to commit values, scope and checkboxes; a Finance deposit/withdraw preset button immediately submits one transaction. Multipliers are whole numbers 1–10, batteries use 0–100%, and power allocations use kW. Sub-options and entry points follow the actual panel.

| # | Category → searchable catalog name | Effect and controls |
| --- | --- | --- |
| 1 | Construction → Finish selected construction | Select a point, area or whole map, review the preview and Apply to finish eligible construction once. |
| 2 | Construction → Free construction | Enable to waive costs for new construction orders; cancel to restore charges for later orders. |
| 3 | Construction → Construction speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 4 | Construction → Dismantling speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 5 | Construction → Installation speed | Apply this independent 1–10 multiplier to workers’ corresponding construction progress. |
| 6 | Construction → Repair facilities | Select the scope and Apply to repair eligible facilities once. |
| 7 | Construction → Protect Walls | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 8 | Construction → Protect Doors | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 9 | Construction → Protect Furniture | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 10 | Construction → Protect Equipment | Check and Apply this category to prevent matching damage; cancel categories independently. |
| 11 | Construction → Remove room size limits | Enable to waive minimum room size; other room requirements still apply. |
| 12 | Map → Expand map | Choose Up, Down, Left or Right and Apply to expand by one native land parcel. |
| 13 | Map → Reveal whole map | Enable whole-map visibility; cancel to restore normal visibility checks. |
| 14 | Finance → Deposit funds | Enter an amount or click a 10k/20k/50k/100k preset for one native-ledger deposit. |
| 15 | Finance → Withdraw funds | Enter an amount or click a preset for one withdrawal; release a balance lock first. |
| 16 | Finance → Set balance | Enter a target balance and Apply once; loading does not repeat the operation. |
| 17 | Finance → Lock balance | Lock the exact current balance, including zero, fractions or debt; cancel to allow normal changes. |
| 18 | Finance → Minimum balance | Apply a balance floor; raise a lower balance to it. This is mutually exclusive with balance lock. |
| 19 | Finance → Daily grant multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 20 | Finance → Intake income multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 21 | Finance → Export income multiplier | Apply this independent 1–10 multiplier to its corresponding income source. |
| 22 | Power → Transformer limit | Choose transformer scope and select stock 5000, a custom ceiling or unlimited throughput, then Apply. |
| 23 | Power → Transformer output multiplier | Select transformer scope and Apply a 1–10 output multiplier. |
| 24 | Power → Transformer minimum output | Select transformer scope and Apply; minimum power and zero-input sustain are independent settings. |
| 25 | Power → Sustain zero-input output | Select transformer scope and Apply; minimum power and zero-input sustain are independent settings. |
| 26 | Power → Wireless transfer | Pick sending and receiving transformers, enter a kW allocation and Apply a directed link; cycles are rejected. |
| 27 | Power → Generator output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 28 | Power → Solar output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 29 | Power → Wind output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 30 | Power → Hybrid output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 31 | Power → Backup output multiplier | Apply an independent 1–10 generation multiplier for this source type. |
| 32 | Power → Maximum solar output | Enable the always-maximum condition override independently for this renewable source. |
| 33 | Power → Maximum wind output | Enable the always-maximum condition override independently for this renewable source. |
| 34 | Power → Capacitor multiplier | Apply a 1–10 multiplier to regular and large capacitor contributions. |
| 35 | Power → Battery capacity multiplier | Apply a 1–10 capacity multiplier with matching charge, discharge and sale-unit conversion. |
| 36 | Power → Set battery charge once | Select battery scope and Apply 0–100% charge once; loading does not charge again. |
| 37 | Power → Lock battery charge | Select battery scope and Apply a continuing 0–100% charge lock. |
| 38 | Power → Minimum battery charge | Select battery scope and Apply a continuing 0–100% minimum charge. |
| 39 | Power → Power demand multiplier | Choose a device, area or whole map and Apply a 1–10 demand multiplier; scoped rules remain independent. |
| 40 | Power → Ignore power overload | Enable to bypass eligible stations’ overload shutdown condition. |
| 41 | Power → Link power networks | Enable combined supply from physically connected standard stations; use Wireless transfer for remote links. |
| 42 | Finance → Electricity sale multiplier | Apply an independent 1–10 multiplier to the price of electricity actually sold. |
| 43 | Power → Unlimited power | Enable this independent utility override to run eligible equipment without its normal supply. |
| 44 | Water → Unlimited water | Enable this independent utility override to run eligible equipment without its normal supply. |
| 45 | Farming → Refill shed seeds | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 46 | Farming → Refill shed compost | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 47 | Farming → Refill shed fertilizer | Choose the seed or fertilizer, units per shed and shed scope; refill only the quantity that fits. |
| 48 | Farming → Run sprinkler | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 49 | Farming → Run scythe | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 50 | Farming → Run harvester | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 51 | Farming → Run collector | Select built equipment of this type and Apply; power, water, room, capacity and route checks still apply. |
| 52 | Farming → Mature crops | Choose a crop scope, review the preview and Apply a one-time advance to maturity. |
| 53 | Farming → Prevent plant wilting | Select an area and Apply protection against water-deprivation wilting; normal growth and harvest continue. |
| 54 | Farming → Crops growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 55 | Farming → Fruit trees growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 56 | Farming → Other trees growth multiplier | Apply this plant group’s independent 1–10 natural-growth multiplier; native seasonal growth conditions remain. |
| 57 | Farming → Fields yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 58 | Farming → Allotments yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 59 | Farming → Orchards yield multiplier | Apply this planting-area type’s independent 1–10 yield multiplier. |
| 60 | Farming → Keep fertilizer effect | Select compost or premium fertilizer effect and a point, area or whole map; later overlapping rules take precedence. |
| 61 | Logistics → Obtain item | Search for an item, enter its quantity and Apply once to place the items in a Deliveries zone. |
| 62 | Logistics → Clear garbage zone | Preview a scope to remove eligible unclaimed cargo in the matching zone; exported goods use native proceeds. |
| 63 | Logistics → Clear exports zone | Preview a scope to remove eligible unclaimed cargo in the matching zone; exported goods use native proceeds. |
| 64 | Supplies → Unlimited Seeds | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 65 | Supplies → Unlimited Compost | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 66 | Supplies → Unlimited Fertilizer | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 67 | Supplies → Unlimited Food | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 68 | Supplies → Unlimited Building materials | Provide matching stock first; Apply to reuse existing supplies without generating stock automatically. |
| 69 | People → Spawn staff | Search for a staff role, enter the count, choose placement and Apply to spawn staff at no cost. |
| 70 | People → Receive prisoners | Select intake category and count, then Apply through the native arrival-registration path. |
| 71 | People → Satisfy staff needs | Select staff and needs. Keep satisfied is off by default for one-time satisfaction; enable it for 1–720 game hours. Cancel selected removes only checked need rules. |
| 72 | People → Satisfy prisoner needs | Select prisoners and needs. Keep satisfied is off by default; enable it for 1–720 game hours. Cancel selected preserves staff and other needs. |
| 73 | People → Freeze staff needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 74 | People → Freeze prisoner needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 75 | People → Protect Staff | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 76 | People → Protect Prisoners | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 77 | People → Protect Selected person | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 78 | People → Workers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 79 | People → Farmers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 80 | People → Guards movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 81 | People → Prisoners movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 82 | People → Total sentence | Select a prisoner and edit total or served sentence; submit together with other edited prisoner fields. |
| 83 | People → Time served | Select a prisoner and edit total or served sentence; submit together with other edited prisoner fields. |
| 84 | People → Security category | Select a prisoner, choose security category and Apply, optionally with other edited prisoner fields. |
| 85 | People → Edit prisoner traits | Select a prisoner, choose traits and add/remove operations, then Apply the edits. |
| 86 | People → Edit gang and rank | Select a prisoner, choose gang membership and rank, then Apply. |
| 87 | People → Release prisoner | Select a prisoner and use the normal release process rather than deleting the actor. |
| 88 | Research → Complete queued research | Complete currently queued research once. |
| 89 | Research → Unlock all research | Enable the ongoing research-prerequisite waiver; cancel separately. This is distinct from completing all research. |
| 90 | Research → Unlock and complete all research | Unlock and complete all research once. |
| 91 | Reform → Settle course normally | Select a running course and Apply once; this does not establish an ongoing guaranteed-pass rule. |
| 92 | Reform → Pass course attendees | Select the current course and pass eligible attendees once. |
| 93 | Reform → Always pass selected course | Search and select a course type, then Apply; eligible attendees pass at normal graduation. |
| 94 | Security → Highlight contraband | Enable map highlights for contraband locations; this does not search or confiscate items. |
| 95 | Security → Control doors | Choose point, area or whole map and preview lock-open, lock-closed or restore; cancel restores eligible doors in the selected scope. |
| 96 | Security → Block contraband from rooms | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 97 | Security → Block contraband from visits | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 98 | Security → Block contraband from throws | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 99 | Security → Guaranteed search discovery | Enable guaranteed discovery when a guard actually searches a target. |
| 100 | Security → Lock prison danger | Choose minimum, maximum or a custom 0–100 danger value and Apply the lock; cancel restores the prior danger value. |
| 101 | Security → Prevent escape tunnels | Enable to block new tunnelling and extension while retaining existing tunnels. |
| 102 | Time → Jump to time | Enter a time of day or choose the next regime activity, then Apply a one-time forward jump. |
| 103 | Weather → Set weather | Choose weather and Apply once. |
| 104 | Weather → Hold current weather | Enable to stop automatic weather changes; cancel to resume native changes. |
| 105 | Events → Pause random events | Enable to pause random event starts; events already running continue. |
| 106 | Events → Trigger selected event | Search for an event and Apply one trigger, subject to its event conditions. |

## Panel controls and subordinate choices

- **Launcher and layout**: click Cheats at the bottom of the map to open/close; drag to save its position, or reset it at the bottom of the list. Compact mode has two columns; large/small window icons switch to/from three columns, with automatic compact fallback on narrow windows. Category arrows, pages and English/Chinese/Pinyin search reach the same catalog. Enabled cheats has its own expandable pages.
- **Values and submission**: independent multiplier drafts accept whole numbers 1–10; batteries use 0–100%, power uses kW, with units outside inputs. Select all/Clear edit drafts; checked fields select what this submission applies or cancels. Point/Area returns to panel preview, Whole map previews immediately, and Esc retains the previous scope. Review again if targets or capacity change.
- **Funds**: each bottom +10,000/−10,000 click makes one native transaction. Deposit and withdraw pages each offer 10,000/20,000/50,000/100,000 presets plus custom amounts; a preset click submits immediately. Cancel a balance lock before deposits/withdrawals; changes under a minimum must still respect its floor.
- **Need checklists**: staff choices are Bladder, Bowels, Food, Safety, Recreation, Comfort, Environment, Rest, Warmth; prisoner choices are Bladder, Bowels, Sleep, Food, Safety, Hygiene, Exercise, Family, Recreation, Comfort, Environment, Warmth, Privacy, Freedom, Clothing, Drugs, Alcohol, Spirituality, Literacy, Luxuries. Satisfaction pages each have one Keep satisfied switch and shared 1–720 game-hour input, defaulting to one-time action. Freeze has no duration. Three-column paging, Select all/Clear and Cancel selected operate on the current group and checked needs in the selected people.
- **Protection and prisoner edits**: staff, prisoners or a selected person can use immunity, survival or both. Survival permits injury. Security categories are Minimum Security, Medium Security, Maximum Security, Supermax, Death Row, Criminally Insane, Protective Custody. After selecting a prisoner, submit edited total/served sentence, security, trait add/remove, gang and rank fields together. People, courses, events and items list the current game’s available choices, with Chinese Pinyin/initial search.
- **Doors**: Hold open, Hold closed, Open once, Close once. Restore/cancel ongoing overrides restores eligible prior door modes. One-time open/close creates no continuing rule.
- **Weather and time**: weather choices are Hold current weather, Clear, Rain, Snow, Overcast, Heatwave, Torrential Rain, Deep Freeze, Lightning Storm, Extreme Heatwave; time choices are Specific time, Next meal, Next sleep, Next free time, using 24-hour HHMM for a specific time. Set weather can act once; Hold stops subsequent automatic changes.
- **Power and farming**: transformer ceilings offer stock 5000, custom or unlimited. Minimum power and zero-input sustain are applied separately. Wireless uses sender → receiver and allocation. Battery set-once, lock and minimum modes are distinct. Fertilizer effect offers compost/premium with ordered area precedence; unlimited supplies require matching stock first.
- **Appearance**: the gear sets font size and six-digit RGB hex background, text and selection colors. Preview then Apply; Defaults then Apply restores them. Appearance and launcher position belong to the player profile; ongoing rules belong to the prison save.

## Reproduce this release

The complete patch catalog and compatibility history are in `catalog/releases/v1.6.17.qcp`.

```powershell
powershell -NoProfile -File .\tools\Restore-ReleaseCatalog.ps1
python .\tools\verify_release_source.py
powershell -NoProfile -File .\app\Build-App.ps1 -CatalogPath .\catalog\patches.json -OutputPath '.\build\Prison QoL.exe'
```
