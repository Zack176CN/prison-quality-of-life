/* Append only when a real backend is present. id = 57 + feature spec number.
 * SYSTEM(id, dispatch, scope, field count, English, Chinese)
 * OPTION(id, field, category, numeric type, once, English, Chinese)
 * Grouped controls share action IDs. Fields must be contiguous, starting at zero. */
SYSTEM(68, CheatEconomyRule, ExtRestorable, 5, "Waive staff costs", "免除员工工资")
OPTION(68, 0, 2, ExtSwitch, 0, "Waive all wages", "免除全部员工工资")
OPTION(68, 1, 2, ExtSwitch, 0, "Worker wages", "工人工资")
OPTION(68, 2, 2, ExtSwitch, 0, "Guard wages", "警卫工资")
OPTION(68, 3, 2, ExtSwitch, 0, "Administration wages", "行政人员工资")
OPTION(68, 4, 2, ExtSwitch, 0, "Other staff wages", "其他员工工资")
SYSTEM(69, CheatEconomyRule, ExtRestorable, 4, "Operating expenses", "免除运营费用")
OPTION(69, 0, 2, ExtSwitch, 0, "Waive food and staff meal costs", "免除食材和员工餐费用")
OPTION(69, 1, 2, ExtSwitch, 0, "Waive repair costs", "免除维修费用")
OPTION(69, 2, 2, ExtSwitch, 0, "Waive building supplies costs", "免除基础建材采购费")
OPTION(69, 3, 2, ExtSwitch, 0, "Waive seed and fertiliser costs", "免除种苗与肥料采购费")
SYSTEM(70, CheatEconomyRule, ExtRestorable, 1, "Waive corporation tax", "免除企业税")
OPTION(70, 0, 2, ExtSwitch, 0, "Waive corporation tax", "免除企业税")
SYSTEM(71, CheatEconomyRule, ExtRestorable, 4, "Bank loan", "银行贷款")
OPTION(71, 0, 3, ExtCash, CatalogOnce, "Set outstanding principal", "设置未偿还本金")
OPTION(71, 1, 3, ExtCash, 0, "Loan limit", "贷款额度上限")
OPTION(71, 2, 3, ExtPercent, 0, "Daily loan interest", "贷款日利率")
OPTION(71, 3, 3, ExtNoValue, CatalogOnce, "Clear outstanding loan", "清除贷款本金")
SYSTEM(75, CheatEconomyRule, ExtRestorable, 2, "Lock incident-free days", "锁定无事故天数")
OPTION(75, 0, 3, ExtDays, 0, "Lock incident-free days", "锁定无事故天数")
OPTION(75, 1, 3, ExtDays, CatalogOnce, "Set days and release lock", "设置无事故天数并解除锁定")

SYSTEM(90, CheatPeopleRule, ExtArea, 1, "Restore health", "立即恢复生命值")
OPTION(90, 0, 13, ExtPercent, CatalogOnce, "Restore health", "立即恢复生命值")
SYSTEM(91, CheatPeopleRule, ExtRestorable, 2, "Health every 5 game minutes", "每5分钟恢复生命")
OPTION(91, 0, 13, ExtPercent, 0, "Staff health per 5 game minutes", "员工每5分钟回血")
OPTION(91, 1, 13, ExtPercent, 0, "Inmate health per 5 game minutes", "囚犯每5分钟回血")
SYSTEM(97, CheatPeopleRule, ExtRestorable, 1, "Lock staff morale", "锁定员工士气")
OPTION(97, 0, 14, ExtPercent, 0, "Lock staff morale", "锁定员工士气")
SYSTEM(103, CheatPeopleRule, ExtArea|ExtRestorable, 4, "Prisoner cash", "囚犯个人资金")
OPTION(103, 0, 15, ExtCash, CatalogOnce, "Set prisoner cash", "设定囚犯个人资金")
OPTION(103, 1, 15, ExtCash, CatalogOnce, "Give prisoners cash", "增加囚犯个人资金")
OPTION(103, 2, 15, ExtCash, CatalogOnce, "Deduct prisoner cash", "减少囚犯个人资金")
OPTION(103, 3, 15, ExtCash, 0, "Lock prisoner cash", "锁定囚犯个人资金")
SYSTEM(104, CheatPeopleRule, ExtArea, 1, "Set prisoner age", "设置囚犯年龄")
OPTION(104, 0, 15, ExtYears, CatalogOnce, "Set prisoner age", "设置囚犯年龄")
SYSTEM(132, CheatPeopleRule, ExtRestorable, 3, "Block gang recruitment", "禁止帮派招募")
OPTION(132, 0, 16, ExtSwitch, 0, "Block Red recruitment", "禁止红帮招募")
OPTION(132, 1, 16, ExtSwitch, 0, "Block Blue recruitment", "禁止蓝帮招募")
OPTION(132, 2, 16, ExtSwitch, 0, "Block Green recruitment", "禁止绿帮招募")
SYSTEM(135, CheatPeopleRule, 0, 3, "Disband gang", "解散指定帮派")
OPTION(135, 0, 16, ExtNoValue, CatalogOnce, "Disband Red gang", "解散红帮")
OPTION(135, 1, 16, ExtNoValue, CatalogOnce, "Disband Blue gang", "解散蓝帮")
OPTION(135, 2, 16, ExtNoValue, CatalogOnce, "Disband Green gang", "解散绿帮")

