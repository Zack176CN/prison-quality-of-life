生活与质量更新 1.6.22   |   Prison Quality of Life 1.6.22
《监狱建筑师》Windows Steam x64 · 10630057
简体中文在前。按 Ctrl+F 搜索 “ENGLISH GUIDE” 可到英文部分。
For English, search for “ENGLISH GUIDE” and go to the next match.

图文教程从同目录 Guide/01.png 开始。图中的目录仅为示例。
Open Guide/01.png beside this file for the illustrated guide. The folder shown is an example.

下载与反馈 / Downloads and support
Steam Workshop    https://steamcommunity.com/sharedfiles/filedetails/?id=3843268843
GitHub 源码与说明 / Source and guides    https://github.com/Zack176CN/prison-quality-of-life
Issues            https://github.com/Zack176CN/prison-quality-of-life/issues


简体中文使用指南
=====================================================
订阅后还需手动应用。 备份监狱，等待下载完成并退出游戏。打开 Prison QoL.exe，核对目录后勾选功能，点「应用」。只想改善经营时，保留「作弊」关闭。「全选」会包含作弊。

1.6.22 安装状态与诊断

• 顶部区分尚未应用、需要升级、有待应用的改动和已验证。「复查当前目录」从磁盘重读，未应用的勾选会被丢弃。
• 点「状态与诊断」查看实际写入的功能和备份状态。点「打开管理器目录」找随包指南。导出的文本只保存在本机，不含账号、路径或存档。可先自行查看再决定是否分享。
• 本版沿用 1.6.21 游戏补丁。管理器版本表示打开的程序版本。已验证且选项不变时可以直接启动。若发现旧补丁，核对选项后重新应用。
• 验收示例：勾选「地图物件取样」，应用后从 Steam 启动，载入备份监狱，将鼠标移到椅子上按中键。若已修改快捷键，用自定义键。建造栏应定位同款椅子，右键取消。
• 遇到文件占用时请关闭游戏和其他管理器，等 Steam 完成更新再复查。切换补丁前完成相关施工并等加派车离开。退订前保存退出，点「恢复原文件」，复查应显示未启用。还原不会撤销已保存的游戏操作。

1.6.21 重构的游戏内作弊面板继续可用。现在可以从地图对象找相关操作，或按 F3 直接查找。23 个系统下有 60 个分区。312 个可搜索的功能名称归入 228 个入口，相关设置会在同一页打开。本文可用 Ctrl+F 按名称查找。
想马上试用时，先保存并退出游戏，打开 Prison QoL.exe，进入「作弊」并勾选「启用游戏内作弊工具」。点击「应用」，成功后从 Steam 启动并载入一份另存的监狱。点击地图下方的「作弊」，按 F3 查找「免费建造」，开启后再提交新的建造工单。

一、获取和安装
=====================================================
适用于 Windows 上的 Steam 64 位构建 10630057。支持原版、Tyr 1.5.0 默认修复，以及默认修复加 Tyr 员工死亡士气衰减。启动器或其他游戏版本不能代替受支持的 Prison Architect64.exe。
已有本指南和同目录的 Prison QoL.exe 时，直接从步骤 1 开始。
• Steam 创意工坊　打开文首的 Steam Workshop 页面，点击「订阅」。启动游戏一次，等待下载完成，保存并退出。按 Win+E，在文件资源管理器的地址栏粘贴下一行，按 Enter。
  %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
  若没有这个目录，可在上级 mods 文件夹搜索 Prison QoL.exe，并检查订阅及下载状态。只订阅或勾选模组不会把补丁写入游戏。
1. 请先另存一份监狱并完全退出游戏。双击 Prison QoL.exe。右上角可切换简体中文和 English。「安装说明」提供步骤，单项的「详情」说明使用条件。
2. 核对自动识别的目录与版本。有多个 Steam 库时，可在 Steam 库右键《监狱建筑师》→ 管理 → 浏览本地文件，再用管理器的「选择目录」指定含 Prison Architect64.exe 的文件夹。也可将文件夹或该文件拖入窗口。「自动检测」会重新寻找安装位置，「复查当前目录」只重读当前选择。
3. 勾选需要的功能。首次使用时，出货调度、调度台和均衡取货预选，容量采用首选方案。性能优化和作弊工具默认关闭。「全选」也会勾选兼容的性能选项和作弊入口，保留容量方案。仍需在游戏内选择具体作弊。
4. 点击「应用」。管理器校验版本并保留首次应用前的游戏程序。等到提示成功后关闭管理器，从 Steam 正常启动。以后只在升级、换选项或恢复原文件时重新运行管理器。

二、升级、兼容与恢复
=====================================================
• 保留游戏安装目录内的 Prison QoL Backup。升级时关闭游戏，打开新版程序，复查并按提示应用。Steam 验证文件或更新后也应复查。遇到未识别版本或其他程序改动时先暂停，检查路径、构建号和其他补丁。
• 要停用持续作弊，请在原监狱内解除相关规则并保存。要完全还原，先退出游戏，点击「恢复原文件」，再按需退订。此操作恢复首次应用前的原版或 Tyr 程序。已结算的交易、清除的物件、扩建的地图等需用之前另存的监狱回退。
• 切换 Tyr 士气功能时，若已经应用本补丁，请先恢复原文件。再用 Tyr 1.5.0 取消 Staff death morale penalty fades 并应用。重开 Prison QoL.exe，选择本补丁的士气衰减与其他需要的功能，重新应用。两个版本的士气衰减不能叠加。
• 安全软件出现告警时，暂停运行，保留检测名称、文件路径和日志。请勿关闭防护或恢复隔离文件。反馈问题时请提供补丁版本、游戏版本、所选功能和复现步骤，隐去私人路径及个人信息。

三、作弊面板操作
=====================================================
• 导航　双栏模式用顶部选择器切换系统。窗口足够宽时，大窗口图标切到系统、功能、设置三栏，小窗口图标切回。按住地图上的「作弊」入口拖动可以换位置。齿轮内可以重置位置，调整推荐、快捷金额、字号、背景色、文字色和选中色。颜色可输入六位 RGB 十六进制值，预览后应用。
• 查找　按 F3 搜索中文、英文、全拼或首字母，例如输入 shoudianjiage 或 sdjg 找「售电价格」。滚轮、上下方向键、Page Up、Page Down、Home、End 可移动列表。编辑框获得焦点时优先编辑。点地图对象后查看「推荐」，仍需自己选择目标。收藏仅保存入口，最近使用记录属于本次会话。
• 范围　点选、框选或选择全图，然后看选区和匹配数。Esc 可退出编辑、搜索或本次拾取，并保留上次选区。人员名单最多同时高亮前 32 人，以面板中的适用人数为准。目标变化时刷新，核对后再提交。
• 数值　只输入数字，单位显示在输入框外，按 Enter 结束编辑。普通倍数通常为 1–10 的整数。分栏金额或倍数各自独立。建造、拆除、安装先分别填数值，再勾选要提交的行。「全选」「清空」只改勾选。多项提交后查看每行结果，修正失败项再重试。
• 开关和保存　展开「已启用的作弊」查看正在运行的规则。「取消应用」解除所选范围或字段的持续效果。使用「保存监狱」后，支持保存的规则及其适用对象随该监狱恢复。个人外观和收藏跟随本机玩家。未提交的输入、临时选区和确认步骤不会随存档恢复。
• 一次性操作　扩地、清运、释放等先核对目标，再按面板提示确认。看回执确认实际处理量。解除规则或关闭面板无法撤回已发生的操作。面板底部的加减款快捷键直接记账，财政编辑页的金额预设只填入草稿。
• 需求　员工与囚犯分开选择。三列清单用左右箭头横移。满足默认执行一次，勾选「持续满足」后所有勾选项共用 1–720 游戏小时。冻结持续到解除。「取消所选」只解除所选人员中勾选的需求规则。
• 员工需求包括排尿、排便、食物、安全、娱乐、舒适、环境、休息和保暖。囚犯需求包括排尿、排便、睡眠、食物、安全、卫生、锻炼、家庭、娱乐、舒适、环境、保暖、隐私、自由、衣物、毒品、酒精、精神寄托、识字和奢侈品。

