/* List only the same rooms that the removal operation validates. Keep the
   native translated text as a bounded copy, never as a pointer across frames. */
static bool territory_listing(uint32_t id) {
    return id==133 && (ext_draft(id)->field==1 || ext_draft(id)->field>=5);
}
static uint32_t territory_count(void) {
    return CheatExtendedState->matched>0?(uint32_t)CheatExtendedState->matched:0;
}
static const uint32_t *territory_label(uint32_t colour) {
    if(chinese())return colour==0?U"红":colour==1?U"蓝":U"绿";
    return colour==0?U"Red":colour==1?U"Blue":U"Green";
}
static void territory_capture(ExtendedState *s,CheatRequest q) {
    const uint32_t field=q.kind,count=territory_count();
    uint32_t *page=&s->territory_page[field];
    if(*page>=(count+1)/2)*page=count?(count-1)/2:0;
    for(uint32_t k=0;k<3;++k){
        q.kind=k+5;
        s->territory_total[k]=field==q.kind?s->matched:RunExtendedCheat(&q);
    }
    q.kind=field;q.mode=CheatRead;q.amount=UINT32_MAX;q.flags=1;
    s->territory_signature=RunExtendedCheat(&q);
    q.flags=0;
    for(uint32_t i=0;i<2;i++) {
        uint32_t *out=s->territory_names[i];
        *out=0;
        q.hours=*page*2+i;
        if(q.hours>=count)continue;
        const int32_t value=RunExtendedCheat(&q);
        if(value<=0 || ((value>>9)&7)>2 || !(value&511))continue;
        const uint32_t *name=CheatRoomName(value&511);
        if(!name || !*name)continue;
        copy_text(&out,territory_label((value>>9)&7));
        copy_text(&out,U" #");copy_count(&out,(uint32_t)value>>12);*out++=' ';
        for(unsigned n=0;n<64 && name[n];++n)*out++=name[n];
        *out=0;
    }
}