SYSTEM(138, CheatPowerRule, ExtRestorable, 1, "Battery charge speed", "电池充电速度倍数")
OPTION(138, 0, 4, ExtRate, 0, "Battery charge speed", "电池充电速度倍数")
SYSTEM(139, CheatPowerRule, ExtRestorable, 1, "Battery discharge speed", "电池放电速度倍数")
OPTION(139, 0, 4, ExtRate, 0, "Battery discharge speed", "电池放电速度倍数")
SYSTEM(141, CheatPowerRule, ExtRestorable, 1, "Reduce power use", "电力消耗减免")
OPTION(141, 0, 4, ExtPercent, 0, "Reduce power use", "电力消耗减免")
SYSTEM(142, CheatPowerRule, ExtRestorable|ExtArea, 1, "Off-grid power", "选区设备独立供电")
OPTION(142, 0, 4, ExtSwitch, 0, "Off-grid power", "选区设备独立供电")
SYSTEM(143, CheatPowerRule, ExtRestorable, 1, "Energy export volume", "售电数量倍数")
OPTION(143, 0, 4, ExtRate, 0, "Energy export volume", "售电数量倍数")

SYSTEM(84, CheatEconomyRule, ExtRestorable, 1, "Cooking speed", "厨房烹饪速度倍数")
OPTION(84, 0, 8, ExtRate, 0, "Cooking speed", "厨房烹饪速度倍数")

SYSTEM(85, CheatEconomyRule, ExtRestorable, 1, "Kitchen batch size", "厨房熟食产量倍数")
OPTION(85, 0, 8, ExtRate, 0, "Kitchen batch size", "厨房熟食产量倍数")

SYSTEM(99, CheatEconomyRule, ExtRestorable, 5, "Staff job speed", "员工工单速度倍数")
OPTION(99, 0, 14, ExtRate, 0, "Cook work speed", "厨师")
OPTION(99, 1, 14, ExtRate, 0, "Janitor work speed", "清洁工")
OPTION(99, 2, 14, ExtRate, 0, "Gardener and farmer speed", "园丁与农民")
OPTION(99, 3, 14, ExtRate, 0, "Doctor and orderly speed", "医生与护理员")
OPTION(99, 4, 14, ExtRate, 0, "Worker job speed", "工人与维修")

SYSTEM(123, CheatEconomyRule, ExtRestorable, 5, "Prisoner job speed", "囚犯劳动效率倍数")
OPTION(123, 0, 11, ExtRate, 0, "Prisoner cleaning speed", "清洁劳动")
OPTION(123, 1, 11, ExtRate, 0, "Prisoner laundry speed", "洗衣劳动")
OPTION(123, 2, 11, ExtRate, 0, "Prisoner kitchen speed", "厨房劳动")
OPTION(123, 3, 11, ExtRate, 0, "Prisoner farming speed", "农业劳动")
OPTION(123, 4, 11, ExtRate, 0, "Prisoner workshop speed", "工坊劳动")

SYSTEM(125, CheatLogistics, ExtRestorable, 2, "Regrow after harvesting", "收获后免种再生")
OPTION(125, 0, 7, ExtSwitch, 0, "Garden crops regrow", "菜园收获后再生")
OPTION(125, 1, 7, ExtSwitch, 0, "Field crops regrow", "农田收获后再生")

