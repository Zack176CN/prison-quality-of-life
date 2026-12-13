/* Related choices route back to catalog entries, so the action, saved draft
   and enabled state still use their original identities. No click here writes
   to the game; the ordinary action button remains the only commit point. */
enum { RelatedFirst=2280, RelatedClock=255 };
typedef struct { uint8_t action,field; Caption title; } RelatedChoice;
typedef struct { uint32_t count; RelatedChoice choices[4]; } RelatedStrip;
#define NEXT(a,f,en,zh) {a,f,{U##en,U##zh}}
static const RelatedStrip strips[]={
    {4,{NEXT(65,0,"Mud","泥地"),NEXT(65,1,"Grass","草地"),NEXT(65,2,"Sand","沙地"),NEXT(65,3,"Water","浅水")}},
    {3,{NEXT(36,0,"Once","一次"),NEXT(36,1,"Lock","锁定"),NEXT(36,2,"Floor","保底")}},
    {3,{NEXT(35,0,"Size","容量"),NEXT(138,0,"In","充电"),NEXT(139,0,"Out","放电")}},
    {4,{NEXT(23,32,"Set","切换"),NEXT(23,64,"Hold","锁定"),NEXT(147,0,"°C","气温"),NEXT(148,0,"Time","时长")}},
    {3,{NEXT(RelatedClock,0,"Clock","随时间"),NEXT(144,0,"Day","常昼"),NEXT(145,0,"Night","常夜")}},
    {4,{NEXT(71,0,"Debt","本金"),NEXT(71,3,"Zero","清零"),NEXT(71,1,"Cap","额度"),NEXT(71,2,"Rate","日利率")}},
    {2,{NEXT(75,0,"Lock","锁定天数"),NEXT(75,1,"Set once","一次设置")}},
    {2,{NEXT(149,0,"Day length","日长"),NEXT(150,0,"Speed","模拟倍速")}},
    {2,{NEXT(33,0,"Demand","需求倍数"),NEXT(141,0,"Saving","消耗减免")}},
    {2,{NEXT(143,0,"Volume","售电数量"),NEXT(39,0,"Price","售电价格")}},
    {3,{NEXT(90,0,"Heal","立即"),NEXT(91,0,"Staff","员工"),NEXT(91,1,"Inmate","囚犯")}},
    {3,{NEXT(66,0,"Clear","快速清理"),NEXT(66,1,"Kinds","按类别"),NEXT(67,0,"Block","禁扩散")}},
    {2,{NEXT(105,0,"Set once","单次调整"),NEXT(105,1,"Hold","持续锁定")}},
    {2,{NEXT(109,0,"Lockdown","囚禁"),NEXT(109,1,"Solitary","禁闭")}},
    {2,{NEXT(106,0,"Staff","员工"),NEXT(106,1,"Inmates","囚犯")}},
    {2,{NEXT(108,0,"Surface","地面"),NEXT(108,1,"Tunnels","地道")}},
    {2,{NEXT(113,0,"Clean now","立即清扫"),NEXT(114,0,"Keep clean","持续保洁")}},
    {3,{NEXT(116,0,"Stock","囚服"),NEXT(117,0,"Send","配送"),NEXT(118,0,"Clean","保洁")}},
    {2,{NEXT(137,0,"Default","默认"),NEXT(137,1,"Course","按课程")}},
    {2,{NEXT(84,0,"Speed","烹饪速度"),NEXT(85,0,"Batch","熟食产量")}},
    {4,{NEXT(103,0,"Set","设定"),NEXT(103,1,"Add","增加"),NEXT(103,2,"Take","减少"),NEXT(103,3,"Hold","锁定")}},
    {3,{NEXT(135,0,"Red","红帮"),NEXT(135,1,"Blue","蓝帮"),NEXT(135,2,"Green","绿帮")}},
    {4,{NEXT(133,1,"All","全部"),NEXT(133,5,"Red","红帮"),NEXT(133,6,"Blue","蓝帮"),NEXT(133,7,"Green","绿帮")}},
    {2,{NEXT(28,0,"Daily","每日补助"),NEXT(28,1,"Income","其他收入")}},
};
#undef NEXT
static bool related_matches(const RelatedChoice *choice,uint32_t id) {
    return choice->action==id && choice->field==(id==23 ? catalog_selected_flags():catalog_current_field(id));
}
static const RelatedStrip *related_strip(uint32_t id) {
    if(!catalog_current_action())return NULL;
    for(uint32_t g=0;g<COUNT(strips);g++)for(uint32_t i=0;i<strips[g].count;i++)
        if(related_matches(&strips[g].choices[i],id))return &strips[g];
    return NULL;
}
static uint32_t related_hit(Rect row,uint32_t id,int32_t x,int32_t y) {
    if(!contains(row,x,y))return NoHit;
    const RelatedStrip *strip=related_strip(id);
    if(strip)for(uint32_t i=0;i<strip->count;i++)if(contains(equal_button(row,strip->count,i),x,y))return RelatedFirst+i;
    return NoHit;
}
static void nav_text(Rect box,const uint32_t *name,const uint32_t *brief,uint32_t ink,int32_t preferred,bool left);
static void nav_button(Rect box,const uint32_t *name,const uint32_t *brief,bool active,bool allowed,bool left,int32_t font);
static void related_draw(Rect row,uint32_t id) {
    const RelatedStrip *strip=related_strip(id);
    if(!strip)return;
    for(uint32_t i=0;i<strip->count;i++) {
        const RelatedChoice *c=&strip->choices[i];
        const bool active=(id==144||id==145) && CheatExtendedState->clock_auto ? c->action==RelatedClock : related_matches(c,id);
        nav_button(equal_button(row,strip->count,i),caption(&c->title),NULL,active,true,false,12);
    }
}
static bool related_activate(uint32_t hit);
static uint32_t light_mode(void) {
    for(uint32_t id=144;id<=145;id++) {
        const CheatRequest q={id,CheatRead,0,0,-1,-1,-1,-1,UINT64_MAX,0,0};
        if(RunExtendedCheat(&q)>0)return id;
    }
    return 0;
}