四、管理器选项和游戏内操作
=====================================================

【常用功能】
• 砍树后不留树桩　拆树照常产木，工人无需再清一次新树桩。
• 自动替换已安装的旧门　用新单格门、双格门点击旧门，或用墙点击、拖过旧门。施工完成后旧门打包回收。
• 建门和墙前自动清理树木　拖墙经过树木或树桩，畅通墙格先施工，受阻格清理后继续。门等整个占地清空。同类墙格重复规划不会重复收费。停用前先完成或取消这些工单。
• 地图物件取样　指向现有物件、门、墙、围栏或地板，按鼠标中键打开相应建造栏并定位。可改用 I、J、K、L、M、N、U、V、Y。重叠时优先选物件，保留研究及内容限制。
• 拼音搜索　在物品、房间、墙壁和门、地板或快速建造的搜索框输入汉字、无声调全拼或首字母。例如 guidian 或 gd 可找「跪垫」，ü 可写 v。
• 右键取消选中物品　地图上单击右键先处理原版工单取消，再清除建造预览和高亮。保留建造栏与筛选。右键拖动、物件移动和设施连线照常。
• 员工信息栏　顶部显示警卫以外员工的待命数和总数，悬停可按岗位查看需要休息、休息中和待命的人数。
• 帮派囚犯分类　解锁「部署」后选单个帮派或「所有帮派」，左键设置区块，右键清除帮派限制。自定义区块可同时要求安保等级和帮派身份。部分紧急命令、定时搜查和课程调度也可筛选帮派。牢房及供餐仍受原有分配条件限制。

【出货调度】
• 出货调度总开关　控制本组。旧版独立 12 格、16 格或 Outbound Logistics - Dispatch 的用户先另存监狱，关闭旧台自动调度及均衡取货，等队列清空、加派车离场，再拆除旧台并保存。停用旧模组，退出后应用新版，不再使用旧调度脚本。
• 出货调度台　在「物件」搜索出货调度台。费用 200，占一格，室内外和区域外均可建。点已建台召唤一辆或两辆，最多排队 5 辆。最少间隔 5 游戏分钟。「货车上限」设 1–5，已进场的供给车也计入。
• 自动调度　可关闭或每 15、30、60 游戏分钟检查一次。门槛可选 4、8、16 堆，默认 8。满足条件时尝试加派一辆。看设备下方积压和最近调度，排查入口堵塞、上限、间隔或停靠点服务范围。
• 均衡取货　在管理器和台内都打开。垃圾和出口货物同时积压时，加派车轮流专收一类。同一监狱各台共用设置。偏好随监狱保存，重载后未发出的手动请求需重下。
• 供给货车容量（首选／备选）　首选方案在台内切换 8、12、16 格，只影响新加派车辆。备选方案在管理器固定所有供给车为 8、12、16 格，车身仍为原长，画面只展示前 8 格，悬停可查总量。切换前停派，等队列清空、车辆离场并保存。停用调度台前还要拆除台并保存。

【作物管理】
• 作物管理总开关　开启后选择子项。关闭总开关会停用九个子项并保留选择。农业设置在「报告 → 政策 → 农业政策」。先划种植区，在区内建小屋，给喷洒装置接通供水。
• 损坏后自动补种　开启「不间断种植」。农田、菜园、花园、果园的待补种记录随存档保存。地块没有旧品种记录时先手动种一次。主动清除、改划或改种可结束原记录。
• 搜查不破坏植物　分别选择农田作物、菜园作物、花卉和果树。搜查和没收仍照常进行。
• 喷洒装置自动施肥　在「不间断施肥」选堆肥或优质肥料。每成功一格消耗所属区域小屋一袋对应肥料。设备跨区时逐区取料。缺料的区域仍可浇水。
• 调整小屋肥料和种子容量　每项可填 1–5,000。默认每种肥料 2,000 袋、每种果树种子 200 粒、每种农作物或花卉种子 500 粒。六个箱位共用，各品种容量分别计算。降低上限后已有物资仍可用。
• 肥料自动补货　标尺最左侧关闭。每单每屋 100–2,000 袋，步长 10。检查间隔可选 30 游戏分钟、1、2、4、8、12 游戏小时或 1、2、3、5、7 游戏日，默认 2 小时。采购「不间断施肥」指定的品种。
• 自动装置频率　保留原版周期，或改为 30 游戏分钟、1–24 游戏小时。采购检查有自己的频率。
• 喷洒播种与自动购种　同时启用自动补种和不间断种植。每种每屋每单 1–100 粒，最左侧关闭，间隔 30 游戏分钟或 1–24 游戏小时。品种由同区植株、补种记录和工单决定。自动镰刀或收割机清场后补喷，每格取同区一粒种子。启用自动施肥且有料时也会施肥。
• 农业自动化优先　可按时完成的设备优先。缺水、无库存或覆盖不到时员工补位。已派人、已执行和手动提高优先级的工单继续原流程。
• 扩充自动收集器箱位　初级和高级统一设为 2×、3× 或 4×，对应 10、15 或 20 个箱位，每箱容量不变。降低倍数前先清空。
自动采购直接入库，按实际入库量扣款。采购数量取决于剩余容量、箱位和资金。例如每单 2,000，已有 300，上限 2,000，本次最多补 1,700。人工备用量可设 0–100，默认每种肥料 100 袋、每种种子 10 粒。单间小屋可选跟随政策或 0、10、25、50、100。每个人工工单只领一份，已领和待退回物资仍计入库存。

【性能优化与补丁修复】
以下三项性能优化默认关闭。建议根据实际卡顿场景逐项试用。
• 逻辑桥信号传播优化　减少大型电路传播时的重复查找。
• 自动保存文本写入优化　合并格式空格的写入，保留原自动保存间隔。
• 改造课程讲师查找优化　排课时提早排除不相干物件。
• 修复批量复制建造后持续掉帧　默认开启，及时释放施工标记的临时绘图缓冲。
• 修复改造计划进度保存　保留三振出局计划和鲜花疗法的进度，课程照常安排。
• 员工死亡士气惩罚逐渐消退　每 1,440 游戏分钟减轻 1 点，并保留原版事故统计。Tyr 同类功能已启用时本项不可选。

【作弊 → 启用游戏内作弊工具】
开启后从地图下方的「作弊」访问以下目录。只想调整某一项时直接搜索该项名称。

五、作弊面板完整功能索引
=====================================================
下面按面板顺序列出系统、分区和功能原名。搜索同组名称可打开共享的设置页。

01  建造
-----------------------------------------------------

【施工与修复】
  选区施工立即完工  •  建造速度倍数  •  拆除速度倍数  •  安装速度倍数  •  一键修复设施
  远程建墙和铺地  •  远程拆墙和拆卸  •  远程安装设备
选中已有的合法工单使其完工，或修复范围内的损坏设施。三项速度各自填写。远程施工省去到场步骤，安装仍需可用设备。

【造价和耗材】
  免费建造  •  地面与墙体免材料  •  拆墙与铲除地板返款
免费建造免除新工单的建造费。墙体和地板可单独免耗材。返款按可计价的墙和地板设置 0–100%，不含管线或回收物件。清空室内后自动铺混凝土的工单无法单独计价。

【房间条件】
  无房间面积限制  •  免除房间物品要求  •  解除仅限室内  •  解除仅限室外  •  指定牢房品质
可放宽最小面积、指定房间类型的必需物品或室内外要求。选取牢房后指定品质，仍受评分上限约束。

【设施保护】
  墙壁免伤  •  门免伤  •  家具免伤  •  设备免伤
勾选获得保护的类别。已损坏的设施请另用「一键修复设施」。

02  地图
-----------------------------------------------------

【地图边界】
  地图拓展  •  全图可见  •  原版购买土地免费