SYSTEM(128, CheatLogistics, ExtRestorable, 5, "Machine range", "农机作业范围")
OPTION(128, 0, 7, ExtRate, 0, "Basic collector range", "初级收集器作业范围")
OPTION(128, 1, 7, ExtRate, 0, "Advanced collector range", "高级收集器作业范围")
OPTION(128, 2, 7, ExtRate, 0, "Sprinkler range", "喷洒装置作业范围")

OPTION(128, 3, 7, ExtRate, 0, "Auto scythe range", "自动镰刀作业范围")
OPTION(128, 4, 7, ExtRate, 0, "Rail harvester width", "轨道收割机作业宽度")
SYSTEM(129, CheatLogistics, ExtRestorable, 5, "No cooldown", "农机无冷却")
OPTION(129, 0, 7, ExtSwitch, 0, "Basic collector no cooldown", "初级收集器无冷却")
OPTION(129, 1, 7, ExtSwitch, 0, "Advanced collector no cooldown", "高级收集器无冷却")

OPTION(129, 2, 7, ExtSwitch, 0, "Auto scythe no cooldown", "自动镰刀无冷却")
OPTION(129, 3, 7, ExtSwitch, 0, "Rail harvester no cooldown", "轨道收割机无冷却")
OPTION(129, 4, 7, ExtSwitch, 0, "Sprinkler no cooldown", "喷洒装置无冷却")
SYSTEM(147, CheatEnvironment, ExtRestorable, 1, "Outdoor temperature", "锁定室外温度")
OPTION(147, 0, 21, ExtDegrees, 0, "Outdoor temperature", "锁定室外温度")

SYSTEM(148, CheatEnvironment, 0, 1, "Remaining weather time", "天气剩余时间")
OPTION(148, 0, 21, ExtMinutes, CatalogOnce, "Remaining weather time", "天气剩余时间")

SYSTEM(149, CheatEnvironment, ExtRestorable, 1, "Real minutes per day at 1x", "每游戏日现实分钟数")
OPTION(149, 0, 20, ExtMinutes, 0, "Real minutes per day at 1x", "每游戏日现实分钟数")

SYSTEM(150, CheatEnvironment, ExtRestorable, 1, "Simulation speed", "自定义模拟速度")
OPTION(150, 0, 20, ExtTempo, 0, "Simulation speed", "自定义模拟速度")

SYSTEM(144, CheatEnvironment, ExtRestorable, 1, "Daylight lighting", "永久白天光照")
OPTION(144, 0, 21, ExtSwitch, 0, "Daylight lighting", "永久白天光照")

SYSTEM(145, CheatEnvironment, ExtRestorable, 1, "Night lighting", "永久夜晚光照")
OPTION(145, 0, 21, ExtSwitch, 0, "Night lighting", "永久夜晚光照")

SYSTEM(72, CheatEconomyRule, ExtRestorable, 1, "No grant limit", "同时接取不限补助")
OPTION(72, 0, 3, ExtSwitch, 0, "No grant limit", "同时接取不限补助")

SYSTEM(73, CheatEconomyRule, 0, 2, "Complete accepted grant", "结算已接补助")
OPTION(73, 0, 3, ExtNoValue, CatalogOnce, "Complete accepted grant", "结算已接补助")
OPTION(73, 1, 3, ExtNoValue, CatalogOnce, "Settle selected grants", "批量结算补助")

SYSTEM(74, CheatEconomyRule, ExtRestorable, 1, "Prison valuation", "监狱估值与出售倍数")
OPTION(74, 0, 3, ExtRate, 0, "Prison valuation", "监狱估值与出售倍数")

SYSTEM(76, CheatEnvironment, ExtRestorable, 1, "Hot water supply", "无限热水")
OPTION(76, 0, 6, ExtSwitch, 0, "Hot water supply", "无限热水")

SYSTEM(77, CheatEnvironment, ExtRestorable, 1, "Pump pressure", "水泵水压倍数")
OPTION(77, 0, 5, ExtRate, 0, "Pump pressure", "水泵水压倍数")

SYSTEM(78, CheatEnvironment, ExtRestorable, 2, "Unlimited pipe distance", "冷热水管无限距离")
OPTION(78, 0, 5, ExtSwitch, 0, "Unlimited cold water distance", "冷水管无限距离")
OPTION(78, 1, 5, ExtSwitch, 0, "Unlimited hot water distance", "热水管无限距离")

SYSTEM(79, CheatEnvironment, ExtRestorable, 1, "Boiler output", "锅炉出水倍数")
OPTION(79, 0, 6, ExtRate, 0, "Boiler output", "锅炉出水倍数")

