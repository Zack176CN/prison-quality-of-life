/* Capture once on a selection, field change or submit. Rendering must never
   walk the population or ask the temperature grid for more samples. */
static void capture_people_sample(ExtendedState *s,CheatRequest r) {
    const Byte *world=current_world();
    if(!world || world!=CheatPanelState.world || (r.id!=97 && !s->preview))return;
    if(CheatPeopleSnapshot(&r,&s->people)!=1 || current_world()!=world)return;
    const double minute=READ(double,world,0x80);
    if(!(minute>=0 && minute<14400000.0))return;
    s->sample_minute=(int32_t)minute;
    s->people_valid=true;
}
static void copy_people_change(uint32_t **out,double delta) {
    const bool minus=delta<0;
    const uint64_t cents=(uint64_t)((minus?-delta:delta)*100.0+0.5);
    uint64_t whole=cents/100;
    uint32_t digits[22],size=0;
    copy_text(out,minus && cents?U"−$":cents?U"+$":U"$");
    do{digits[size++]='0'+whole%10;whole/=10;}while(whole);
    while(size)*(*out)++=digits[--size];
    if(cents%100){*(*out)++='.';*(*out)++='0'+cents/10%10;*(*out)++='0'+cents%10;}
}
static void draw_people_sample(Rect row,uint32_t id) {
    const ExtendedState *s=CheatExtendedState;
    const PeopleSample *p=&s->people;
    uint32_t line[110],*out=line;
    const bool zh=chinese();
    const uint32_t hour=s->sample_minute/60%24,minute=s->sample_minute%60;
    *out++='0'+hour/10;*out++='0'+hour%10;*out++=':';*out++='0'+minute/10;*out++='0'+minute%10;*out++=' ';
    if(id==90 || id==97) {
        copy_text(&out,id==90?(zh?U"所选生命 ":U"HP "):(zh?U"士气 ":U"Morale "));
        copy_count(&out,p->low);
        if(p->high!=p->low){*out++=0x2013;copy_count(&out,p->high);}
        *out++='%';
    }else if(id==96) {
        copy_text(&out,p->global?(zh?U"全体开 ":U"All on "):(zh?U"全体关 ":U"All off "));
        copy_text(&out,zh?U"个人 ":U"Local ");copy_count(&out,p->personal);*out++='/';copy_count(&out,p->eligible);
    }else {
        copy_text(&out,zh?U"预计净变化 ":U"Est. net ");copy_people_change(&out,p->change);
    }
    *out=0;fit_label(row,line,AccentInk,12,true);
}
static void capture_scope_sample(ExtendedState *s,CheatRequest r) {
    const Byte *world=current_world();
    if(!world || world!=CheatPanelState.world || !s->preview || s->matched<0 ||
       (r.id==112 && r.kind==5 && !r.flags)) return;
    r.mode=CheatRead;
    r.amount=UINT32_MAX;
    const int32_t value=RunExtendedCheat(&r);
    if(value<0 || current_world()!=world) return;
    const double minute=READ(double,world,0x80);
    if(!(minute>=0 && minute<14400000.0)) return;
    s->status_extra=value;
    s->sample_minute=(int32_t)minute;
}
static bool has_scope_sample(const ExtendedState *s) {
    return s && s->preview && !s->awaiting && s->status_extra>=0 && s->sample_minute>=0;
}
static void draw_scope_sample(Rect row,uint32_t id) {
    const ExtendedState *s=CheatExtendedState;
    const uint32_t scope=extended_scope(id);
    const bool zh=chinese(), temp=id==80;
    const uint32_t hour=s->sample_minute/60%24, minute=s->sample_minute%60;
    uint32_t line[128],*out=line;
    *out++='0'+hour/10;*out++='0'+hour%10;*out++=':';*out++='0'+minute/10;*out++='0'+minute%10;*out++=' ';
    if(temp)copy_text(&out,scope==PointScope?(zh?U"选点 ":U"Tile "):scope==WholeScope?(zh?U"地图中心 ":U"Map center "):(zh?U"选区中心 ":U"Area center "));
    else {
        copy_text(&out,scope==PointScope?(zh?U"点选":U"Pick"):scope==WholeScope?(zh?U"全图":U"Map"):(zh?U"框内":U"Area"));
        const bool multi=ext_draft(id)->field==5;
        copy_text(&out,multi?(zh?U"全有 ":U" all held "):(zh?U"已有 ":U" held "));
    }
    copy_count(&out,(uint32_t)s->status_extra);
    if(temp)copy_text(&out,U"°C");
    else if(s->people_valid && ext_draft(id)->field==5)copy_text(&out,zh?U" · 已有/可授":U" held/add");
    else if(zh)copy_text(&out,U"人");
    *out=0;
    fit_label(row,line,AccentInk,12,true);
}