选上、下、左或右，确认后向该方向增购一块地。也可单独免除原版购地费用或解除视野遮挡。

【改变地表】
  地形改为泥地  •  地形改为草地  •  地形改为沙地  •  地形改为浅水
先框选，后选目标地表并核对可转换数量。浅水可能改变通行路线。

【植被清理】
  清除普通树木和灌木  •  分类清除树木、灌木、树桩和倒木  •  禁止普通树自然扩散
清除普通树木与灌木，或分选树木、灌木、树桩、倒木。禁止扩散只限制普通树的自然繁殖，仍可手动种植。

03  财政
-----------------------------------------------------

【监狱余额】
  增加余额  •  减少余额  •  设定余额  •  锁定当前余额  •  余额保底
加减款可填金额或选 1 万、2 万、5 万、10 万。直接设定只执行一次。锁定当前值与余额保底二选一，保底仍允许收入增长。

【收入】
  每日补助倍数  •  接收囚犯收入倍数  •  货物出口收入倍数  •  售电价格倍数
四栏独立调整后续收入。售电价格作用于单价，售电数量在电力系统设置。

【支出】
  免除全部员工工资  •  工人工资  •  警卫工资  •  行政人员工资  •  其他员工工资
  免除食材和员工餐费用  •  免除维修费用  •  免除基础建材采购费  •  免除种苗与肥料采购费
  免除企业税
按全部或工资账目类别免薪，不修改个人薪资。食材与员工餐、维修、基础建材、种苗与肥料、企业税可单独免支出。退款照常。

04  经营
-----------------------------------------------------

【银行贷款】
  设置未偿还本金  •  贷款额度上限  •  贷款日利率  •  清除贷款本金
改写或清零当前欠款。借款上限与每日利率分别作用于贷款额度和后续计息。

【事故与估值】
  锁定无事故天数  •  设置无事故天数并解除锁定  •  监狱估值与出售倍数
锁定无事故天数，或改写一次后恢复计时。估值倍数影响监狱估值和出售所得。

【政府补助】
  同时接取不限补助  •  结算已接补助  •  批量结算补助
放宽同时接取数量。单选或多选已接取补助，核对待结算项再确认。入账以回执为准。

05  电力
-----------------------------------------------------

【供电范围】
  用电需求倍数  •  忽略电网过载  •  连通供电网络  •  无限供电  •  电力消耗减免
  选区设备独立供电
可免除全图供电连接要求或仅让选区设备独立供电。过载保护和电网连通分别设置。需求倍数与消耗减免分别调整负载和减免比例。

【变压器】
  变压器传输上限  •  变压器输出倍数  •  变压器保底供电  •  零输入时维持输出  •  无线输电
选中设备核对输入、输出及上限。原上限 5,000 kW，可自定或不限。输出倍数、最低供电和零输入维持分开设置。无线输电指定发送端、接收端和输送量，避免回路。

【发电和电容】
  普通发电机发电倍数  •  太阳能发电倍数  •  风力发电倍数  •  风光混合发电倍数
  备用发电机发电倍数  •  太阳能恒满功率  •  风力恒满功率  •  电容器倍数
五种电源分别调发电量。太阳能、风力可维持满功率。电容器倍数用于普通和大型电容器。

【电池】
  电池容量倍数  •  一次设置电池电量  •  锁定电池电量  •  电池最低电量  •  电池充电速度倍数
  电池放电速度倍数
分别调整容量和充放电速度。电量可按百分比设置一次、持续锁定或只保底。

【售电和维护】
  售电数量倍数  •  免除发储电设备维护费
调整实际售出电量。仅豁免实际产生的发电、储电设备维护费。常见原版设备没有这笔日费，使用需付维护费的自定义设备时才看得到节省。

06  供水
-----------------------------------------------------

【管网】
  无限供水  •  水泵水压倍数  •  冷水管无限距离  •  热水管无限距离
无限供水免连接要求。也可单调水压或放开冷热管线的距离限制。正常管网仍要处理冻结、损坏或关闭的阀门。

07  供暖
-----------------------------------------------------

【热水网络】
  无限热水  •  锅炉出水倍数  •  管道防冻  •  阀门防冻
热水供应和锅炉出水量分开调整。可只防管道结冰或只保护阀门。

【区域温度】
  锁定区域温度
点选或框选并设 0–50°C，重叠处以后应用的规则为准。读数取点位或范围中心并标注采样时间，不代表整个区域平均值。

08  农业
-----------------------------------------------------

【小屋库存】
  补充小屋种子  •  补充小屋堆肥  •  补充小屋优质肥料
选一种种子或肥料，输入每间小屋要补的数量。翻页查看各屋位置、现存量、余量和本次能补多少。申请作用于全部选中小屋，实际补量受该品种上限和箱位限制。

【运行农机】
  立即运行喷洒装置  •  立即运行自动镰刀  •  立即运行自动收割装置  •  立即运行自动收集器
选择装置或范围，启动一轮作业。启动数量只表示已开始。解除暂停后检查供能、供水、原料、收集空间和路径。

【农机规则】
  初级收集器作业范围  •  高级收集器作业范围  •  喷洒装置作业范围  •  自动镰刀作业范围
  轨道收割机作业宽度  •  初级收集器无冷却  •  高级收集器无冷却  •  自动镰刀无冷却
  轨道收割机无冷却  •  喷洒装置无冷却  •  初级收集器独立供电  •  喷洒装置独立供水
  高级收集器独立供电  •  自动镰刀独立供电  •  轨道收割机独立供电
按设备调整范围、冷却和独立供能或供水。轨道收割机加宽作业带，仍沿原轨道行驶。取消冷却后设备仍要有可执行的工作。

【生长与收获】
  作物立即成熟  •  关闭植物枯萎  •  农作物生长倍数  •  果树生长倍数  •  普通树木生长倍数
  农田产量倍数  •  菜园产量倍数  •  果园产量倍数  •  保持肥料效果  •  菜园收获后再生
  农田收获后再生  •  果树无限结果  •  农产品收获直接入库  •  菜园缺水仍可生长
  农田缺水仍可生长
可立即催熟、持续防枯萎或保持指定肥效。生长与产量各分三栏。农田和菜园可收后再生或缺水生长，季节和枯萎规则仍适用。四种多年生果树收获后可提前进入下一轮结果。直接入库会优先查找附近可用库位。

09  餐饮
-----------------------------------------------------

【厨房备餐】
  厨房烹饪速度倍数  •  厨房熟食产量倍数  •  厨房熟食不过期  •  供餐桌熟食不过期
  无限干净餐盘  •  囚犯成品餐  •  员工成品餐
分别提高烹饪速度和熟食产量。厨房和供餐桌可分别保鲜。可反复使用干净餐盘及已有的囚犯餐或员工餐。空桌请先备餐。

【供餐与进食】
  按政策补满供餐桌  •  厨房直送供餐桌  •  进食恢复倍数
按当前膳食政策补餐，或从已分配的厨房直送。进食恢复倍数改变每口缓解的饥饿量。

10  物流
-----------------------------------------------------

【投放物品】
  获取指定物品
搜索物品，选种类、数量和运载区，核对箱数后投放。一次最多 512 箱。

【区域清运】
  清运垃圾区  •  清运出货区
选垃圾区或出货区，清运尚未被领走的货物。出货按规则结算，余额锁定可能影响实际到账。

11  物资
-----------------------------------------------------

【无限使用】
  种子无限使用  •  堆肥无限使用  •  优质肥料无限使用  •  食材无限使用  •  建材无限使用
分别勾选可重复使用的物资。先备好相应物资，空库存不会凭空补齐。

12  生产
-----------------------------------------------------

【岗位和劳动】
  清洁劳动  •  洗衣劳动  •  厨房劳动  •  农业劳动  •  工坊劳动  •  劳动房间岗位上限
按五种劳动类型调整囚犯工作效率。劳动房间岗位上限可填 1–100，调低不会立即撤走已上岗人员。