SYSTEM(81, CheatEnvironment, ExtRestorable, 2, "Prevent frozen pipes", "水管和阀门防冻")
OPTION(81, 0, 6, ExtSwitch, 0, "Protect pipes from frost", "管道防冻")
OPTION(81, 1, 6, ExtSwitch, 0, "Protect valves from frost", "阀门防冻")

SYSTEM(109, CheatPeopleRule, ExtArea, 2, "Punishment time left", "处罚剩余时间")
OPTION(109, 0, 15, ExtMinutes, CatalogOnce, "Lockdown time left", "囚禁剩余时间")
OPTION(109, 1, 15, ExtMinutes, CatalogOnce, "Solitary time left", "禁闭剩余时间")

SYSTEM(110, CheatPeopleRule, ExtArea|ExtRestorable, 1, "Reoffending chance", "指定再犯罪率")
OPTION(110, 0, 15, ExtPercent, 0, "Reoffending chance", "指定再犯罪率")

SYSTEM(136, CheatPeopleRule, ExtRestorable, 8, "Pass parole hearings", "假释听证必通过")
OPTION(136, 0, 18, ExtSwitch, 0, "Pass parole (all inmates)", "全体假释听证必通过")
OPTION(136, 1, 18, ExtSwitch, 0, "Minimum security", "轻刑犯假释必通过")
OPTION(136, 2, 18, ExtSwitch, 0, "Medium security", "普通犯假释必通过")
OPTION(136, 3, 18, ExtSwitch, 0, "Maximum security", "重刑犯假释必通过")
OPTION(136, 4, 18, ExtSwitch, 0, "Protective custody", "保护性拘禁假释必通过")
OPTION(136, 5, 18, ExtSwitch, 0, "Supermax", "超重刑犯假释必通过")
OPTION(136, 6, 18, ExtSwitch, 0, "Death row (if eligible)", "死刑犯符合假释时必通过")
OPTION(136, 7, 18, ExtSwitch, 0, "Insane (if eligible)", "精神病犯符合假释时必通过")

SYSTEM(113, CheatLogistics, ExtArea, 1, "Clean floors and loose waste", "清除地面污垢与散落垃圾")
OPTION(113, 0, 12, ExtNoValue, CatalogOnce, "Clean floors and loose waste", "清除地面污垢与散落垃圾")

SYSTEM(58, CheatConstruction, ExtRestorable, 1, "Build without ground supplies", "地面与墙体免材料")
OPTION(58, 0, 0, ExtSwitch, 0, "Build without ground supplies", "地面与墙体免材料")

SYSTEM(65, CheatLogistics, ExtArea, 4, "Terrain", "改造地表")
OPTION(65, 0, 1, ExtNoValue, CatalogOnce, "Mud terrain", "地形改为泥地")
OPTION(65, 1, 1, ExtNoValue, CatalogOnce, "Grass terrain", "地形改为草地")
OPTION(65, 2, 1, ExtNoValue, CatalogOnce, "Sand terrain", "地形改为沙地")
OPTION(65, 3, 1, ExtNoValue, CatalogOnce, "Shallow water", "地形改为浅水")

SYSTEM(66, CheatLogistics, ExtArea, 2, "Clear vegetation and deadwood", "清除植被与残木")
OPTION(66, 0, 1, ExtNoValue, CatalogOnce, "Clear trees and shrubs", "清除普通树木和灌木")
OPTION(66, 1, 1, ExtNoValue, CatalogOnce, "Clear selected vegetation", "分类清除树木、灌木、树桩和倒木")

SYSTEM(80, CheatEnvironment, ExtRestorable|ExtArea, 1, "Fix area temperature", "锁定区域温度")
OPTION(80, 0, 6, ExtDegrees, 0, "Fix area temperature", "锁定区域温度")

SYSTEM(114, CheatLogistics, ExtArea|ExtRestorable, 1, "Keep floors clean", "保持地面清洁")
OPTION(114, 0, 12, ExtSwitch, 0, "Keep floors clean", "保持地面清洁")

SYSTEM(119, CheatEconomyRule, ExtRestorable, 3, "Workshop speeds", "工坊加工速度")
OPTION(119, 0, 11, ExtRate, 0, "Saw speed", "锯床加工速度")
OPTION(119, 1, 11, ExtRate, 0, "Press speed", "冲压机加工速度")
OPTION(119, 2, 11, ExtRate, 0, "Carpentry speed", "木工台加工速度")

