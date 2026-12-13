# 作弊面板 · 1.6.21

[English](#english) · [全部功能](../Features.zh-CN.md) · [功能索引](../../README.md) · [94 项扩展和适用条件](cheat-expansion.md)

## 第一次打开

1. 保存并退出游戏。在管理器的「作弊」页勾选「启用游戏内作弊工具」，核对路径后应用。升级时保留已经生成的备份。首次建议使用一份另存的监狱。
2. 进入地图，从底部「作弊」打开面板。默认双栏使用顶部系统选择器，窗口足够大时可切换成系统、功能、设置三栏。拖动入口可以换位置。齿轮内有位置重置、配色、字号、推荐和即时金额设置。
3. 按 **F3** 搜索。例如「售电价格」可以输入 `shoudianjiage` 或 `sdjg`。在结果中点到目标后再修改。列表用滚轮、上下键、Page Up、Page Down、Home 和 End 导航。输入框获得焦点时，数字键和方向键优先用于编辑。
4. 想看附近能用的功能，先在地图点一下对象，再看「推荐」。点选囚犯会给出人员相关入口。推荐不会替你划范围。通过分区中的相关功能跳转可以返回原来的列表位置。
5. 收藏跟随本机玩家配置，最近使用随当前会话。保存监狱时只保存支持持久化的规则及其适用对象。打开别的监狱应重新选择目标，待确认操作不随存档恢复。

## 八种常用操作

| 你要做的事 | 怎样操作 | 提交之前看什么 |
| --- | --- | --- |
| 开启或解除规则 | 例如进入电力开启无限供电，再次进入可解除 | 当前开关和已启用列表反映实际规则，供水独立 |
| 执行一次 | 例如立即修复、指定一次天气 | 查看执行回执。已经结算的动作不因关闭面板而撤销 |
| 编辑数值 | 在数字框中只输入数值，按回车结束编辑 | 单位显示在框外。用时刻跳转时输入 0830 表示 08:30 |
| 分栏调节 | 在财政的收入倍数中分别输入接收、出口、售电和每日补助 | 每栏有自己的值。建造、拆除、安装也可以各自指定倍数 |
| 多选应用 | 设施保护可只勾门。全选与清空只改待提交内容 | 持续多选保存开关差异。批量一次性动作只处理所选目标。失败后核对保留的行 |
| 选择范围 | 点选、框选或全地图后核对数量。按 Esc 放弃本次拾取 | 无目标、忙碌和已准备好是不同状态。目标改变后重新核对 |
| 指定对象或配对 | 无线输电先点发送端再点接收端。人员编辑先选名单再改字段 | 核对对象、坐标和目标数，避免把只改一个人的操作交给整批 |
| 持续一段时间或到目标日 | 满足需求默认只执行一次，勾选持续后该组共用 1–720 游戏小时 | 冻结保持满足，经营日快进则会实际模拟沿途的收支、事件和任务 |

## 读懂预览

- **建造**　免建造费用和墙地免材料可以分别启用。房间面积是全图规则，必需物件要求按房间类型选择。扩地先选方向，看地图边界和前后尺寸，再确认。
- **农业**　点选喷洒器可看覆盖范围。预览区分匹配、就绪、缺水、忙碌等情况。启动数量表示已进入运行周期，暂停时需要恢复运行。小屋按品种和各自余量补充，框选时可逐间翻页核对坐标、库存、余量和本次可补量。翻页只供核对，提交会向选区内的小屋补充所选的一种物资。种子清单使用可放入小屋的种子，不限于自动播种记录。
- **物流与财政**　首页快捷金额直接记账。余额编辑器里的预设只填入草稿。出口显示原价和本次余额变化，两者可能受倍率和余额锁定影响。政府补助预览显示未付基础额，实际余额变化以结算回执为准。
- **电力和供暖**　点选有效变压器查看选取时的输入、输出及上限。无线配对显示起点与终点。冷热水管网分开设置，管网可直接跳到供暖。区域温度读数注明取样点与游戏时间，框内取中心点，不代表全区均值。
- **人员与研发**　人员统计只包含当前操作适用的对象。地图最多同时标出 32 名所选人员，实际人数以名单为准。研发按当前能完成的项目计数。课程申请前先核对到场人数。
- **取消和保存**　按 Esc 可先退出编辑、搜索或拾取。解除持续规则不会倒转已经完成的工作。批量动作或大额交易前另存一份。不要把「取消应用」当成存档回滚。

## 系统和分区

| 系统 | 分区 | Sections | 行数 |
| --- | --- | --- | ---: |
| 建造 · Construction | 施工与修复、造价和耗材、房间条件、设施保护 | Build and repair · Building costs · Room rules · Protection | 12 |
| 地图 · Map | 地图边界、改变地表、植被清理 | Map limits · Ground type · Vegetation | 10 |
| 财政 · Finance | 监狱余额、收入、支出 | Balance · Income · Expenses | 11 |
| 经营 · Business | 银行贷款、事故与估值、政府补助 | Loans · Value and incidents · Grants | 10 |
| 电力 · Power | 供电范围、变压器、发电和电容、电池、售电和维护 | Power supply · Transformers · Generation · Batteries · Sales and upkeep | 27 |
| 供水 · Water | 管网 | Pipe network | 3 |
| 供暖 · Heating | 热水网络、区域温度 | Hot water · Local heat | 4 |
| 农业 · Farming | 小屋库存、运行农机、农机规则、生长与收获 | Shed stock · Run equipment · Machine settings · Growth and harvest | 19 |
| 餐饮 · Catering | 厨房备餐、供餐与进食 | Meal prep · Serving and eating | 8 |
| 物流 · Logistics | 投放物品、区域清运 | Item delivery · Collection zones | 3 |
| 物资 · Supplies | 无限使用 | Unlimited use | 1 |
| 生产 · Production | 岗位和劳动、工坊 | Prison jobs · Workshop | 7 |
| 卫生 · Sanitation | 环境清洁、洗衣与配送 | Cleaning · Laundry | 6 |
| 医疗 · Medical | 救治与保护、疾病、成瘾 | Care and protection · Illness · Addictions | 14 |
| 员工 · Staff | 招聘与需求、移动和派工、士气与罢工 | Hiring and needs · Movement and jobs · Morale and strikes | 13 |
| 囚犯 · Prisoners | 接收与生活、身份与刑期、个人资金、纪律与压制、评分与风险、行为限制 | Intake and needs · Identity and term · Personal money · Discipline · Grades and risk · Restrictions | 31 |
| 帮派 · Gangs | 成员与招募、领地、解散帮派 | Recruitment · Territory · Disband | 12 |
| 研发 · Research | 研发队列 | Research queue | 3 |
| 改造 · Reform | 课程与学习、假释、授予资格 | Classes · Parole · Qualifications | 14 |
| 安保 · Security | 违禁品、门禁与秩序 | Contraband · Doors and safety | 6 |
| 时间 · Time | 时钟与快进、速率 | Clock and skip · Speed | 4 |
| 天气 · Weather | 天气与温度、光照 | Weather and heat · Lighting | 6 |
| 事件 · Events | 发生与收尾 | Event controls | 4 |

## English

[All manager and in-game features](../Features.en.md) · [Installation](../../README.en.md)

Save and exit the game. In the manager, enable **In-game cheat tools**, apply your choices, then open **Cheats** on a copy of your prison. Drag the launcher to move it. The gear controls its position, colors, fonts, cash shortcuts and suggestions.

Use **F3** to search names or Pinyin, for example `sdjg` for the electricity sale price. The wheel scrolls the list under the pointer. Use the arrow keys, Page Up, Page Down, Home and End to navigate outside an editor. **Pin** saves shortcuts to the local profile. Click an object on the map and choose **For you** to see relevant commands. Suggestions leave the scope unchanged.

| Control | What to expect |
| --- | --- |
| Toggle | Check live state before enabling or removing a rule. Water and power are independent. |
| One-time action | Check the receipt. Closing the window cannot undo work that already happened. |
| Number | Enter digits only. Units appear beside each field. Enter 0830 for 08:30. |
| Independent fields | Edit construction, demolition and installation separately. Income has four values. |
| Checklist | Select all and Clear edit the draft. Check the result of each submitted change. Retry failed fields. |
| Scope | Pick, drag or select the whole map. Esc cancels the new selection. Recheck changed targets before confirming. |
| Object or pair | Verify the people selected or the sender and receiver coordinates. Recommendations never submit work. |
| Timed rule | A single needs action is the default. A timed action shares one duration of 1–720 hours across checked needs. Advancing days runs the actual simulation. |

The shed arrows inspect individual sheds. Applying supplies adds only the chosen type to every eligible selected shed. Grant quotes show unpaid base amounts. Check the actual balance change after settlement. Machine counts distinguish readiness from a started cycle. Resume the simulation for machines to finish. Previewed export value can differ from the account change. A temperature reading represents a tile or the center of a region. Transformer values are snapshots. Only the first 32 selected people are highlighted at once. The total shown covers the eligible selection. Pinning a command does not enable it. Persistent rules follow their prison, while selections and pending confirmations must be made anew after loading.

## 开发验收

原有 312 条检索记录保留稳定标识，常规列表为 228 行，包含 35 组组合编辑器。不要将行数和作弊机制数相加。检查目录执行 `python tools/check_cheat_systems.py` 和 `python tools/check_cheat_docs.py`。Windows x64 下用 Zig 运行 `tools/tests/cheat_panel` 中的 test_navigation、test_details、test_people、test_classic，分别指定工作区内的 `--out` 路径和 `--zig`。这些测试用受控替身模拟外部游戏服务。真实进程的保存重载、状态回读及帧时间须另外验证。

玩家偏好保存在 `qol-cheats-navigation.dat`。生成目录时，旧输出的有序功能名称列表可由 `legacyOutputIndices` 和同一文件的 `featureOrder` 无损恢复。加载器保留旧字段兼容，并拒绝越界、重复和两套表示同时存在的记录。升级前校验旧布局和已识别指纹，构建后核对实际应用、还原的二进制哈希与备份。