【工坊】
  锯床加工速度  •  冲压机加工速度  •  木工台加工速度  •  工坊产量倍数  •  车牌产量
  木板产量  •  高级床产量  •  车牌坯产量  •  锯床免金属制车牌坯  •  锯床免原木制木板
  冲压机免车牌坯  •  木工台免木板制高级床  •  车牌自动出口  •  木板自动出口
  高级床自动出口  •  车牌坯自动出口
三种机器分别调速。可用统一产量倍数或按四种产品单设。按工序免原料。两种锯床配方同时免料时轮流生产。自动出口仅处理新产出。

13  卫生
-----------------------------------------------------

【环境清洁】
  清除地面污垢与散落垃圾  •  保持地面清洁
一次清除污垢、散落的闲置垃圾和鼠粪，或持续保持地面清洁。垃圾区内货物请到物流清运。

【洗衣与配送】
  洗衣机速度  •  熨衣板速度  •  无限干净囚服  •  囚服远程配送  •  囚服不变脏
分别调洗衣与熨烫速度。无限囚服需已有干净库存。远程配送将干净囚服送到合适的床位。保持干净影响衣物需求。

14  医疗
-----------------------------------------------------

【救治与保护】
  指定人员免伤与无敌  •  立即恢复生命值  •  员工每5分钟回血  •  囚犯每5分钟回血
  医生治疗速度倍数
选择在世人员恢复生命，或按员工和囚犯每 5 游戏分钟回复。医生可加快治疗。指定个人可免伤或保命。后者仍会受伤倒地。解除个人设置后跟随群体规则。

【疾病】
  治愈常见疾病  •  免疫常见疾病  •  普通病毒  •  致命病毒  •  食物中毒  •  感冒
  流感
按病种勾选。治愈清除已有疾病，免疫阻止新感染。伤势须另行治疗。

【成瘾】
  戒除药物成瘾  •  治疗酒精成瘾  •  批量戒除成瘾  •  禁止新增药物成瘾  •  禁止新增酒精成瘾
  指定囚犯防止药物成瘾  •  指定囚犯防止酒精成瘾
选人清除现有药物或酒精成瘾。新增成瘾可按全体或指定囚犯禁止。解除个人设置后仍受全体规则约束。

15  员工
-----------------------------------------------------

【招聘与需求】
  生成员工  •  满足员工需求  •  冻结员工需求  •  员工免伤与无敌
按岗位和人数免费生成员工。满足会清除所选需求，冻结会停在当前值。群体保护适用于员工。

【移动和派工】
  工人移动速度  •  农民移动速度  •  警卫移动速度  •  厨师  •  清洁工  •  园丁与农民
  医生与护理员  •  工人与维修  •  工人快速到岗  •  厨师快速到岗  •  清洁工快速到岗
  园丁快速到岗  •  农民快速到岗  •  同类物资入库搬运倍数
分别调整走路和执行工作所用的时间。快速到岗要求已有有效且可到达的工单。搬运倍数只合并同格、同种且未被预留的物资。

【士气与罢工】
  锁定员工士气  •  阻止员工发起新罢工  •  罢工后不辞职
先看当前士气，再设锁定百分比。阻止新罢工不会结束现有罢工。可阻止工资罢工失败引起的辞职，仍可主动解雇。

16  囚犯
-----------------------------------------------------

【接收与生活】
  立即接收囚犯  •  满足囚犯需求  •  冻结囚犯需求  •  囚犯免伤与无敌  •  囚犯移动速度
按安保类别和人数接收。需求可立即满足、持续满足或冻结。保护及移动速度可对囚犯单独设置。

【身份与刑期】
  总刑期  •  已服刑期  •  安保等级  •  编辑囚犯特质  •  正常释放囚犯  •  设置囚犯年龄
选人后可同时改总刑期、已服刑期和安保。核对剩余刑期，多人值不同时只改需要的字段。可增删特质、改年龄至 18–120 岁。释放需确认并走原版流程。

【个人资金】
  设定囚犯个人资金  •  增加囚犯个人资金  •  减少囚犯个人资金  •  锁定囚犯个人资金
此处修改囚犯自己的钱。设定、增加、减少或锁定。提交前看预计净变化，完成后核对实际差额，锁定或无效目标可能跳过。

【纪律与压制】
  囚禁剩余时间  •  禁闭剩余时间  •  调整囚犯压制度  •  锁定囚犯压制度
囚禁、禁闭可改剩余 0–1,440 小时，填 0 结束。压制度可单次设定或锁定，不能保证所有行为都顺从。

【评分与风险】
  指定再犯罪率  •  惩罚评分  •  改造评分  •  健康评分  •  安保评分  •  劳动经验评分
  教育加分
再犯罪率和假释结果分开控制。五项评分可分设。教育加分计入改造分，上限 100，直接指定改造评分时优先采用指定值。

【行为限制】
  禁止主动攻击员工  •  禁止主动攻击囚犯  •  禁止囚犯破坏设施  •  阻止地面越狱
  阻止地道越狱
分别阻止主动攻击、破坏设施、地面越狱或地道越狱。阻止主动攻击不终止已发生的打斗，也不关闭自卫。

17  帮派
-----------------------------------------------------

【成员与招募】
  编辑帮派与职级  •  禁止红帮招募  •  禁止蓝帮招募  •  禁止绿帮招募
  红帮领地与招募影响力  •  蓝帮领地与招募影响力  •  绿帮领地与招募影响力
修改成员归属和职级。分帮派停止招募或把影响力调整至 0–200%。明确禁令优先。

【领地】
  禁止新增帮派占领  •  清除现有帮派占领  •  禁止红帮占领  •  禁止蓝帮占领  •  禁止绿帮占领
  清除红帮现有占领  •  清除蓝帮现有占领  •  清除绿帮现有占领
禁止新占领和清除现有占领分开操作。选择帮派并翻页核对已占房间和数量，清除前再次确认。

【解散帮派】
  解散红帮  •  解散蓝帮  •  解散绿帮
选择帮派并确认，使其在世成员退出。先另存监狱，操作后不能用取消应用还原。

18  研发
-----------------------------------------------------

【研发队列】
  立即完成研发  •  解锁所有研发  •  解锁并完成所有研发
完成队列只处理符合条件的排队项目。解锁解除前置限制。解锁并完成会直接完成全部研发。翻页核对待办和阻塞数量，确认前另存。

19  改造
-----------------------------------------------------

【课程与学习】
  按正常规则立即结算  •  让在场学员立即通过  •  指定课程必通过  •  默认课程理解速度
  指定课程理解速度
搜索并勾选课程，核对到场人数。按原规则结算或让到场者一次通过。课程必过持续作用于后续结算。理解速度可设默认值和单课值，仍需正常上课。结业所需场次还受出勤、课程周期和考核影响，未证实会按倍数缩短。

【假释】
  全体假释听证必通过  •  轻刑犯假释必通过  •  普通犯假释必通过  •  重刑犯假释必通过
  保护性拘禁假释必通过  •  超重刑犯假释必通过  •  死刑犯符合假释时必通过
  精神病犯符合假释时必通过
勾选全体或指定安保类别。只有实际进入假释听证的合资格囚犯才受影响，不会自动安排听证。

【授予资格】
  授予工坊资格  •  授予厨房资格  •  授予木工资格  •  授予通识教育资格  •  授予农业资格
  批量授予工作资格
选择囚犯与资格，核对已有和待授予人数。只补缺少的资格，不新增虚构的上课记录。

20  安保
-----------------------------------------------------

【违禁品】
  高亮违禁品  •  封锁违禁品房间取得  •  封锁违禁品探访带入  •  封锁违禁品外部投掷
  搜查必发现违禁品
高亮仅用于定位。可分别禁用房间、探访和投掷来源。必发现只改变警卫实际搜查时的结果。

【门禁与秩序】
  批量控制门禁  •  锁定监狱危险度  •  禁止挖掘及延伸地道
门锁打开或关闭会持续生效，打开或关闭只执行一次。危险度可锁定 0–100。禁止挖掘阻止新建和延长，已有地道保留。