SYSTEM(120, CheatEconomyRule, ExtRestorable, 5, "Workshop output", "工坊产量倍数")
OPTION(120, 0, 11, ExtRate, 0, "Workshop output", "工坊产量倍数")
OPTION(120, 1, 11, ExtRate, 0, "Licence plate yield", "车牌产量")
OPTION(120, 2, 11, ExtRate, 0, "Board yield", "木板产量")
OPTION(120, 3, 11, ExtRate, 0, "Superior bed yield", "高级床产量")
OPTION(120, 4, 11, ExtRate, 0, "Plate blank yield", "车牌坯产量")

SYSTEM(151, CheatEnvironment, 0, 2, "End supported active events", "结束可安全收尾的事件")
OPTION(151, 0, 22, ExtNoValue, CatalogOnce, "End supported active events", "结束全部可收尾事件")
OPTION(151, 1, 22, ExtNoValue, CatalogOnce, "End one active event", "结束指定事件")

SYSTEM(93, CheatPeopleRule, ExtArea, 1, "Clear common illnesses", "治愈常见疾病")
OPTION(93, 0, 13, ExtNoValue, CatalogOnce, "Clear common illnesses", "治愈常见疾病")

SYSTEM(94, CheatPeopleRule, ExtRestorable, 6, "Resist common illnesses", "免疫常见疾病")
OPTION(94, 0, 13, ExtSwitch, 0, "Resist common illnesses", "免疫常见疾病")
OPTION(94, 1, 13, ExtSwitch, 0, "Virus", "普通病毒")
OPTION(94, 2, 13, ExtSwitch, 0, "Deadly virus", "致命病毒")
OPTION(94, 3, 13, ExtSwitch, 0, "Food poisoning", "食物中毒")
OPTION(94, 4, 13, ExtSwitch, 0, "Cold", "感冒")
OPTION(94, 5, 13, ExtSwitch, 0, "Flu", "流感")

SYSTEM(98, CheatPeopleRule, ExtRestorable, 1, "Prevent new staff strikes", "阻止员工发起新罢工")
OPTION(98, 0, 14, ExtSwitch, 0, "Prevent new staff strikes", "阻止员工发起新罢工")

SYSTEM(105, CheatPeopleRule, ExtArea|ExtRestorable, 2, "Prisoner suppression", "囚犯压制度")
OPTION(105, 0, 15, ExtPercent, CatalogOnce, "Set suppression once", "调整囚犯压制度")
OPTION(105, 1, 15, ExtPercent, 0, "Lock prisoner suppression", "锁定囚犯压制度")

SYSTEM(61, CheatEconomyRule, ExtRestorable, 1, "Room object requirements", "免除房间物品要求")
OPTION(61, 0, 0, ExtNoValue, 0, "Room object requirements", "免除房间物品要求")

SYSTEM(62, CheatEconomyRule, ExtRestorable, 2, "Placement restrictions", "解除室内外限制")
OPTION(62, 0, 0, ExtSwitch, 0, "Allow indoor items outdoors", "解除仅限室内")
OPTION(62, 1, 0, ExtSwitch, 0, "Allow outdoor items indoors", "解除仅限室外")

SYSTEM(86, CheatEnvironment, ExtRestorable, 2, "Keep cooked meals", "熟食不过期")
OPTION(86, 0, 8, ExtSwitch, 0, "Preserve cooked food in kitchens", "厨房熟食不过期")
OPTION(86, 1, 8, ExtSwitch, 0, "Preserve food on serving tables", "供餐桌熟食不过期")

SYSTEM(87, CheatEnvironment, ExtRestorable, 1, "Unlimited clean trays", "无限干净餐盘")
OPTION(87, 0, 8, ExtSwitch, 0, "Unlimited clean trays", "无限干净餐盘")

SYSTEM(126, CheatLogistics, ExtRestorable, 1, "Repeat fruit harvest", "果树无限结果")
OPTION(126, 0, 7, ExtSwitch, 0, "Repeat fruit harvest", "果树无限结果")

SYSTEM(140, CheatPowerRule, ExtRestorable, 1, "Waive generator upkeep", "免除发储电设备维护费")
OPTION(140, 0, 4, ExtSwitch, 0, "Waive generator upkeep", "免除发储电设备维护费")

SYSTEM(67, CheatLogistics, ExtArea|ExtRestorable, 1, "Block natural tree spread", "禁止普通树自然扩散")
OPTION(67, 0, 1, ExtSwitch, 0, "Block natural tree spread", "禁止普通树自然扩散")

