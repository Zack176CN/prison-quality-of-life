# Prison Quality of Life 1.6.22

[简体中文](README.md) · [Steam Workshop](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843) · [Installation and upgrades](#installation-and-upgrades) · [Panel guide](docs/engineering/cheat-panel-1.6.21.md#english)

For the first **Prison Architect** on **Windows, Steam x64 build 10630057**. Choose construction, agriculture, logistics or performance patches, or enable the in-game cheat tools on their own. Apply your choices in **Prison QoL.exe**. You can then close the manager and launch through Steam as usual.

**[All features and how to use them](docs/Features.en.md)** · [All manager options](#complete-manager-option-and-sub-option-index) · [Try the cheat panel](#try-the-cheat-panel) · [Original 106 fields](#searchable-cheat-index) · [Expansion index](docs/engineering/cheat-expansion.md#english-search-terms) · [Source build guide](docs/SourceBuild.md)

**Get the 1.6.22 manager from Steam Workshop.** GitHub provides the source and documentation for this version. The historical GitHub Releases do not include the 1.6.22 manager.

**Subscribing alone does not activate patches.** Back up your prison, finish downloading and quit the game. Open Prison QoL.exe, check the folder, select features and click Apply. Cheats are optional and off by default. Select all includes cheats.

### 1.6.22 installation status and diagnostics

- The header distinguishes clean, outdated, pending and verified installations. Recheck current folder reads the game from disk and discards unsaved selections.
- Open Status & report to see installed features and backup status. Manager folder opens the directory containing this guide. Save report writes a local text file without paths, accounts or saves. Review it before sharing.
- This version uses the same game patches as 1.6.21. The number identifies the manager you opened. Launch directly if verified and unchanged. When prompted to upgrade, review the detected options and apply again.
- Try Map object picker. Apply it and launch through Steam. Load a spare prison, hover over an installed chair and press the middle mouse button or your custom key. The build menu should select that chair. Right-click to cancel.
- File in use? Close the game and other managers, wait for Steam updates and recheck. Finish affected jobs and let extra trucks leave before disabling their patches. Before unsubscribing, save, quit and use Restore original. Recheck for no active patches. Changes already saved in your prison remain.

## In-game Cheats panel

- **Find a specific control.** Browse **23 categories and 228 entries** across 60 sections. Press **F3** to search 312 individual fields. Related settings share an editor. Searching for “electricity sale” takes you to the power sales field under Income multipliers.
- **Check the result before committing.** Compare live and draft values, inspect each shed in a selection and review the scope before clearing a whole map or expanding it. In a grouped editor, you can retry the changes that did not go through.
- **Keep frequently used actions handy.** Pins are saved to your local profile. Recent actions last for the session. Click an object or person on the map and open **For you** for related actions. You still choose the target yourself. The gear menu lets you hide suggestions and instant cash buttons.
- **Other changes since 1.6.17.** The [94 expansion topics](docs/engineering/cheat-expansion.md#english-search-terms) cover 206 new fields including payroll, kitchen deliveries, five types of farm equipment, gang territory, courses, generators, weather and time. The manager uses lossless compression for patch data and upgrade history. Its icon comes in 14 sizes.

## Installation and upgrades

**Check your build first.** The supported starting files are the stock executable for the Steam build above, Tyr 1.5.0 with its default fixes, or those fixes plus Tyr’s optional staff morale tweak. If the manager reports an unsupported build, check the selected folder and other patches. QoL disables its own staff morale option while Tyr’s equivalent is active. The bilingual guide in the Workshop folder explains how to switch.

### Download from Steam Workshop

1. [Subscribe to Prison Quality of Life](https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843), launch the game once and wait for the download and sync to finish. Save and quit completely.
2. Press **Win + E**. Paste the following folder into the address bar and press Enter.

   ```text
   %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
   ```

3. Open **Prison QoL.exe**. If the folder is missing, check the Workshop download, then search `%LOCALAPPDATA%\Introversion\Prison Architect\mods` for the program. The Workshop delivers the manager. You do not need to enable a script in the Mods list or install development tools.

### Apply the patches

1. Check the detected folder and build. **Auto-detect** scans Steam libraries again. To select a folder yourself, right-click Prison Architect in your Steam library, then select **Manage → Browse local files**. In the manager, use **Choose folder** to select the folder containing `Prison Architect64.exe`. You can also drag that folder or executable into the window.
2. Pick the options you want under **General**, **Dispatch**, **Crops**, **Performance**, **Bug fixes** and **Cheats**. Cheats and individual performance options start off. **Select all includes cheat tools.** Review that checkbox if you only want regular patches.
3. Click **Apply**. The manager verifies your game files and saves the original executable under `Prison QoL Backup` in the game folder. Once the manager confirms success, close it and start the game through Steam. The initial dispatch settings include the console, balanced pickups and the preferred truck mode. The console starts with an eight-slot truck.
4. Switch between English and Simplified Chinese at the top right. **Setup guide** explains installation, and **Details** covers each option’s requirements. The [bilingual guide](docs/README%20-%20Prison%20QoL.txt) is also included beside the program as `README - Prison QoL.txt`.

### Upgrade or restore

- **Upgrade.** Save and quit the game completely. Keep `Prison QoL Backup`. Open the new manager, recheck and click **Apply** if prompted. The old shared power exemption for farm equipment migrates to four separate settings. After a Steam update or file verification, choose **Recheck current folder** to see the current patch status.
- **Disable or restore.** Finish or cancel affected construction work and let dispatched trucks leave the map before disabling those features. Save and quit. Clear individual checkboxes and click **Apply** to keep the remaining options. **Restore original** restores the stock or Tyr executable from before the first application. Transactions, expansion and harvests already saved in a prison remain part of that save.

## Try the cheat panel

1. Check **Cheats → Enable in-game cheat tools** in the manager and click **Apply**. Load a prison and open **Cheats** near the bottom of the map. Save a separate copy before trying bulk removal, expansion or fast-forwarding.
2. Press **F3** and search for `electricity sale`, `shoudianjiage` or `sdjg`. Select the result. Change **Power sales** from 1 to 2, enter digits only, press Enter to finish editing and click **Apply**. This doubles the price of electricity actually sold. Intake, exports and daily grants keep their existing rates.
3. Use **Reset** on that row to restore its default. Expand **Enabled cheats** to review active rules. The [panel guide](docs/engineering/cheat-panel-1.6.21.md#english) covers the controls and includes a bilingual directory of all 60 sections.

| Goal | Steps and expected result |
| --- | --- |
| Refill several sheds | Search for **Refill shed fertilizer**, enter 100 per shed and draw an area. Page through individual sheds to check coordinates, stock and space. Applying fills all eligible sheds in the selection with that supply, up to each shed’s limit. Esc cancels a new selection and restores the previous scope. |
| Adjust solar generation only | Under **Power**, click the rate or full output cell on the Solar row. Switching cells keeps your draft. Use **Set rate** or **Enable** to commit. Only solar and wind support full output. |
| Satisfy selected needs | Open **Staff** or **Prisoners**, choose people and check their needs. The default is a one-time action. Enable **Keep satisfied** for a shared duration of 1–720 game hours. Freezing needs is a separate control. |
| Check a transaction | On the **Finance** deposit and withdrawal pages, presets fill the draft. Submit and review the balance change. **The +10,000 and −10,000 shortcuts below the list post immediately.** Grant previews show unpaid base amounts. Check your balance after settlement. |
| Advance to a future operating day | Schedules, finances and events run during the intervening days. Stopping fast-forward prevents further advancement. Changes already made remain in the prison. |

**What survives a reload?** Manual saves and autosaves store supported ongoing rules in the current `.prison`, including balance locks, individual rates, timed needs, object rules and areas. They resume without opening the panel. Timers use saved game time. Switching prisons clears the previous prison’s rules. Older prisons without records start with the rules off and stock rates. Existing research waiver records remain compatible.

To keep a rule disabled, cancel it for the relevant target and save again. Missing or incompatible electrical targets are removed once loading completes. Drafts, pending confirmations and map selections do not reload with the prison. One-time deposits, refills, harvests and edits to prisoners are saved as normal game changes and do not run again on load.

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

The bilingual guide includes step-by-step controls, option limits, migration from older logistics mods, and how to switch from Tyr's staff-morale option. [All features and instructions](docs/Features.en.md)

## Build from source

This GitHub update provides source and documentation only. The manager lives in `app/` and native modules live in `features/`. Use the [build guide](docs/SourceBuild.md) to rebuild the manager in an isolated folder with verified resources from the 1.6.22 Steam Workshop executable. Older resources in this repository belong to earlier builds. Native changes require a separate compilation step. The navigation compatibility test needs a full Git clone with the `v1.6.17` tag.

## Feedback and credits

If a security alert names the manager or patched game, pause use and keep the alert path, detection name and log. When reporting a problem, include the game build shown by the manager, your Tyr configuration, the selected patches, and in-game steps. For picker or search issues, include the target name and input. For dispatch issues, include the truck capacity mode and size.

- Tyr's public definitions inform compatibility checks. Its MIT notice applies to the corresponding third-party material. [Tyr 1.5.0](https://github.com/Tyr077/tyrs-prison-architect-community-patch/tree/v1.5.0) · [Tyr MIT notice](features/staff_morale_decay/TYR-LICENSE.txt)
- The Pinyin data was generated from Unicode 17.0.0 Unihan. [Unicode notice](features/pinyin_search/LICENSE-UNICODE.txt)
- Thanks to wackypanda for reporting the reform-program issue and providing a reference workaround. [Original Workshop item](https://steamcommunity.com/sharedfiles/filedetails/?id=3458434752)

The project has no project-wide license at present. The linked notices cover the relevant third-party components.

## In-game cheat tools

Enable **Enable in-game cheat tools** on the manager’s **Cheats** page, apply, and start the game. The launcher starts near the bottom center of the map. The panel initially uses the compact two-column layout in **Construction**. The category selector and its arrows reach all **23 categories and 228 entries**, with **312 searchable action names** that lead to their corresponding settings. It is off on first use; the manager’s **Select all** includes this option.

- **Layout and navigation**. Two columns show functions and settings by default. Choose the **large-window icon** to manually show systems, functions and settings; the **small-window icon** returns to compact mode. The control is disabled when three columns will not fit, and an active wide layout falls back to two columns when the window shrinks. Changing layouts keeps fields, selections and drafts. Each category remembers its selection and list page. The top search finds functions across every category by English or Chinese name and Pinyin; click it to type, and press Esc to clear it. **Enabled cheats** expands a separate list with its own pages and leaves the ordinary directory visible. A fixed **Active** badge identifies ongoing rules; one-time actions are excluded.
- **Prison funds**. The optional `+10,000` and `−10,000` shortcuts below the list immediately post a transaction. **Finance** has separate entries for adding, withdrawing, setting, locking and maintaining a minimum balance. Each entry submits its own operation, and locks and minimums have a separate restore action. Deposit and withdraw pages each offer 10,000, 20,000, 50,000 and 100,000 presets. These presets fill the amount field. You can also type a custom amount. Confirm to post the transaction. The current balance preserves its sign and native fractional precision.
- **Move the launcher**. Hold the left mouse button on **Cheats**, drag it to a convenient spot, then release to save its position. Click to open or close the panel. Choose **Reset dock** from the gear menu to return it to its original position.
- **Pick an item and quantity**. Click the item, shed supply, staff role, program or event to search. Chinese names also accept full Pinyin and initials. For example, `yzfl` finds 优质肥料 (High Quality Fertilizer) in Simplified Chinese. Click a result or press Enter, then click the number to enter a quantity. You can switch between actions without losing their pending values or map selections. Select map targets again after loading a prison.
- **Batch actions**. For example, in **Farming → Refill shed fertilizer**, enter 100 units per shed and draw an area around the sheds. The form shows how many sheds qualify, how many units will fit and how many sheds will be skipped. Click **Apply** there. You can check door controls and return to the same sheds and quantity. **Whole map** shows the totals immediately. If targets or available capacity change before you apply, review the updated totals first.
- **Map selection**. Click **Point** or **Area**, pick on the map and review the preview in the panel. **Whole map** previews immediately. Esc during selection returns to your previous scope. Click **Apply** at the bottom to commit.
- **Needs and switches**. **Staff** and **Prisoners** each have separate satisfaction and freeze controls. Staff and prisoner satisfaction pages each have one page-wide Keep satisfied switch and one shared hours field. Keep satisfied starts off: Apply satisfies checked needs once. Turn it on and enter 1–720 game hours to give all checked needs in that submission the same duration. Frozen needs have no duration field. Browse needs in three columns; arrows move one column at a time and keep the last group in view. **Select all** and **Clear** edit the current group. **Apply** commits the selection and **Cancel selected** removes rules for checked needs in the selected people, preserving other needs and the other group. Switches such as **Free construction** show their current state in the action list.
- **Fields and checkboxes**. Construction, dismantling and installation each have their own 1–10 multiplier. Unticking a speed and applying restores that rate to 1×. Select all and Clear edit the draft. Income (intake, exports, power sales and daily grants), growth and yield fields are independent and submit changed fields only. Unsubmitted drafts survive category and layout changes. Building protection, contraband blocking and unlimited use apply checked options only; Select all and Clear edit drafts. Unlimited power and water have independent switches. Cancel applied removes the selected scope or fields without clearing unrelated settings. Multiplier and hour units sit outside numeric inputs.
- **Appearance**. Use the gear to set the font size and enter six-digit RGB hex values for the background, text and selection colors. The panel previews your edits, and **Apply** saves them for your profile. Search uses the same settings. Use **Defaults** and **Apply** to restore the original settings.

Use [the system and section guide](docs/engineering/cheat-panel-1.6.21.md) to locate all 23 categories. The [expansion index](docs/engineering/cheat-expansion.md#english-search-terms) lists English search terms for the 94 expansion topics.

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

## Searchable cheat index

The table covers the 106 original fields. See the [206 new fields](docs/engineering/cheat-expansion.md) for the rest. Related fields share a row, for a total of 228 entries. Choose your targets and settings, then click Apply. Finance presets fill the draft. Only the cash shortcuts below the list post immediately.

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
| 12 | Map → Expand map | Pick an edge, review the new dimensions and confirm to add one parcel on that side. |
| 13 | Map → Reveal whole map | Enable whole-map visibility; cancel to restore normal visibility checks. |
| 14 | Finance → Deposit funds | Enter an amount or choose a 10k, 20k, 50k or 100k preset. Confirm to make one deposit. |
| 15 | Finance → Withdraw funds | Release a balance lock first. Enter an amount or choose a preset, check it and submit one withdrawal. |
| 16 | Finance → Set balance | Enter a target balance and Apply once; loading does not repeat the operation. |
| 17 | Finance → Lock balance | Lock the exact current balance, including zero, fractions or debt; cancel to allow normal changes. |
| 18 | Finance → Minimum balance | Apply a balance floor; raise a lower balance to it. This is mutually exclusive with balance lock. |
| 19 | Finance → Daily grant multiplier | Set Daily to 1–10× under Income multipliers to change future daily grant payments. |
| 20 | Finance → Intake income multiplier | Set Intake to 1–10× under Income multipliers to change future payments for incoming prisoners. |
| 21 | Finance → Export income multiplier | Set Exports to 1–10× under Income multipliers to adjust future export payments. |
| 22 | Power → Transformer limit | Choose transformer scope and select stock 5000, a custom ceiling or unlimited throughput, then Apply. |
| 23 | Power → Transformer output multiplier | Select transformer scope and Apply a 1–10 output multiplier. |
| 24 | Power → Transformer minimum output | Pick transformers and set an output floor. Enable zero-input sustain separately to keep supplying power without input. |
| 25 | Power → Sustain zero-input output | Enable this on selected transformers to sustain their configured minimum output even with no input. |
| 26 | Power → Wireless transfer | Pick sending and receiving transformers, enter a kW allocation and Apply a directed link; cycles are rejected. |
| 27 | Power → Generator output multiplier | Click the rate in the Generator row. Enter 1–10 and apply to scale only this power source. |
| 28 | Power → Solar output multiplier | Click the rate in the Solar row. Enter 1–10 and apply to scale only this power source. |
| 29 | Power → Wind output multiplier | Click the rate in the Wind row. Enter 1–10 and apply to scale only this power source. |
| 30 | Power → Hybrid output multiplier | Click the rate in the Hybrid row. Enter 1–10 and apply to scale only this power source. |
| 31 | Power → Backup output multiplier | Click the rate in the Backup row. Enter 1–10 and apply to scale only this power source. |
| 32 | Power → Maximum solar output | Select Full output in the Solar row and enable it to generate at rated output even in low sunlight. |
| 33 | Power → Maximum wind output | Select Full output in the Wind row and enable it to generate at rated output even in low wind. |
| 34 | Power → Capacitor multiplier | Apply a 1–10 multiplier to regular and large capacitor contributions. |
| 35 | Power → Battery capacity multiplier | Apply a 1–10 capacity multiplier with matching charge, discharge and sale-unit conversion. |
| 36 | Power → Set battery charge once | Select battery scope and Apply 0–100% charge once; loading does not charge again. |
| 37 | Power → Lock battery charge | Select battery scope and Apply a continuing 0–100% charge lock. |
| 38 | Power → Minimum battery charge | Select battery scope and Apply a continuing 0–100% minimum charge. |
| 39 | Power → Power demand multiplier | Choose a device, area or whole map and Apply a 1–10 demand multiplier; scoped rules remain independent. |
| 40 | Power → Ignore power overload | Enable to bypass eligible stations’ overload shutdown condition. |
| 41 | Power → Link power networks | Allow physically connected standard power stations to supply one network. Use wireless transfer for distant links. |
| 42 | Finance → Electricity sale multiplier | Set Power sales to 1–10× under Income multipliers to change the price per unit of electricity actually sold. |
| 43 | Power → Unlimited power | Remove the power connection requirement for eligible equipment. Other operating conditions still apply. |
| 44 | Water → Unlimited water | Remove water connection requirements for eligible equipment. Pipe reach and hot water have separate controls. |
| 45 | Farming → Refill shed seeds | Pick a supported seed, enter units per shed and select sheds. Page through their remaining capacity before applying. |
| 46 | Farming → Refill shed compost | Set bags per shed and select sheds. Each receives compost up to its available capacity. Full sheds are skipped. |
| 47 | Farming → Refill shed fertilizer | Enter bags per shed and choose a scope. Paging inspects each shed. Applying adds premium fertilizer to all eligible sheds in that scope. |
| 48 | Farming → Run sprinkler | Check coverage, water supply and busy status for the selected sprinklers. Start one cycle and resume the simulation to let it finish. |
| 49 | Farming → Run scythe | Select automatic scythes and apply to start eligible machines harvesting mature crops within reach. |
| 50 | Farming → Run harvester | Select harvesters, check how many are ready and start a run. Track and operating conditions still matter. |
| 51 | Farming → Run collector | Request one cycle from basic and advanced gatherers. Running units do not restart. Power and space are still required. |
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
| 62 | Logistics → Clear garbage zone | Review the Garbage zone selection and remove eligible waste. Items already claimed for hauling stay with their jobs. |
| 63 | Logistics → Clear exports zone | Review eligible export cargo and its base value. On settlement, export multipliers and balance rules may affect the actual change. |
| 64 | Supplies → Unlimited Seeds | Check seeds under Unlimited use, then apply to reuse existing stock. You still need seeds to begin with. |
| 65 | Supplies → Unlimited Compost | Check compost under Unlimited use, then apply to reuse existing stock. You still need compost to begin with. |
| 66 | Supplies → Unlimited Fertilizer | Check premium fertilizer under Unlimited use, then apply to reuse existing stock. You still need premium fertilizer to begin with. |
| 67 | Supplies → Unlimited Food | Check ingredients under Unlimited use, then apply to reuse existing stock. You still need ingredients to begin with. |
| 68 | Supplies → Unlimited Building materials | Check building materials under Unlimited use, then apply to reuse existing stock. You still need building materials to begin with. |
| 69 | Staff → Spawn staff | Search for a staff role, enter the count, choose placement and Apply to spawn staff at no cost. |
| 70 | Prisoners → Receive prisoners | Select intake category and count, then Apply through the native arrival-registration path. |
| 71 | Staff → Satisfy staff needs | Select staff and needs. Keep satisfied is off by default for one-time satisfaction; enable it for 1–720 game hours. Cancel selected removes only checked need rules. |
| 72 | Prisoners → Satisfy prisoner needs | Select prisoners and needs. Keep satisfied is off by default; enable it for 1–720 game hours. Cancel selected preserves staff and other needs. |
| 73 | Staff → Freeze staff needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 74 | Prisoners → Freeze prisoner needs | Select this group and checked needs, then Apply without a duration; Cancel selected unfreezes only those needs. |
| 75 | Staff → Protect Staff | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 76 | Prisoners → Protect Prisoners | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 77 | Medical → Protect Selected person | Apply immunity, survival or their combination; survival still allows injury. Pick the target again when editing a selected person. |
| 78 | Staff → Workers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 79 | Staff → Farmers movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 80 | Staff → Guards movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 81 | Prisoners → Prisoners movement speed | Apply an independent 1–10 movement-speed multiplier for this actor group. |
| 82 | Prisoners → Total sentence | Select a prisoner and set, lengthen or shorten the total sentence. You can submit time served and security changes with it. |
| 83 | Prisoners → Time served | Select a prisoner and edit time served. Check the remaining term before submitting it with any total sentence changes. |
| 84 | Prisoners → Security category | Select a prisoner, choose security category and Apply, optionally with other edited prisoner fields. |
| 85 | Prisoners → Edit prisoner traits | Select a prisoner, choose traits and add/remove operations, then Apply the edits. |
| 86 | Gangs → Edit gang and rank | Select a prisoner, choose gang membership and rank, then Apply. |
| 87 | Prisoners → Release prisoner | Select a prisoner and use the normal release process rather than deleting the actor. |
| 88 | Research → Complete queued research | Review the queue and complete eligible queued research projects. |
| 89 | Research → Unlock all research | Waive research prerequisites while the rule is active. Disabling it restores requirements and keeps completed research. |
| 90 | Research → Unlock and complete all research | Review the list and confirm to unlock and finish eligible research in one operation. Completed work remains. |
| 91 | Reform → Settle course normally | Select a running course and Apply once; this does not establish an ongoing guaranteed-pass rule. |
| 92 | Reform → Pass course attendees | Select the current course and pass eligible attendees once. |
| 93 | Reform → Always pass selected course | Search and select a course type, then Apply; eligible attendees pass at normal graduation. |
| 94 | Security → Highlight contraband | Enable map highlights for contraband locations; this does not search or confiscate items. |
| 95 | Security → Control doors | Select doors and choose hold open, hold closed, open once or close once. Cancelling a hold restores eligible doors within the selection. |
| 96 | Security → Block contraband from rooms | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 97 | Security → Block contraband from visits | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 98 | Security → Block contraband from throws | Check and Apply this source to block its corresponding contraband creation or entry route. |
| 99 | Security → Guaranteed search discovery | Enable guaranteed discovery when a guard actually searches a target. |
| 100 | Security → Lock prison danger | Choose minimum, maximum or a custom 0–100 danger value and Apply the lock; cancel restores the prior danger value. |
| 101 | Security → Prevent escape tunnels | Enable to block new tunnelling and extension while retaining existing tunnels. |
| 102 | Time → Jump to time | Enter a time such as 0830 or choose the next meal, sleep or free time in the Medium Security regime. Jump forward once. |
| 103 | Weather → Set weather | In a prison with weather enabled, choose a weather type and apply it once. |
| 104 | Weather → Hold current weather | Enable to stop automatic weather changes; cancel to resume native changes. |
| 105 | Events → Pause random events | Enable to pause random event starts; events already running continue. |
| 106 | Events → Trigger selected event | Search for an event and Apply one trigger, subject to its event conditions. |

## Panel controls and subordinate choices

- **Launcher and layout**: click Cheats at the bottom of the map to open/close; drag to save its position, or use Reset dock in the gear menu. Compact mode has two columns; large/small window icons switch to/from three columns, with automatic compact fallback on narrow windows. Category arrows, pages and English/Chinese/Pinyin search reach the same catalog. Enabled cheats has its own expandable pages.
- **Values and submission**: independent multiplier drafts accept whole numbers 1–10; batteries use 0–100%, power uses kW, with units outside inputs. Select all/Clear edit drafts; review the indicated changes before you submit. Point/Area returns to panel preview, Whole map previews immediately, and Esc retains the previous scope. Review again if targets or capacity change.
- **Funds**: each bottom +10,000/−10,000 click makes one native transaction. Deposit and withdraw pages each offer 10,000/20,000/50,000/100,000 presets plus custom amounts; presets fill the draft until you submit. Cancel a balance lock before deposits/withdrawals; changes under a minimum must still respect its floor.
- **Need checklists**: staff choices are Bladder, Bowels, Food, Safety, Recreation, Comfort, Environment, Rest, Warmth; prisoner choices are Bladder, Bowels, Sleep, Food, Safety, Hygiene, Exercise, Family, Recreation, Comfort, Environment, Warmth, Privacy, Freedom, Clothing, Drugs, Alcohol, Spirituality, Literacy, Luxuries. Satisfaction pages each have one Keep satisfied switch and shared 1–720 game-hour input, defaulting to one-time action. Freeze has no duration. Three-column paging, Select all/Clear and Cancel selected operate on the current group and checked needs in the selected people.
- **Protection and prisoner edits**: staff, prisoners or a selected person can use immunity, survival or both. Survival permits injury. Security categories are Minimum Security, Medium Security, Maximum Security, Supermax, Death Row, Criminally Insane, Protective Custody. After selecting a prisoner, submit edited total/served sentence, security, trait add/remove, gang and rank fields together. People, courses, events and items list the current game’s available choices, with Chinese Pinyin/initial search.
- **Doors**: Hold open, Hold closed, Open once, Close once. Restore/cancel ongoing overrides restores eligible prior door modes. One-time open/close creates no continuing rule.
- **Weather and time**: weather choices are Hold current weather, Clear, Rain, Snow, Overcast, Heatwave, Torrential Rain, Deep Freeze, Lightning Storm, Extreme Heatwave; time choices are Specific time, Next meal, Next sleep, Next free time, using 24-hour HHMM for a specific time. Set weather can act once; Hold stops subsequent automatic changes.
- **Power and farming**: transformer ceilings offer stock 5000, custom or unlimited. Minimum power and zero-input sustain are applied separately. Wireless uses sender → receiver and allocation. Battery set-once, lock and minimum modes are distinct. Fertilizer effect offers compost/premium with ordered area precedence; unlimited supplies require matching stock first.
- **Appearance**: the gear sets font size and six-digit RGB hex background, text and selection colors. Preview then Apply; Defaults then Apply restores them. Appearance and launcher position belong to the player profile; ongoing rules belong to the prison save.