21  时间
-----------------------------------------------------

【时钟与快进】
  跳到指定时刻  •  快进至经营日（20倍）
输入时分或选下次用餐、睡眠、自由活动。快进至经营日按 20 倍模拟到未来日期，不能倒退，期间照常产生开销和事件。

【速率】
  每游戏日现实分钟数  •  自定义模拟速度
一项修改 1 倍速下每天对应的现实分钟数，另一项改变模拟倍率，可选 0.25 倍或 0.5 倍等。暂停仍然有效。

22  天气
-----------------------------------------------------

【天气与温度】
  指定天气  •  锁定当前天气  •  锁定室外温度  •  天气剩余时间
可切换天气或保持当前天气，室外温度单独锁定。剩余时间可填 0–1,440 分钟。0 表示下次模拟更新时处理转换，后续预报会相应变化。

【光照】
  永久白天光照  •  永久夜晚光照
持续使用白天或夜晚光照，游戏时钟和作息照常推进。

23  事件
-----------------------------------------------------

【发生与收尾】
  暂停随机事件  •  手动触发事件  •  结束全部可收尾事件  •  结束指定事件
暂停只阻止新的随机事件。可手动触发符合条件的事件，或结束指定和全部可收尾事件。剧情事件可能不适用。多事件共享的效果会持续至最后一个结束。


ENGLISH GUIDE
=====================================================
Subscribing alone does not activate patches. Back up your prison, finish downloading and quit the game. Open Prison QoL.exe, check the folder, select features and click Apply. Cheats are optional and off by default. Select all includes cheats.

1.6.22 installation status and diagnostics

• The header distinguishes clean, outdated, pending and verified installations. Recheck current folder reads the game from disk and discards unsaved selections.
• Open Status & report to see installed features and backup status. Manager folder opens the directory containing this guide. Save report writes a local text file without paths, accounts or saves. Review it before sharing.
• This version uses the same game patches as 1.6.21. The number identifies the manager you opened. Launch directly if verified and unchanged. When prompted to upgrade, review the detected options and apply again.
• Try Map object picker. Apply it and launch through Steam. Load a spare prison, hover over an installed chair and press the middle mouse button or your custom key. The build menu should select that chair. Right-click to cancel.
• File in use? Close the game and other managers, wait for Steam updates and recheck. Finish affected jobs and let extra trucks leave before disabling their patches. Before unsubscribing, save, quit and use Restore original. Recheck for no active patches. Changes already saved in your prison remain.

The redesigned 1.6.21 Cheats panel remains available. Click a map object to find related commands, or press F3 to search. There are 23 systems and 60 sections. The 312 searchable names lead to 228 entries because related settings share a page. Use Ctrl+F to find any of them in this guide.
To try it now, save and quit the game. Open Prison QoL.exe, go to Cheats, select Enable in-game cheat tools and click Apply. Once confirmed, start the game through Steam and load a copy of a prison. Click Cheats at the bottom of the map, press F3, search for Free construction and enable it before placing a new order.

1. Download and install
=====================================================
Use the 64-bit Steam build 10630057 on Windows. Supported installations include the stock game, Tyr 1.5.0 with its default fixes, and those fixes with Tyr’s staff-death morale tweak. Select the supported Prison Architect64.exe installation, not the launcher.
If you already see Prison QoL.exe beside this guide, start at step 1.
• Steam Workshop    Subscribe using the Workshop link above. Launch the game once, let the download finish, then save and quit. Press Win+E, paste the next line in the File Explorer address bar and press Enter.
  %LOCALAPPDATA%\Introversion\Prison Architect\mods\-451698453\data\prisonqol
  If the folder is missing, search the parent mods folder for Prison QoL.exe and check your subscription and download status. Subscribing or selecting an entry in Mods alone does not apply the patch.
1. Save a separate copy of your prison and exit the game completely. Double-click Prison QoL.exe. Switch between English and Simplified Chinese at the top right. Open Setup guide for the steps or Details for an option’s requirements.
2. Check the detected path and version. With multiple Steam libraries, right-click Prison Architect in the Steam Library → Manage → Browse local files. Use Choose folder to select the folder containing Prison Architect64.exe, or drag that folder or file into the manager. Auto-detect searches again. Recheck reads the current folder only.
3. Choose your features. On first use, Dispatch, its console and Balanced pickups are selected with Preferred capacity. Performance options and Cheats start off. Select all includes compatible performance options and the Cheats panel while keeping the capacity mode. You still choose individual cheats in the game.
4. Click Apply. The manager checks the version and keeps the executable from before the first application. Wait for confirmation, close the manager and launch through Steam. Reopen the manager when updating, changing options or restoring the original file.

2. Updates, compatibility and recovery
=====================================================
• Keep Prison QoL Backup in the game folder. To upgrade, close the game, open the new manager, recheck and apply when prompted. Recheck after a Steam update or file verification. If the build or an external change is unrecognized, stop and check the path, build number and other patches.
• To stop ongoing cheats, clear the relevant rules in that prison and save. For a full uninstall, quit the game, click Restore original file and then unsubscribe if desired. This restores the original stock or Tyr executable. To undo transactions, removals or land changes that already happened, load your earlier prison copy.
• To switch morale fixes, first restore the original file if QoL is installed. In Tyr 1.5.0 uncheck Staff death morale penalty fades and apply. Reopen Prison QoL.exe, select the QoL morale option and your other features, then apply again. Only one morale fix can be active.
• If security software raises an alert, stop and keep the detection name, path and log. Leave protection on and quarantined files in quarantine. For support, include the patch version, game build, enabled features and steps to reproduce. Redact private paths and personal information.

3. Using the Cheats panel
=====================================================
• Navigation    The top selector changes systems in compact mode. On a wide enough screen, use the large window icon for System, Command and Settings columns and the small icon to return. Drag the map launcher to move it. In Settings, reset its position and adjust suggestions, instant amounts, font size, background, text and selection colors. Enter six hexadecimal RGB digits per color, preview and apply.
• Find a command    Press F3 and enter a name in English, Chinese, Pinyin or initials. Try shoudianjiage or sdjg for the electricity sale price. Navigate with the wheel, arrows, Page Up, Page Down, Home and End. Text fields take priority while editing. Click an object, then check For you. Select the actual target separately. Favorites store shortcuts. Recent commands cover this session.
• Scope    Pick a target, drag an area or choose the whole map, then check the selection and match count. Esc exits editing or search, or abandons a new pick while keeping the previous selection. The map highlights up to 32 people at once. Use the eligible count in the panel for the full selection. If targets change, refresh and review before submitting.
• Values    Enter numbers only. Units appear outside the box. Press Enter to finish editing. Most multipliers take whole numbers from 1 to 10. Amounts and rates have separate fields. For building, removal and installation, set each rate and check the rows to submit. Select all and Clear change checks only. Review the results and retry any failed changes.
• Rules and saves    Expand Enabled cheats to see active rules. Cancel application clears a continuing rule for the chosen scope or fields. Use Save Prison to retain supported rules and their targets in that prison. Appearance and favorites belong to your local profile. Unsubmitted edits, temporary selections and pending confirmations do not reload.
• One-time actions    Check targets before extending land, clearing goods or releasing a prisoner. Confirm when prompted and read the result. Closing the panel or clearing a rule cannot undo a completed action. The panel’s quick cash buttons post immediately. Amount presets in the Finance editor fill the draft only.
• Needs    Choose staff or prisoners and move through three columns with the left and right arrows. Satisfaction is one-time by default. Keep satisfied uses a single duration of 1–720 game hours for all checked needs. Freezing lasts until cleared. Cancel selected removes only the checked needs for the selected people.
• Staff needs include bladder, bowels, food, safety, recreation, comfort, environment, rest and warmth. Prisoner needs include bladder, bowels, sleep, food, safety, hygiene, exercise, family, recreation, comfort, environment, warmth, privacy, freedom, clothing, drugs, alcohol, spirituality, literacy and luxuries.