SYSTEM(63, CheatEconomyRule, ExtArea|ExtRestorable, 1, "Cell quality grade", "指定牢房品质")
OPTION(63, 0, 0, ExtCount, 0, "Cell quality grade", "指定牢房品质")

SYSTEM(64, CheatEconomyRule, ExtRestorable, 1, "Free land purchase", "原版购买土地免费")
OPTION(64, 0, 1, ExtSwitch, 0, "Free land purchase", "原版购买土地免费")

SYSTEM(82, CheatEnvironment, ExtRestorable, 2, "Unlimited prepared meals", "无限成品餐")
OPTION(82, 0, 8, ExtSwitch, 0, "Prisoner meals", "囚犯成品餐")
OPTION(82, 1, 8, ExtSwitch, 0, "Staff meals", "员工成品餐")

SYSTEM(83, CheatEnvironment, ExtArea, 1, "Restock serving tables", "按政策补满供餐桌")
OPTION(83, 0, 8, ExtNoValue, CatalogOnce, "Restock serving tables", "按政策补满供餐桌")

SYSTEM(88, CheatEnvironment, ExtArea|ExtRestorable, 1, "Direct meal delivery", "厨房直送供餐桌")
OPTION(88, 0, 8, ExtSwitch, 0, "Direct meal delivery", "厨房直送供餐桌")

SYSTEM(89, CheatEnvironment, ExtRestorable, 1, "Hunger relief per meal", "进食恢复倍数")
OPTION(89, 0, 8, ExtRate, 0, "Hunger relief per meal", "进食恢复倍数")

SYSTEM(122, CheatEconomyRule, ExtRestorable, 1, "Room job limit", "劳动房间岗位上限")
OPTION(122, 0, 11, ExtCount, 0, "Room job limit", "劳动房间岗位上限")

SYSTEM(130, CheatLogistics, ExtRestorable, 5, "Independent farm utilities", "农机独立供能")
OPTION(130, 0, 7, ExtSwitch, 0, "Power basic collectors", "初级收集器独立供电")
OPTION(130, 1, 7, ExtSwitch, 0, "Water for sprinklers", "喷洒装置独立供水")
OPTION(130, 2, 7, ExtSwitch, 0, "Power advanced collectors", "高级收集器独立供电")
OPTION(130, 3, 7, ExtSwitch, 0, "Power auto scythes", "自动镰刀独立供电")
OPTION(130, 4, 7, ExtSwitch, 0, "Power rail harvesters", "轨道收割机独立供电")

SYSTEM(131, CheatLogistics, ExtArea|ExtRestorable, 1, "Store harvested produce", "农产品收获直接入库")
OPTION(131, 0, 7, ExtSwitch, 0, "Store harvested produce", "农产品收获直接入库")

SYSTEM(95, CheatPeopleRule, ExtArea, 3, "Treat addiction", "戒除成瘾")
OPTION(95, 0, 13, ExtNoValue, CatalogOnce, "Treat drug addiction", "戒除药物成瘾")
OPTION(95, 1, 13, ExtNoValue, CatalogOnce, "Treat alcohol addiction", "治疗酒精成瘾")
OPTION(95, 2, 13, ExtNoValue, CatalogOnce, "Treat selected addictions", "批量戒除成瘾")

SYSTEM(96, CheatPeopleRule, ExtArea|ExtRestorable, 4, "Prevent new addictions", "防止再次成瘾")
OPTION(96, 0, 13, ExtSwitch, 0, "Prevent drug addiction", "禁止新增药物成瘾")
OPTION(96, 1, 13, ExtSwitch, 0, "Prevent alcohol addiction", "禁止新增酒精成瘾")
OPTION(96, 2, 13, ExtSwitch, 0, "Block drug addiction by inmate", "指定囚犯防止药物成瘾")
OPTION(96, 3, 13, ExtSwitch, 0, "Block alcoholism by inmate", "指定囚犯防止酒精成瘾")

SYSTEM(112, CheatPeopleRule, ExtArea, 6, "Grant qualification", "授予工作资格")
OPTION(112, 0, 18, ExtNoValue, CatalogOnce, "Workshop induction", "授予工坊资格")
OPTION(112, 1, 18, ExtNoValue, CatalogOnce, "Kitchen safety", "授予厨房资格")
OPTION(112, 2, 18, ExtNoValue, CatalogOnce, "Carpentry", "授予木工资格")
OPTION(112, 3, 18, ExtNoValue, CatalogOnce, "General education", "授予通识教育资格")
OPTION(112, 4, 18, ExtNoValue, CatalogOnce, "Farm training", "授予农业资格")
OPTION(112, 5, 18, ExtNoValue, CatalogOnce, "Grant multiple qualifications", "批量授予工作资格")

