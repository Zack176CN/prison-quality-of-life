# 1.6.21 作弊面板扩展功能对照

[全部功能](../Features.zh-CN.md) · [All features](../Features.en.md) · [English search terms](#english-search-terms)

本表以 80 项系统建议、6 项电力建议和 8 项时间及环境建议为对照。下表列的是面板可以搜索的字段。同组字段可在一页中分开调整，每一行建议可能对应多个操作。原有面板功能也保留在分类中。

**范围审查结果**　已对齐 79 项，范围缩小 4 项，条件适用 8 项，效果不同 2 项，效果待证 1 项。已对齐表示操作路径和效果符合原建议的范围。测试采用代码核对、隔离模块测试、面板模拟点击及真实客户端抽查，覆盖程度各不相同。其余各行明确标注适用条件、差异或待验证内容。

## 如何使用

1. 备份要试用的监狱存档。退出游戏，在管理器中勾选作弊面板后应用补丁。应用后进入游戏，从作弊入口打开面板。
2. 紧凑模式按系统切换，宽屏模式左侧选系统、中间选功能、右侧设置参数。可以搜索表中字段。数字框只填数值，单位显示在框外。
3. 对需要指定对象的功能，先点选、框选或选择全地图，再核对范围。修改数值或勾选后点击「应用」。要停用持续效果，选择相应对象和字段，再点「取消应用」。
4. 「已启用的作弊」显示仍然有效的持续规则。已经发生的拆除、清除、结算和时间推进无法用「取消应用」撤回。测试此类操作前另存一份。
5. 正常保存监狱再退出。切换存档后检查该监狱自己的规则。未应用的输入及临时选区不保存。

## 分类与计数

建造、地图、财政、经营、电力、供水、供暖、农业、餐饮、物流、物资、生产、卫生、医疗、员工、囚犯、帮派、研发、改造、安保、时间、天气、事件。

原有 106 条检索记录加上 206 个新字段，合并同组后在 23 个分类共显示 228 行。新增字段中有 41 个一次性操作。其余 165 个是持续或可取消的设置，部分在达到条件后自动结束。下表编号用于对照需求，游戏面板不显示编号。

| 原建议 | 系统 | 对应字段 | 范围审查 | 实际作用及限制 |
|---|---|---|---|---|
| 01 无需建筑材料 | 建造 | 地面与墙体免材料 | 已对齐 | 建墙、铺地可直接处理地材定义指定的建筑材料。安装实际设备仍需该件设备。 |
| 02 远程施工 | 建造 | 远程建墙和铺地、远程拆墙和拆卸、远程安装设备 | 已对齐 | 建墙铺地、拆墙拆卸、安装设备三类可分别设置。 |
| 03 建筑拆除全额返还 | 建造 | 拆墙与铲除地板返款 | 范围缩小 | 拆墙及铲除可识别地板可返还材料费用的 0–100%。拆卸设备回收实物，出售设备或管线保留原结算。清空室内后自动铺混凝土的工单无法单独识别。 |
| 04 解除房间物品要求 | 建造 | 免除房间物品要求 | 已对齐 | 按原生房间类型设置物品要求，另有选择器。 |
| 05 解除室内外建造限制 | 建造 | 解除仅限室内、解除仅限室外 | 已对齐 | 室内、室外限制分别设置。也影响房间有效性的对应判定。 |
| 06 牢房品质修改 | 建造 | 指定牢房品质 | 已对齐 | 点选、框选或全图后显示选中牢房的原版品质上限范围，按数值设置牢房等级。 |
| 07 免费购买土地 | 地图 | 原版购买土地免费 | 已对齐 | 作用在原版土地购买和扣款流程。 |
| 08 地形修改器 | 地图 | 地形改为泥地、地形改为草地、地形改为沙地、地形改为浅水 | 已对齐 | 泥、草、沙、浅水四类地形可框选。 |
| 09 一键清空地表 | 地图 | 清除普通树木和灌木、分类清除树木、灌木、树桩和倒木 | 范围缩小 | 快速清除普通树和灌木。分类清除时还可独立选择树桩、倒木。未将施工碎料和草皮物资当作野生石块或杂草。 |
| 10 禁止自然植被再生 | 地图 | 禁止普通树自然扩散 | 范围缩小 | 阻止选区内普通树自然繁殖。未找到灌木、杂草随机再生的独立入口。新地图、购地生成和手动种树仍保留。 |
| 11 免除员工工资 | 财政 | 免除全部员工工资、工人工资、警卫工资、行政人员工资、其他员工工资 | 已对齐 | 按原版工资账目分为工人、警卫、行政、其他员工四类。可单独免除或开启全部免除。员工个人工资计算保留。同一账目中的细分岗位共用设置。 |
| 12 免除日常运营费用 | 财政 | 免除食材和员工餐费用、免除维修费用、免除基础建材采购费、免除种苗与肥料采购费 | 条件适用 | 食材和员工餐、维修、基础建材、农业种苗及肥料四组可分别免除。保留正数退款。没有核实到原版独立的垃圾处理费。 |
| 13 免除税务 | 财政 | 免除企业税 | 已对齐 | 实际企业税豁免。 |
| 14 贷款修改器 | 经营 | 设置未偿还本金、贷款额度上限、贷款日利率、清除贷款本金 | 已对齐 | 本金、额度上限、日利率和清除本金均有操作。 |
| 15 无限政府补助任务 | 经营 | 同时接取不限补助 | 已对齐 | 取消同时接取数限制，符合原文的开关选项。 |
| 16 立即完成补助任务 | 经营 | 结算已接补助、批量结算补助 | 已对齐 | 单项或批量选择已接补助，可全选，由原生目标结算剩余奖励。 |
| 17 监狱估值倍数 | 经营 | 监狱估值与出售倍数 | 已对齐 | 作用于实际估值和出售金额。 |
| 18 锁定无事故天数 | 经营 | 锁定无事故天数、设置无事故天数并解除锁定 | 已对齐 | 可单次设无事故天数后解除锁定，也可设定持续锁定。 |
| 19 无限热水 | 供暖 | 无限热水 | 已对齐 | 真实热水消费者能够取得热水。 |
| 20 水压倍数 | 供水 | 水泵水压倍数 | 已对齐 | 水泵实际注入压力与冷水压力上限随倍率调整。 |
| 21 无限供水距离 | 供水 | 冷水管无限距离、热水管无限距离 | 已对齐 | 冷/热各自开关，104格水管分开实测，断路、冻结及关闭的阀门保留。 |
| 22 热水锅炉效率倍数 | 供暖 | 锅炉出水倍数 | 已对齐 | 锅炉热水注入与输出上限按倍率调整。 |
| 23 区域恒温 | 供暖 | 锁定区域温度 | 已对齐 | 设定 0–50℃。选区按需扩展，重叠处用最后设置的温度。隔离测试覆盖 121 条规则。 |
| 24 管道永不冻结 | 供暖 | 管道防冻、阀门防冻 | 已对齐 | 管道/阀门分别保护，两类旧合并存档还原为全选。 |
| 25 无限成品餐食 | 餐饮 | 囚犯成品餐、员工成品餐 | 已对齐 | 员工和囚犯可分开设置。原本三份的熟食连续实际供餐六次仍为三份，空桌不会凭空出现食物。 |
| 26 立即补满供餐桌 | 餐饮 | 按政策补满供餐桌 | 已对齐 | 整张或部分入框的供餐桌均可补。成品餐按现行餐量政策生成，低、中、高分别验证到 33、66、99 单位。 |
| 27 烹饪速度倍数 | 餐饮 | 厨房烹饪速度倍数 | 已对齐 | 真实烹饪速度，仍需客户端分别观察厨师和囚犯厨工。 |
| 28 烹饪产量倍数 | 餐饮 | 厨房熟食产量倍数 | 已对齐 | 增加烹饪后实际成品栈的数量。 |
| 29 餐食永不变质 | 餐饮 | 厨房熟食不过期、供餐桌熟食不过期 | 已对齐 | 厨房与供餐桌可独立勾选，囚犯和员工熟食均覆盖。保留原料腐坏，旧合并规则恢复为两类全选。 |
| 30 无限干净餐盘 | 餐饮 | 无限干净餐盘 | 已对齐 | 供餐桌可创建真实净餐盘，永远保留最后一个，有原料扣量对照。 |
| 31 厨房远程供餐 | 餐饮 | 厨房直送供餐桌 | 已对齐 | 按烹饪设施所在厨房和实际供餐分配直送，支持员工餐、囚犯餐。没有空位时可并入同类同品质餐堆，保留已被预订的餐。 |
| 32 餐食效果倍数 | 餐饮 | 进食恢复倍数 | 已对齐 | 每口饥饿恢复可增量，消耗食物的数量仍由真实进食决定。 |
| 33 立即恢复生命值 | 医疗 | 立即恢复生命值 | 已对齐 | 选区内失去行动能力的在世人员也能恢复。死亡、删除和失效身份不处理。 |
| 34 生命值自动恢复 | 医疗 | 员工每5分钟回血、囚犯每5分钟回血 | 已对齐 | 员工、囚犯分别设置每5游戏分钟恢复量。 |
| 35 医生治疗速度倍数 | 医疗 | 医生治疗速度倍数 | 已对齐 | 原生治疗量增加，测试区分医疗与其他行动。 |
| 36 立即治愈疾病 | 医疗 | 治愈常见疾病 | 条件适用 | 清除病毒、致命病毒、食物中毒、感冒、流感五种疾病。可作用于暂时无法行动的人，保留伤口、溺水及特殊转化状态。 |
| 37 疾病免疫 | 医疗 | 免疫常见疾病、普通病毒、致命病毒、食物中毒、感冒、流感 | 已对齐 | 病毒、致命病毒、食物中毒、感冒、流感分别设置，还有全部常见疾病开关。 |
| 38 解除成瘾 | 医疗 | 戒除药物成瘾、治疗酒精成瘾、批量戒除成瘾 | 已对齐 | 酒精和药物分别走原生治疗操作。 |
| 39 禁止再次成瘾 | 医疗 | 禁止新增药物成瘾、禁止新增酒精成瘾、指定囚犯防止药物成瘾、指定囚犯防止酒精成瘾 | 已对齐 | 药物、酒精分别设置，支持按囚犯范围持续免疫，另保留旧的全图开关。 |
| 40 锁定员工士气 | 员工 | 锁定员工士气 | 已对齐 | 整体员工士气可锁定，包括0%。 |
| 41 禁止员工罢工 | 员工 | 阻止员工发起新罢工 | 已对齐 | 拦截新罢工的发起。 |
| 42 员工工作速度倍数 | 员工 | 厨师、清洁工、园丁与农民、医生与护理员、工人与维修 | 已对齐 | 厨师、清洁工、园丁及农民、医生及护理员、工人及维修分别设定。医生治疗与医疗类专用倍率可共同生效。 |
| 43 员工瞬间到达工作地点 | 员工 | 工人快速到岗、厨师快速到岗、清洁工快速到岗、园丁快速到岗、农民快速到岗 | 条件适用 | 已分配且可通行的岗位能直接到达。目标仍受原版通行、权限和障碍检查，其他移动保留原路径。 |
| 44 员工无限搬运能力 | 员工 | 同类物资入库搬运倍数 | 范围缩小 | 可提高同格、同种、无预留物资的入库和搬移量。容器、已预订物品、必须按指定数量装填的任务保留原数量。 |
| 45 员工永不辞职 | 员工 | 罢工后不辞职 | 条件适用 | 阻止工资罢工失败后的主动辞职。保留玩家解雇及正常离场。尚未证实其他离场信号属于主动辞职。 |
| 46 囚犯个人资金修改 | 囚犯 | 设定囚犯个人资金、增加囚犯个人资金、减少囚犯个人资金、锁定囚犯个人资金 | 已对齐 | 设置、加减、锁定个人资金，有人员范围。 |
| 47 囚犯年龄修改 | 囚犯 | 设置囚犯年龄 | 已对齐 | 改变选中囚犯实际年龄，更新个人资料。 |
| 48 锁定囚犯服从度 | 囚犯 | 调整囚犯压制度、锁定囚犯压制度 | 已对齐 | 一次设置或锁定原版压制。压制会减少部分需求引发的违规，达到 50% 会阻止一类同帮支援反应。数值代表压制强度，不代表所有行为的服从概率。 |
| 49 禁止囚犯打架 | 囚犯 | 禁止主动攻击员工、禁止主动攻击囚犯 | 已对齐 | 分别阻止主动攻击员工或囚犯。保留受击后的自卫、已有对手和访客相关判断。 |
| 50 禁止囚犯破坏设施 | 囚犯 | 禁止囚犯破坏设施 | 已对齐 | 按人或选区阻止主动破坏已安装设施，包括电气破坏、独立破门和帮派主动攻击。地面散落物照常处理。 |
| 51 禁止囚犯越狱 | 囚犯 | 阻止地面越狱、阻止地道越狱 | 已对齐 | 分开拦截新的普通越狱和地道越狱，包含刑事精神病人的逃跑意图。已经开始的逃跑和已有地道继续按原版处理。 |
| 52 囚犯惩罚时间修改 | 囚犯 | 囚禁剩余时间、禁闭剩余时间 | 已对齐 | 两种处罚可设剩余时长，0结束。上限1440小时。 |
| 53 囚犯再犯罪率修改 | 囚犯 | 指定再犯罪率 | 已对齐 | 个人再犯罪概率与假释资格独立，有已保存的个人规则。 |
| 54 囚犯评分修改 | 囚犯 | 惩罚评分、改造评分、健康评分、安保评分、劳动经验评分、教育加分 | 条件适用 | 五项原版评分独立设置。教育加分加到刚计算的改造分，最高 100，已指定改造分时优先采用指定值。原版没有独立的第六项教育成绩，不改动证书或出勤。 |
| 55 囚犯自动获得工作资格 | 改造 | 授予工坊资格、授予厨房资格、授予木工资格、授予通识教育资格、授予农业资格、批量授予工作资格 | 已对齐 | 五项原生劳动资格可分别或批量授予，重复授予保持原状态。 |
| 56 立即清洁监狱 | 卫生 | 清除地面污垢与散落垃圾 | 已对齐 | 清除地面污渍、无人使用的散落垃圾袋与鼠粪。跳过储存、在途、已被工单预订及收运区内的垃圾。 |
| 57 永久保持清洁 | 卫生 | 保持地面清洁 | 已对齐 | 即使地面已清洁，也能预先启用选区规则，持续阻止地面污垢。 |
| 58 洗衣速度倍数 | 卫生 | 洗衣机速度、熨衣板速度 | 已对齐 | 洗衣机和长短熨衣板分别设1～10倍。旧单项存档自动恢复至两类，新存档可独立设定和取消。 |
| 59 无限干净囚服 | 卫生 | 无限干净囚服 | 已对齐 | 选择洗衣房或全图，正常领取后真实净衣栈维持原数，空篮维持空篮。配送中的篮筐按原生来源房间句柄判断。 |
| 60 囚服远程配送 | 卫生 | 囚服远程配送 | 已对齐 | 扣一件净衣、配送到原版认定的有效床位，保留已有库存或工单的排重。 |
| 61 衣物永不变脏 | 卫生 | 囚服不变脏 | 已对齐 | 按囚犯或全图消除当前衣物需求并停止后续增长。取消后恢复，其他独立冻结项保留。旧全图设置兼容。 |
| 62 工坊生产速度倍数 | 生产 | 锯床加工速度、冲压机加工速度、木工台加工速度 | 已对齐 | 锯床、冲压机和木工台可独立调速。 |
| 63 工坊生产产量倍数 | 生产 | 工坊产量倍数、车牌产量、木板产量、高级床产量、车牌坯产量 | 已对齐 | 车牌、木板、高级床和车牌坯可分别设置，原生产出数量验证为6、8、10、12。 |
| 64 工坊无需原材料 | 生产 | 锯床免金属制车牌坯、锯床免原木制木板、冲压机免车牌坯、木工台免木板制高级床 | 已对齐 | 分别免除四种工序原料。同一锯床两种配方都选中时按生产批次轮换。已投入本批的材料按原版结算。 |
| 65 解除劳动人数限制 | 生产 | 劳动房间岗位上限 | 已对齐 | 修改劳动房间岗位上限。降低人数、取消及重载保留已分配的岗位，空缺后按新上限管理。 |
| 66 囚犯劳动效率倍数 | 生产 | 清洁劳动、洗衣劳动、厨房劳动、农业劳动、工坊劳动 | 已对齐 | 囚犯清洁、洗衣、厨房、农业、工坊各自计速，分类工单隔离对照为7/6/5/4/3倍。 |
| 67 成品自动出售 | 生产 | 车牌自动出口、木板自动出口、高级床自动出口、车牌坯自动出口 | 已对齐 | 新产出的四种工坊货品分别结算，只处理新增量。车牌坯无独立售价时按钢材采购价和实际产量分摊，原版每个 5。 |
| 68 农作物无限收获 | 农业 | 菜园收获后再生、农田收获后再生 | 已对齐 | 菜园和农田可分别勾选，四种组合在三种底版、两档政策间隔下均有回归。 |
| 69 果树永久结果 | 农业 | 果树无限结果 | 条件适用 | 四种原版果树本身多年生。开启后收获完可提前进入下一轮结果，未找到原版按树龄或收获次数停止生产的判定。 |
| 70 无视种植季节 | 农业 | 菜园缺水仍可生长、农田缺水仍可生长 | 效果不同 | 原版 11 种可食植物的四季生长对照未检出季节差异。当前允许菜园和农田共七种作物在缺水时继续生长，不改变枯萎规则。 |
| 71 农业自动化装置范围倍数 | 农业 | 初级收集器作业范围、高级收集器作业范围、喷洒装置作业范围、自动镰刀作业范围、轨道收割机作业宽度 | 已对齐 | 初级和高级收集器、喷洒器、自动镰刀以及轨道收割机分别设置 1–10 倍。轨道设备扩展两侧作业宽度，保留原行车路径。 |
| 72 农业自动化装置无冷却 | 农业 | 初级收集器无冷却、高级收集器无冷却、自动镰刀无冷却、轨道收割机无冷却、喷洒装置无冷却 | 已对齐 | 上述五类设备可独立取消冷却。需有有效目标和工作条件，缺水地块可触发喷洒，已湿润地块不会空转。 |
| 73 农业装置无线运行 | 农业 | 初级收集器独立供电、喷洒装置独立供水、高级收集器独立供电、自动镰刀独立供电、轨道收割机独立供电 | 已对齐 | 分别为四类用电农机免电，为喷洒器免水。种子、堆肥和优质肥料由物资分类的无限使用控制，需先备至少一份相应物资。旧版免电自动迁移。 |
| 74 农产品直接入库 | 农业 | 农产品收获直接入库 | 已对齐 | 能点选、框选或指定全图来源，已登记的农产品进入最近相容仓储货架，保留存档范围与预约排重。 |
| 75 禁止帮派招募 | 帮派 | 禁止红帮招募、禁止蓝帮招募、禁止绿帮招募 | 已对齐 | 分别禁止三种颜色的帮派招募新人。 |
| 76 禁止帮派占领区域 | 帮派 | 禁止新增帮派占领、清除现有帮派占领、禁止红帮占领、禁止蓝帮占领、禁止绿帮占领、清除红帮现有占领、清除蓝帮现有占领、清除绿帮现有占领 | 已对齐 | 红、蓝、绿可分别禁止新增占领，也能按颜色或一次性清除现有占领。清除不取消已有禁令。 |
| 77 调整帮派影响力 | 帮派 | 红帮领地与招募影响力、蓝帮领地与招募影响力、绿帮领地与招募影响力 | 已对齐 | 按颜色调整领地竞争和新增招募进度。100% 为原版，0% 不增加，200% 增量翻倍。禁止招募仍能阻止最终加入。 |
| 78 解散指定帮派 | 帮派 | 解散红帮、解散蓝帮、解散绿帮 | 已对齐 | 选择帮派，对仍在监狱的活成员执行原版退帮流程，包含暂时失去行动能力的成员。 |
| 79 假释必定通过 | 改造 | 全体假释听证必通过、轻刑犯假释必通过、普通犯假释必通过、重刑犯假释必通过、保护性拘禁假释必通过、超重刑犯假释必通过、死刑犯符合假释时必通过、精神病犯符合假释时必通过 | 已对齐 | 正常假释听证按全体或七个安保类别设置。未进入听证时个人再犯概率保持原值。 |
| 80 改造课程学习速度倍数 | 改造 | 默认课程理解速度、指定课程理解速度 | 效果待证 | 默认或逐门课程调整理解增长。实际需要的结业场次还受原版出勤、课程周期和考核影响，未验证按相同倍数缩短。 |
| 81 电池充电速度倍数 | 电力 | 电池充电速度倍数 | 已对齐 | 实际充电量按单位时间调整。 |
| 82 电池放电速度倍数 | 电力 | 电池放电速度倍数 | 已对齐 | 单位时间实际可放电量调整。 |
| 83 发电设备无需维护 | 电力 | 免除发储电设备维护费 | 条件适用 | 仅免除实际发生的设备维护费。已核的九种原版及 DLC 发储电设备未声明日维护费，带负维护费的自定义设备才观察到节省。 |
| 84 电力消耗减免 | 电力 | 电力消耗减免 | 已对齐 | 真实消耗可减免0–100%。 |
| 85 电动设备独立供能 | 电力 | 选区设备独立供电 | 已对齐 | 局部供电可指定设备和选区，按需扩展。兼容旧规则名，700 条选区经实际保存重载。 |
| 86 电力出售数量倍数 | 电力 | 售电数量倍数 | 已对齐 | 实际售电数量与财务入账一起变化。 |
| 87 永久白天 | 天气 | 永久白天光照 | 已对齐 | 保留真实时钟，固定白天光照。 |
| 88 永久夜晚 | 天气 | 永久夜晚光照 | 已对齐 | 保留真实时钟，固定夜晚光照。 |
| 89 修改游戏日期 | 时间 | 快进至经营日（20倍） | 效果不同 | 沿原版模拟以 20 倍速推进到目标经营日，不能倒退。原版直接跨五日只日结一次，回拨又重复结算，会破坏账本。 |
| 90 锁定环境温度 | 天气 | 锁定室外温度 | 已对齐 | 室外温度有两种原生天气实现和热仿真对照。 |
| 91 天气持续时间修改 | 天气 | 天气剩余时间 | 已对齐 | 普通天气和有预报的当前时段均支持 0–1440 游戏分钟。后续预报顺延或提前，保留各段天气与时长。0 在下次模拟更新时切换。 |
| 92 延长每日游戏时间 | 时间 | 每游戏日现实分钟数 | 已对齐 | 可设1倍速下每日现实分钟数。 |
| 93 自定义模拟速度 | 时间 | 自定义模拟速度 | 已对齐 | 0.25、0.5及整数倍速，保留暂停。 |
| 94 立即结束当前随机事件 | 事件 | 结束全部可收尾事件、结束指定事件 | 条件适用 | 可选指定或全部有正常收尾路径的事件。重叠停电、冻管及同房间事件分别处理，最后一例结束才解除共享效果。任务脚本托管的事件仍由游戏结算。 |

## English search terms

The 94 entries below cover 206 searchable fields. The full [English guide](../Features.en.md) explains their effects alongside the original tools. Each row references the proposal number above. Search for a field in the last column. The list includes conditional and partial implementations. Save a separate copy before settling grants, removing objects, or advancing the simulation. Turning off a rule cannot undo these actions.

**Limits worth knowing**

- Refunding walls and floors excludes equipment and utility pipes. Vegetation clearing covers trees, shrubs, stumps and fallen trees. Growth control affects natural tree spread.
- Fast travel requires an assigned, reachable job. Haul multipliers apply to compatible unreserved stacks. Strike protection does not prevent dismissal.
- The dry-growth options help seven field and allotment crops grow without water. They do not disable withering or rewrite the seasons.
- Learning speed affects comprehension. The effect on sessions needed to graduate has not been confirmed. Equipment fee waivers save money only when the equipment carries a maintenance charge.
- Advancing to a day runs the intervening simulation at 20×. It cannot rewind. Scenario-controlled events still follow their own scripts.

| No. | Feature | Search terms |
|---|---|---|
| 01 | Build without ground supplies | Build without ground supplies |
| 02 | Remote work | Build walls and floors remotely, Remote demolition and removal, Remote installation |
| 03 | Wall and floor refund | Wall and floor refund |
| 04 | Room object requirements | Room object requirements |
| 05 | Placement restrictions | Allow indoor items outdoors, Allow outdoor items indoors |
| 06 | Cell quality grade | Cell quality grade |
| 07 | Free land purchase | Free land purchase |
| 08 | Terrain | Mud terrain, Grass terrain, Sand terrain, Shallow water |
| 09 | Clear vegetation and deadwood | Clear trees and shrubs, Clear selected vegetation |
| 10 | Block natural tree spread | Block natural tree spread |
| 11 | Waive staff costs | Waive all wages, Worker wages, Guard wages, Administration wages, Other staff wages |
| 12 | Operating expenses | Waive food and staff meal costs, Waive repair costs, Waive building supplies costs, Waive seed and fertiliser costs |
| 13 | Waive corporation tax | Waive corporation tax |
| 14 | Bank loan | Set outstanding principal, Loan limit, Daily loan interest, Clear outstanding loan |
| 15 | No grant limit | No grant limit |
| 16 | Complete accepted grant | Complete accepted grant, Settle selected grants |
| 17 | Prison valuation | Prison valuation |
| 18 | Lock incident-free days | Lock incident-free days, Set days and release lock |
| 19 | Hot water supply | Hot water supply |
| 20 | Pump pressure | Pump pressure |
| 21 | Unlimited pipe distance | Unlimited cold water distance, Unlimited hot water distance |
| 22 | Boiler output | Boiler output |
| 23 | Fix area temperature | Fix area temperature |
| 24 | Prevent frozen pipes | Protect pipes from frost, Protect valves from frost |
| 25 | Unlimited prepared meals | Prisoner meals, Staff meals |
| 26 | Restock serving tables | Restock serving tables |
| 27 | Cooking speed | Cooking speed |
| 28 | Kitchen batch size | Kitchen batch size |
| 29 | Keep cooked meals | Preserve cooked food in kitchens, Preserve food on serving tables |
| 30 | Unlimited clean trays | Unlimited clean trays |
| 31 | Direct meal delivery | Direct meal delivery |
| 32 | Hunger relief per meal | Hunger relief per meal |
| 33 | Restore health | Restore health |
| 34 | Health every 5 game minutes | Staff health per 5 game minutes, Inmate health per 5 game minutes |
| 35 | Doctor treatment speed | Doctor treatment speed |
| 36 | Clear common illnesses | Clear common illnesses |
| 37 | Resist common illnesses | Resist common illnesses, Virus, Deadly virus, Food poisoning, Cold, Flu |
| 38 | Treat addiction | Treat drug addiction, Treat alcohol addiction, Treat selected addictions |
| 39 | Prevent new addictions | Prevent drug addiction, Prevent alcohol addiction, Block drug addiction by inmate, Block alcoholism by inmate |
| 40 | Lock staff morale | Lock staff morale |
| 41 | Prevent new staff strikes | Prevent new staff strikes |
| 42 | Staff job speed | Cook work speed, Janitor work speed, Gardener and farmer speed, Doctor and orderly speed, Worker job speed |
| 43 | Fast job travel | Worker travel, Cook travel, Janitor travel, Gardener travel, Farmer travel |
| 44 | Combine store deliveries | Combine store deliveries |
| 45 | No resignations after strikes | No resignations after strikes |
| 46 | Prisoner cash | Set prisoner cash, Give prisoners cash, Deduct prisoner cash, Lock prisoner cash |
| 47 | Set prisoner age | Set prisoner age |
| 48 | Prisoner suppression | Set suppression once, Lock prisoner suppression |
| 49 | Prevent fighting | No attacks on staff, No attacks on inmates |
| 50 | Prevent vandalism | Prevent vandalism |
| 51 | Prevent escape | Block surface escapes, Block tunnel escapes |
| 52 | Punishment time left | Lockdown time left, Solitary time left |
| 53 | Reoffending chance | Reoffending chance |
| 54 | Prisoner grades | Punishment grade, Reform grade, Health grade, Security grade, Work experience grade, Education bonus |
| 55 | Grant qualification | Workshop induction, Kitchen safety, Carpentry, General education, Farm training, Grant multiple qualifications |
| 56 | Clean floors and loose waste | Clean floors and loose waste |
| 57 | Keep floors clean | Keep floors clean |
| 58 | Laundry and ironing speed | Washing speed, Ironing speed |
| 59 | Unlimited clean uniforms | Unlimited clean uniforms |
| 60 | Remote uniform delivery | Remote uniform delivery |
| 61 | Keep uniforms clean | Keep uniforms clean |
| 62 | Workshop speeds | Saw speed, Press speed, Carpentry speed |
| 63 | Workshop output | Workshop output, Licence plate yield, Board yield, Superior bed yield, Plate blank yield |
| 64 | Workshop without inputs | Saw blanks without metal, Saw boards without logs, Press plates without blanks, Make beds without boards |
| 65 | Room job limit | Room job limit |
| 66 | Prisoner job speed | Prisoner cleaning speed, Prisoner laundry speed, Prisoner kitchen speed, Prisoner farming speed, Prisoner workshop speed |
| 67 | Export workshop goods | Export licence plates, Export boards, Export superior beds, Export plate blanks |
| 68 | Regrow after harvesting | Garden crops regrow, Field crops regrow |
| 69 | Repeat fruit harvest | Repeat fruit harvest |
| 70 | Grow without water | Garden crops without water, Field crops without water |
| 71 | Machine range | Basic collector range, Advanced collector range, Sprinkler range, Auto scythe range, Rail harvester width |
| 72 | No cooldown | Basic collector no cooldown, Advanced collector no cooldown, Auto scythe no cooldown, Rail harvester no cooldown, Sprinkler no cooldown |
| 73 | Independent farm utilities | Power basic collectors, Water for sprinklers, Power advanced collectors, Power auto scythes, Power rail harvesters |
| 74 | Store harvested produce | Store harvested produce |
| 75 | Block gang recruitment | Block Red recruitment, Block Blue recruitment, Block Green recruitment |
| 76 | Gang territory | Prevent new gang takeovers, Clear existing gang control, Block red gang takeovers, Block blue gang takeovers, Block green gang takeovers, Clear red gang control, Clear blue gang control, Clear green gang control |
| 77 | Gang influence | Red territory and recruitment, Blue territory and recruitment, Green territory and recruitment |
| 78 | Disband gang | Disband Red gang, Disband Blue gang, Disband Green gang |
| 79 | Pass parole hearings | Pass parole (all inmates), Minimum security, Medium security, Maximum security, Protective custody, Supermax, Death row (if eligible), Insane (if eligible) |
| 80 | Learning speed | Learning speed (default), Learning speed by course |
| 81 | Battery charge speed | Battery charge speed |
| 82 | Battery discharge speed | Battery discharge speed |
| 83 | Waive generator upkeep | Waive generator upkeep |
| 84 | Reduce power use | Reduce power use |
| 85 | Off-grid power | Off-grid power |
| 86 | Energy export volume | Energy export volume |
| 87 | Daylight lighting | Daylight lighting |
| 88 | Night lighting | Night lighting |
| 89 | Fast-forward to day (20x) | Fast-forward to day (20x) |
| 90 | Outdoor temperature | Outdoor temperature |
| 91 | Remaining weather time | Remaining weather time |
| 92 | Real minutes per day at 1x | Real minutes per day at 1x |
| 93 | Simulation speed | Simulation speed |
| 94 | End supported active events | End supported active events, End one active event |

## 维护与复查

面板检索和分派共享 [systems.inc](../../features/cheat_panel/systems.inc)。编号 01 至 94 对应动作 58 至 151。维护时应保持动作编号和字段顺序稳定。新增操作要同步检查存档默认值、取消效果和切换监狱后的状态。先运行 [注册表检查](../../tools/check_cheat_systems.py)，再用 [导航](../../tools/tests/cheat_panel/test_navigation.py) 和 [详情交互](../../tools/tests/cheat_panel/test_details.py) 测试确认检索、分页和点击结果。生产升级与实际游戏副本复测另行执行。