4. Manager options and in-game controls
=====================================================

【General】
• No new stumps    Removing a tree yields wood without a second stump-removal job.
• Replace installed doors    Click an old door with a new single or double door, or click or drag a wall across it. The old door is packed for reuse when work finishes.
• Clear trees before construction    Drag walls across trees or stumps. Clear tiles can start immediately. Blocked tiles wait for removal. Doors wait for the entire footprint. Duplicate plans for the same wall tile avoid repeat charges. Finish or cancel affected jobs before disabling.
• Pick map object    Point at an object, door, wall, fence or floor and press Middle Mouse to open the matching build menu and locate it. Other bindings are I, J, K, L, M, N, U, V and Y. Objects take priority over floors. Research and content requirements still apply.
• Pinyin search    In Objects, Rooms, Walls and Doors, Floors or Quick Build, try Chinese names, toneless Pinyin or initials. For 跪垫, try guidian or gd. Type v for ü.
• Right-click to deselect    A map right-click processes normal job cancellation first, then clears the build preview and highlight. Menus and filters stay open. Dragging, moving objects and utility connections retain normal controls.
• Staff overview    The top bar shows standby and total staff excluding guards. Hover for each role’s tired, resting and standby counts.
• Gang deployment categories    Unlock Deployment, choose a gang or All gangs, then left-click a sector. Right-click to clear its gang restriction. Custom sectors can require both security level and gang. Gang filters also appear in relevant emergencies, scheduled searches and program scheduling. Cell and meal assignments retain normal requirements.

【Dispatch】
• Turn on the Dispatch group. If migrating from the old 12-slot, 16-slot or Outbound Logistics - Dispatch mods, save a copy first. Disable automatic dispatch and balanced pickups at the old console. Wait for the queue and extra trucks to clear. Remove the old console, save and disable the old mods. Quit, apply QoL and retire the old launch script.
• Outbound Dispatch Console    Find it in Objects. It costs 200 and occupies one tile indoors or outdoors, including outside zones. Queue one or two trucks per click, up to five waiting. Departures are at least five game minutes apart. Set a limit of 1–5. Supply trucks already on the map count.
• Automatic dispatch    Turn off or check every 15, 30 or 60 game minutes. Choose 4, 8 or 16 stacks, initially 8. Each eligible check requests one truck. Review backlog and the last dispatch for blocked entrances, limits, timing and areas served by stops.
• Balanced pickups    Enable it in both the manager and console. When waste and exports both back up, extra trucks alternate between them. Consoles in a prison share saved preferences. Requeue any unissued manual requests after loading.
• Supply truck capacity    Preferred lets you cycle 8, 12 and 16 slots on the console for future extra trucks. Fallback sets all supply trucks to 8, 12 or 16 in the manager. The standard body displays eight slots. Hover to see the total. Before switching, stop dispatch, let requests and trucks clear and save. Before disabling the console, also remove it and save.

【Crop Management】
• Crop Management switch    Enable the group and choose the options below. Turning the group off pauses all nine and keeps your choices. Open Reports → Policy → Farming Policy. Zone a growing area, build a shed inside and connect the crop sprinkler to water.
• Replant damaged plants    Enable Continuous Planting. Fields, allotments, gardens and orchards retain pending species in the save. Plant once manually if the species is unknown. Deliberate removal, rezoning or changing species can end the old record.
• Plant search protection    Choose field crops, allotment crops, flowers and fruit trees independently. Searches and confiscation continue.
• Sprinkler fertilization    Select compost or premium fertilizer under Continuous Fertilizer. Each successful tile consumes one matching bag from its own area. A sprinkler spanning several areas uses each area’s shed. It can still water where fertilizer is missing.
• Custom shed capacity    Enter 1–5,000. Defaults per type are 2,000 bags for each fertilizer, 200 seeds for each fruit and 500 for each crop or flower. Types have independent limits but share six slots. Lowering a limit preserves existing stock.
• Automatic fertilizer orders    Move the ruler fully left to turn off. Request 100–2,000 bags per shed in steps of 10. Check every 30 game minutes, 1, 2, 4, 8 or 12 game hours, or 1, 2, 3, 5 or 7 game days. The default is two hours. Orders follow Continuous Fertilizer.
• Equipment interval    Keep the original cycle, or choose 30 game minutes or 1–24 game hours. Purchase checks have their own intervals.
• Sprinkler sowing and seed orders    Enable replanting and Continuous Planting as well. Order 1–100 seeds per variety per shed, or move fully left to disable. Check every 30 game minutes or 1–24 game hours. Local plants, replant records and planting jobs determine varieties. After automatic scythes or harvesters clear a tile, an extra sprinkler pass uses one local seed per tile and fertilizes if enabled and stocked.
• Prioritize automation    Machines take eligible work first. Staff cover gaps in water, stock or coverage. Assigned jobs, work in progress and manually prioritized jobs retain normal handling.
• Extra collector slots    Basic and advanced collectors share a 2×, 3× or 4× choice, giving 10, 15 or 20 slots. Each box holds its usual quantity. Empty the collectors before reducing the multiplier.
Automatic purchases go straight into the shed and charge only for successful intake. Capacity, slots and funds limit quantity. An order of 2,000 with 300 already held and a limit of 2,000 can add at most 1,700. Set staff reserves to 0–100, initially 100 per fertilizer and 10 per seed type. Each shed can follow policy or choose 0, 10, 25, 50 or 100. Each staff job takes one unit. Issued and returning supplies still count toward restocking.

【Performance and bug fixes】
The three performance options start off. Try one at a time for the relevant workload.
• Logic bridge propagation    Reduce repeated lookups in large circuits.
• Autosave text writing    Batch formatting spaces without changing the autosave interval.
• Reform instructor lookup    Skip unrelated objects when scheduling.
• Fix sustained FPS loss after bulk cloning    On by default. Releases temporary construction-marker drawing buffers after use.
• Retain reform program progress    Keeps progress for the three-strikes program and flower therapy. Schedule classes as usual.
• Gradual staff-death morale recovery    Removes one penalty point every 1,440 game minutes while retaining incident tracking. This option is unavailable while Tyr’s equivalent is active.

【Cheats → Enable in-game cheat tools】
Open Cheats at the bottom of the map to access the following directory. To change one setting, search for its name directly.

5. Complete Cheats directory
=====================================================
Systems, sections and search names follow the panel order. Related names can open the same settings page.

01  Construction
-----------------------------------------------------

[Build and repair]
  Finish selected construction  •  Construction speed  •  Dismantling speed  •  Installation speed
  Repair facilities  •  Build walls and floors remotely  •  Remote demolition and removal
  Remote installation
Finish valid orders or repair damaged facilities in the selection. Set each work rate separately. Remote work skips travel. Installation still needs an available object.

[Building costs]
  Free construction  •  Build without ground supplies  •  Wall and floor refund
Waive costs on new orders or waive materials for walls and floors. Refund 0–100% on eligible removed walls and floors. Pipes and recovered items are excluded. Automatic indoor concrete jobs cannot be priced separately.

[Room rules]
  Remove room size limits  •  Room object requirements  •  Allow indoor items outdoors
  Allow outdoor items indoors  •  Cell quality grade
Relax minimum size, required objects by room type, or indoor and outdoor rules. Set selected cells’ quality within the rating cap.

[Protection]
  Protect Walls  •  Protect Doors  •  Protect Furniture  •  Protect Equipment
Check the types to protect from future damage. Repair existing damage in the first section.

02  Map
-----------------------------------------------------

[Map limits]
  Expand map  •  Reveal whole map  •  Free land purchase
Choose a direction and confirm to add one adjacent plot. Waive normal land purchase costs or reveal the map independently.

[Ground type]
  Mud terrain  •  Grass terrain  •  Sand terrain  •  Shallow water
Select an area, pick a replacement terrain and review eligible tiles. Shallow water can change travel routes.

[Vegetation]
  Clear trees and shrubs  •  Clear selected vegetation  •  Block natural tree spread