SYSTEM(137, CheatPeopleRule, ExtRestorable, 2, "Learning speed", "课程理解速度倍数")
OPTION(137, 0, 18, ExtRate, 0, "Learning speed (default)", "默认课程理解速度")
OPTION(137, 1, 18, ExtRate, 0, "Learning speed by course", "指定课程理解速度")

SYSTEM(59, CheatConstruction, ExtRestorable, 3, "Remote work", "远程施工")
OPTION(59, 0, 0, ExtSwitch, 0, "Build walls and floors remotely", "远程建墙和铺地")
OPTION(59, 1, 0, ExtSwitch, 0, "Remote demolition and removal", "远程拆墙和拆卸")
OPTION(59, 2, 0, ExtSwitch, 0, "Remote installation", "远程安装设备")

SYSTEM(60, CheatConstruction, ExtRestorable, 1, "Wall and floor refund", "拆墙与铲除地板返款")
OPTION(60, 0, 0, ExtPercent, 0, "Wall and floor refund", "拆墙与铲除地板返款")

SYSTEM(115, CheatEnvironment, ExtRestorable, 2, "Laundry and ironing speed", "洗衣和熨烫速度倍数")
OPTION(115, 0, 12, ExtRate, 0, "Washing speed", "洗衣机速度")
OPTION(115, 1, 12, ExtRate, 0, "Ironing speed", "熨衣板速度")

SYSTEM(116, CheatEnvironment, ExtArea|ExtRestorable, 1, "Unlimited clean uniforms", "无限干净囚服")
OPTION(116, 0, 12, ExtSwitch, 0, "Unlimited clean uniforms", "无限干净囚服")

SYSTEM(117, CheatEnvironment, ExtRestorable, 1, "Remote uniform delivery", "囚服远程配送")
OPTION(117, 0, 12, ExtSwitch, 0, "Remote uniform delivery", "囚服远程配送")

SYSTEM(118, CheatEnvironment, ExtArea|ExtRestorable, 1, "Keep uniforms clean", "囚服不变脏")
OPTION(118, 0, 12, ExtSwitch, 0, "Keep uniforms clean", "囚服不变脏")

SYSTEM(121, CheatEconomyRule, ExtRestorable, 4, "Workshop without inputs", "工坊免原料")
OPTION(121, 0, 11, ExtSwitch, 0, "Saw blanks without metal", "锯床免金属制车牌坯")
OPTION(121, 1, 11, ExtSwitch, 0, "Saw boards without logs", "锯床免原木制木板")
OPTION(121, 2, 11, ExtSwitch, 0, "Press plates without blanks", "冲压机免车牌坯")
OPTION(121, 3, 11, ExtSwitch, 0, "Make beds without boards", "木工台免木板制高级床")

SYSTEM(124, CheatEconomyRule, ExtRestorable, 4, "Export workshop goods", "工坊自动出口")
OPTION(124, 0, 11, ExtSwitch, 0, "Export licence plates", "车牌自动出口")
OPTION(124, 1, 11, ExtSwitch, 0, "Export boards", "木板自动出口")
OPTION(124, 2, 11, ExtSwitch, 0, "Export superior beds", "高级床自动出口")
OPTION(124, 3, 11, ExtSwitch, 0, "Export plate blanks", "车牌坯自动出口")

SYSTEM(133, CheatLogistics, ExtRestorable, 8, "Gang territory", "帮派领地")
OPTION(133, 0, 16, ExtSwitch, 0, "Prevent new gang takeovers", "禁止新增帮派占领")
OPTION(133, 1, 16, ExtNoValue, CatalogOnce, "Clear existing gang control", "清除现有帮派占领")
OPTION(133, 2, 16, ExtSwitch, 0, "Block red gang takeovers", "禁止红帮占领")
OPTION(133, 3, 16, ExtSwitch, 0, "Block blue gang takeovers", "禁止蓝帮占领")
OPTION(133, 4, 16, ExtSwitch, 0, "Block green gang takeovers", "禁止绿帮占领")
OPTION(133, 5, 16, ExtNoValue, CatalogOnce, "Clear red gang control", "清除红帮现有占领")
OPTION(133, 6, 16, ExtNoValue, CatalogOnce, "Clear blue gang control", "清除蓝帮现有占领")
OPTION(133, 7, 16, ExtNoValue, CatalogOnce, "Clear green gang control", "清除绿帮现有占领")