Remove trees and bushes together or select categories including stumps and fallen trunks. Stopping natural tree spread still allows manual planting.

03  Finance
-----------------------------------------------------

[Balance]
  Deposit funds  •  Withdraw funds  •  Set balance  •  Lock balance  •  Minimum balance
Enter a change or choose 10,000, 20,000, 50,000 or 100,000. Setting a balance acts once. Choose a fixed balance or a minimum that allows earnings above it.

[Income]
  Daily grant multiplier  •  Intake income multiplier  •  Export income multiplier
  Electricity sale multiplier
Set each of the four income rates separately. This changes the electricity price per unit. Adjust units sold under Power.

[Expenses]
  Waive all wages  •  Worker wages  •  Guard wages  •  Administration wages  •  Other staff wages
  Waive food and staff meal costs  •  Waive repair costs  •  Waive building supplies costs
  Waive seed and fertiliser costs  •  Waive corporation tax
Waive all payroll or specific categories without editing personal salaries. Separately waive food and staff meals, repairs, basic materials, farm inputs or corporate tax. Refunds still post.

04  Business
-----------------------------------------------------

[Loans]
  Set outstanding principal  •  Loan limit  •  Daily loan interest  •  Clear outstanding loan
Set or clear current debt. Set the borrowing limit and daily interest rate separately for future borrowing and charges.

[Value and incidents]
  Lock incident-free days  •  Set days and release lock  •  Prison valuation
Lock the incident-free counter or set it once and resume counting. The valuation multiplier affects the prison’s value and sale proceeds.

[Grants]
  No grant limit  •  Complete accepted grant  •  Settle selected grants
Remove the concurrent grant limit. Select one or several accepted grants, review pending items and confirm. Check the receipt for the amount credited.

05  Power
-----------------------------------------------------

[Power supply]
  Power demand multiplier  •  Ignore power overload  •  Link power networks  •  Unlimited power
  Reduce power use  •  Off-grid power
Bypass connections everywhere or supply selected equipment independently. Set overload and network rules separately. Scale demand or reduce consumption by a percentage.

[Transformers]
  Transformer limit  •  Transformer output multiplier  •  Transformer minimum output
  Sustain zero-input output  •  Wireless transfer
Select a transformer to check input, output and cap. Keep 5,000 kW, set a limit or remove it. Set output rate, floor and zero-input supply independently. For wireless transfer choose sender, receiver and kW. Avoid loops.

[Generation]
  Generator output multiplier  •  Solar output multiplier  •  Wind output multiplier
  Hybrid output multiplier  •  Backup output multiplier  •  Maximum solar output  •  Maximum wind output
  Capacitor multiplier
Adjust five generator types separately. Keep solar or wind generation at full output. The capacitor multiplier applies to standard and large capacitors.

[Batteries]
  Battery capacity multiplier  •  Set battery charge once  •  Lock battery charge  •  Minimum battery charge
  Battery charge speed  •  Battery discharge speed
Set capacity and both transfer rates independently. Set charge once, lock it, or enforce a minimum percentage.

[Sales and upkeep]
  Energy export volume  •  Waive generator upkeep
Change units sold. The waiver covers actual generator and storage maintenance fees. Common standard devices carry no daily fee. Savings appear for custom devices that charge one.

06  Water
-----------------------------------------------------

[Pipe network]
  Unlimited water  •  Pump pressure  •  Unlimited cold water distance  •  Unlimited hot water distance
Bypass water connections, boost pressure or remove cold and hot pipe distance limits separately. On a normal network check for frozen or damaged pipes and closed valves.

07  Heating
-----------------------------------------------------

[Hot water]
  Hot water supply  •  Boiler output  •  Protect pipes from frost  •  Protect valves from frost
Supply unlimited hot water or increase boiler output. Protect pipes and valves separately against freezing.

[Local heat]
  Fix area temperature
Pick a tile or area and set 0–50°C. The latest overlapping rule wins. The timed reading samples the point or area center. It is not an area average.

08  Farming
-----------------------------------------------------

[Shed stock]
  Refill shed seeds  •  Refill shed compost  •  Refill shed fertilizer
Choose one seed or fertilizer and an amount per shed. Page through locations, stock, space and accepted quantities. All selected sheds receive up to their individual variety and slot limits.

[Run equipment]
  Run sprinkler  •  Run scythe  •  Run harvester  •  Run collector
Select machines or an area and start one cycle. A start count records launches only. Resume simulation and check utilities, materials, free slots and access.

[Machine settings]
  Basic collector range  •  Advanced collector range  •  Sprinkler range  •  Auto scythe range
  Rail harvester width  •  Basic collector no cooldown  •  Advanced collector no cooldown
  Auto scythe no cooldown  •  Rail harvester no cooldown  •  Sprinkler no cooldown  •  Power basic collectors
  Water for sprinklers  •  Power advanced collectors  •  Power auto scythes  •  Power rail harvesters
Set reach, cooldown and independent power or water by device. Rail harvesters widen their swath but keep their route. Removing cooldown still requires eligible work.

[Growth and harvest]
  Mature crops  •  Prevent plant wilting  •  Crops growth multiplier  •  Fruit trees growth multiplier
  Other trees growth multiplier  •  Fields yield multiplier  •  Allotments yield multiplier
  Orchards yield multiplier  •  Keep fertilizer effect  •  Garden crops regrow  •  Field crops regrow
  Repeat fruit harvest  •  Store harvested produce  •  Garden crops without water
  Field crops without water
Ripen now, prevent wilting or maintain a fertilizer effect. Growth and yield each have three controls. Fields and allotments can regrow or grow dry while retaining seasonal and wilt rules. The four perennial fruit trees can start the next cycle sooner after harvest. Direct storage looks for an eligible nearby stock space.

09  Catering
-----------------------------------------------------

[Meal prep]
  Cooking speed  •  Kitchen batch size  •  Preserve cooked food in kitchens
  Preserve food on serving tables  •  Unlimited clean trays  •  Prisoner meals  •  Staff meals
Set cooking speed and portions per batch. Protect cooked food in kitchens or on serving tables separately. Reuse clean trays and existing prisoner or staff meals. Stock empty tables first.

[Serving and eating]
  Restock serving tables  •  Direct meal delivery  •  Hunger relief per meal
Fill tables using meal policy or transfer food from the assigned kitchen. Adjust hunger relief per bite.

10  Logistics
-----------------------------------------------------

[Item delivery]
  Obtain item
Search for an item, select quantity and delivery area, then check the crate count. Up to 512 crates per action.

[Collection zones]
  Clear garbage zone  •  Clear exports zone
Choose Garbage or Exports to clear unclaimed goods. Export proceeds follow game rules. A balance lock can affect the cash received.

11  Supplies
-----------------------------------------------------

[Unlimited use]
  Unlimited Seeds  •  Unlimited Compost  •  Unlimited Fertilizer  •  Unlimited Food
  Unlimited Building materials
Check the resources to reuse. Have stock on hand first. Empty stores stay empty.

12  Production
-----------------------------------------------------

[Prison jobs]
  Prisoner cleaning speed  •  Prisoner laundry speed  •  Prisoner kitchen speed  •  Prisoner farming speed
  Prisoner workshop speed  •  Room job limit
Set inmate productivity for five work areas. Choose a room job limit from 1 to 100. Lowering it keeps current assignments.

[Workshop]
  Saw speed  •  Press speed  •  Carpentry speed  •  Workshop output  •  Licence plate yield  •  Board yield
  Superior bed yield  •  Plate blank yield  •  Saw blanks without metal  •  Saw boards without logs
  Press plates without blanks  •  Make beds without boards  •  Export licence plates  •  Export boards
  Export superior beds  •  Export plate blanks
Set each machine speed. Use a default yield or override four products individually. Waive inputs by recipe. Both free saw recipes alternate batches. Auto-export handles new output only.

13  Sanitation
-----------------------------------------------------

[Cleaning]
  Clean floors and loose waste  •  Keep floors clean
Clear dirt, loose unclaimed litter and rat droppings once or keep floors clean. Use Logistics for goods in Garbage zones.

[Laundry]
  Washing speed  •  Ironing speed  •  Unlimited clean uniforms  •  Remote uniform delivery
  Keep uniforms clean
Set washing and ironing rates. Unlimited uniforms require clean stock. Remote delivery supplies eligible beds. Keeping clothing clean affects the Clothing need.

14  Medical
-----------------------------------------------------

[Care and protection]
  Protect Selected person  •  Restore health  •  Staff health per 5 game minutes
  Inmate health per 5 game minutes  •  Doctor treatment speed
Restore health to living people or heal staff and prisoners every five game minutes. Speed up doctors. For individuals, prevent damage or prevent death while allowing injury and collapse. Clearing personal protection restores group rules.

[Illness]
  Clear common illnesses  •  Resist common illnesses  •  Virus  •  Deadly virus  •  Food poisoning  •  Cold
  Flu
Select diseases. Cure existing illness or prevent new infections. Treat injuries separately.

[Addictions]
  Treat drug addiction  •  Treat alcohol addiction  •  Treat selected addictions  •  Prevent drug addiction
  Prevent alcohol addiction  •  Block drug addiction by inmate  •  Block alcoholism by inmate
Treat current drug or alcohol addiction in selected people. Prevent new addictions globally or for individual prisoners. Global prevention still applies after a personal rule is cleared.

15  Staff
-----------------------------------------------------

[Hiring and needs]
  Spawn staff  •  Satisfy staff needs  •  Freeze staff needs  •  Protect Staff
Add staff by role and count at no charge. Satisfy clears checked needs. Freeze holds the current levels. Group protection covers staff.

[Movement and jobs]
  Workers movement speed  •  Farmers movement speed  •  Guards movement speed  •  Cook work speed
  Janitor work speed  •  Gardener and farmer speed  •  Doctor and orderly speed  •  Worker job speed
  Worker travel  •  Cook travel  •  Janitor travel  •  Gardener travel  •  Farmer travel
  Combine store deliveries
Change walking and job speed separately. Fast arrival requires a valid assigned and reachable job. Extra hauling combines matching unreserved items on the same tile only.

[Morale and strikes]
  Lock staff morale  •  Prevent new staff strikes  •  No resignations after strikes
Review morale and lock a percentage. Preventing new strikes does not end one in progress. Prevent resignations after a failed pay strike. Dismissal still works.

16  Prisoners
-----------------------------------------------------

[Intake and needs]
  Receive prisoners  •  Satisfy prisoner needs  •  Freeze prisoner needs  •  Protect Prisoners
  Prisoners movement speed
Admit prisoners by security level and count. Satisfy needs once, maintain them or freeze them. Set prisoner protection and movement separately.

[Identity and term]
  Total sentence  •  Time served  •  Security category  •  Edit prisoner traits  •  Release prisoner
  Set prisoner age
Select prisoners to edit sentence, time served and security together. Check remaining time. For mixed lists change only intended fields. Add or remove traits, set age from 18 to 120, or confirm normal release.

[Personal money]
  Set prisoner cash  •  Give prisoners cash  •  Deduct prisoner cash  •  Lock prisoner cash
Set, add, subtract or lock personal funds separately from prison cash. Compare the estimated net change with the actual result. Locked or ineligible targets may be skipped.

[Discipline]
  Lockdown time left  •  Solitary time left  •  Set suppression once  •  Lock prisoner suppression
Set remaining lockdown or solitary to 0–1,440 hours. Zero ends it. Set or lock suppression. This does not guarantee compliance.

[Grades and risk]
  Reoffending chance  •  Punishment grade  •  Reform grade  •  Health grade  •  Security grade
  Work experience grade  •  Education bonus
Reoffending risk is independent of parole decisions. Edit five grades. Education bonuses raise reform up to 100. A direct reform grade overrides the bonus.

[Restrictions]
  No attacks on staff  •  No attacks on inmates  •  Prevent vandalism  •  Block surface escapes
  Block tunnel escapes
Block new attacks, damage to facilities, surface escapes or tunnel escapes separately. Blocking aggression still allows self-defense and leaves current fights in progress.

17  Gangs
-----------------------------------------------------

[Recruitment]
  Edit gang and rank  •  Block Red recruitment  •  Block Blue recruitment  •  Block Green recruitment
  Red territory and recruitment  •  Blue territory and recruitment  •  Green territory and recruitment
Edit affiliation and rank. Disable recruitment by gang or set influence from 0 to 200%. Explicit bans take priority.

[Territory]
  Prevent new gang takeovers  •  Clear existing gang control  •  Block red gang takeovers
  Block blue gang takeovers  •  Block green gang takeovers  •  Clear red gang control
  Clear blue gang control  •  Clear green gang control
Prevent future claims separately from clearing existing ones. Choose a gang, page through occupied rooms and counts, then confirm removals.

[Disband]
  Disband Red gang  •  Disband Blue gang  •  Disband Green gang
Choose a gang and confirm to remove its living members. Save a copy first. Clearing rules cannot undo dissolution.

18  Research
-----------------------------------------------------

[Research queue]
  Complete queued research  •  Unlock all research  •  Unlock and complete all research
Finish only eligible queued projects, waive prerequisites, or unlock and finish all research immediately. Review pending and blocked totals across pages. Save a copy before confirming.

19  Reform
-----------------------------------------------------

[Classes]
  Settle course normally  •  Pass course attendees  •  Always pass selected course
  Learning speed (default)  •  Learning speed by course
Search and select classes and review attendance. Grade normally or pass attendees once. Guaranteed passes apply to future assessments. Set a default learning rate or per-course overrides. Classes still run. Attendance, scheduling and grading matter. A proportional reduction in sessions has not been verified.

[Parole]
  Pass parole (all inmates)  •  Minimum security  •  Medium security  •  Maximum security
  Protective custody  •  Supermax  •  Death row (if eligible)  •  Insane (if eligible)
Choose everyone or specific security levels. Only eligible prisoners at a hearing are affected. No hearing is scheduled by this rule.

[Qualifications]
  Workshop induction  •  Kitchen safety  •  Carpentry  •  General education  •  Farm training
  Grant multiple qualifications
Select prisoners and qualifications. Review existing and missing counts. Only missing qualifications are added. No attendance record is created.

20  Security
-----------------------------------------------------

[Contraband]
  Highlight contraband  •  Block contraband from rooms  •  Block contraband from visits
  Block contraband from throws  •  Guaranteed search discovery
Highlight items for location only. Block room, visitation and throw-in sources separately. Guaranteed discovery applies during an actual guard search.

[Doors and safety]
  Control doors  •  Lock prison danger  •  Prevent escape tunnels
Lock doors open or shut continuously, or open or close them once. Lock danger from 0 to 100. Prevent new digging and extensions while leaving existing tunnels intact.

21  Time
-----------------------------------------------------

[Clock and skip]
  Jump to time  •  Fast-forward to day (20x)
Enter hours and minutes or choose the next meal, sleep or free time. Advance to a future operating day at 20× with normal costs and events. Rewinding is unavailable.

[Speed]
  Real minutes per day at 1x  •  Simulation speed
Set real minutes per day at normal speed separately from the simulation multiplier. Slower choices include 0.25× and 0.5×. Pause still works.

22  Weather
-----------------------------------------------------

[Weather and heat]
  Set weather  •  Hold current weather  •  Outdoor temperature  •  Remaining weather time
Change or hold weather. Lock outdoor temperature separately. Set 0–1,440 minutes remaining. Zero requests a transition on the next simulation update and forecasts may shift.

[Lighting]
  Daylight lighting  •  Night lighting
Keep daylight or nighttime lighting while the clock and regime continue normally.

23  Events
-----------------------------------------------------

[Event controls]
  Pause random events  •  Trigger selected event  •  End supported active events  •  End one active event
Pause new random events, trigger an eligible event, or end one or all eligible events. Scripted events can be excluded. Shared effects can last until the final associated event ends.