SYSTEM(92, CheatPeopleRule, ExtRestorable, 1, "Doctor treatment speed", "医生治疗速度倍数")
OPTION(92, 0, 13, ExtRate, 0, "Doctor treatment speed", "医生治疗速度倍数")

SYSTEM(134, CheatLogistics, ExtRestorable, 3, "Gang influence", "帮派领地影响力")
OPTION(134, 0, 16, ExtPercent, 0, "Red territory and recruitment", "红帮领地与招募影响力")
OPTION(134, 1, 16, ExtPercent, 0, "Blue territory and recruitment", "蓝帮领地与招募影响力")
OPTION(134, 2, 16, ExtPercent, 0, "Green territory and recruitment", "绿帮领地与招募影响力")

SYSTEM(111, CheatPeopleRule, ExtArea|ExtRestorable, 6, "Prisoner grades", "囚犯评分")
OPTION(111, 0, 15, ExtPercent, 0, "Punishment grade", "惩罚评分")
OPTION(111, 1, 15, ExtPercent, 0, "Reform grade", "改造评分")
OPTION(111, 2, 15, ExtPercent, 0, "Health grade", "健康评分")
OPTION(111, 3, 15, ExtPercent, 0, "Security grade", "安保评分")
OPTION(111, 4, 15, ExtPercent, 0, "Work experience grade", "劳动经验评分")
OPTION(111, 5, 15, ExtPercent, 0, "Education bonus", "教育加分")

SYSTEM(106, CheatEnvironment, ExtArea|ExtRestorable, 2, "Prevent fighting", "阻止囚犯主动打架")
OPTION(106, 0, 15, ExtSwitch, 0, "No attacks on staff", "禁止主动攻击员工")
OPTION(106, 1, 15, ExtSwitch, 0, "No attacks on inmates", "禁止主动攻击囚犯")

SYSTEM(107, CheatEnvironment, ExtArea|ExtRestorable, 1, "Prevent vandalism", "禁止囚犯破坏设施")
OPTION(107, 0, 15, ExtSwitch, 0, "Prevent vandalism", "禁止囚犯破坏设施")

SYSTEM(108, CheatEnvironment, ExtArea|ExtRestorable, 2, "Prevent escape", "禁止囚犯越狱")
OPTION(108, 0, 15, ExtSwitch, 0, "Block surface escapes", "阻止地面越狱")
OPTION(108, 1, 15, ExtSwitch, 0, "Block tunnel escapes", "阻止地道越狱")

SYSTEM(146, CheatEnvironment, ExtRestorable, 1, "Fast-forward to day (20x)", "快进至经营日（20倍）")
OPTION(146, 0, 20, ExtDays, 0, "Fast-forward to day (20x)", "快进至经营日（20倍）")

SYSTEM(100, CheatEconomyRule, ExtRestorable, 5, "Fast job travel", "员工快速到岗")
OPTION(100, 0, 14, ExtSwitch, 0, "Worker travel", "工人快速到岗")
OPTION(100, 1, 14, ExtSwitch, 0, "Cook travel", "厨师快速到岗")
OPTION(100, 2, 14, ExtSwitch, 0, "Janitor travel", "清洁工快速到岗")
OPTION(100, 3, 14, ExtSwitch, 0, "Gardener travel", "园丁快速到岗")
OPTION(100, 4, 14, ExtSwitch, 0, "Farmer travel", "农民快速到岗")

SYSTEM(101, CheatEconomyRule, ExtRestorable, 1, "Combine store deliveries", "同类物资入库搬运倍数")
OPTION(101, 0, 14, ExtRate, 0, "Combine store deliveries", "同类物资入库搬运倍数")

SYSTEM(127, CheatLogistics, ExtRestorable, 2, "Grow without water", "缺水仍可生长")
OPTION(127, 0, 7, ExtSwitch, 0, "Garden crops without water", "菜园缺水仍可生长")
OPTION(127, 1, 7, ExtSwitch, 0, "Field crops without water", "农田缺水仍可生长")

SYSTEM(102, CheatEconomyRule, ExtRestorable, 1, "No resignations after strikes", "罢工后不辞职")
OPTION(102, 0, 14, ExtSwitch, 0, "No resignations after strikes", "罢工后不辞职")
