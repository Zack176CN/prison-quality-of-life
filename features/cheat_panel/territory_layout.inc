enum { TerritoryBack=6300,TerritoryRefresh,TerritoryNext };
static Rect territory_line(SuiteLayout layout,uint32_t line) {
    Rect row=extended_fields_row(layout,133,0);
    const int32_t space=button_row(layout).y-row.y-24;
    const int32_t pitch=space>96?24:space/4;
    row.y+=(int32_t)line*pitch;
    row.height=pitch-1;
    return row;
}
static uint32_t territory_hit(SuiteLayout l,int32_t x,int32_t y) {
    const unsigned page=CheatExtendedState->territory_page[ext_draft(133)->field];
    for(unsigned i=0;i<3;i++)if(contains(equal_button(territory_line(l,3),3,i),x,y))
        return i==1 || (!i && page) || (i==2 && (page+1)*2<territory_count()) ? TerritoryBack+i : Blocked;
    return Blocked;
}
static void territory_draw(SuiteLayout layout) {
    const ExtendedState *s=CheatExtendedState;
    const uint32_t page=s->territory_page[ext_draft(133)->field],n=territory_count();
    uint32_t text[90],*out=text;
    for(unsigned i=0;i<3;i++) {
        if(i)copy_text(&out,U"  ");
        copy_text(&out,territory_label(i));*out++=' ';
        if(s->territory_total[i]<0)*out++='?';else copy_count(&out,(uint32_t)s->territory_total[i]);
    }
    *out=0;fit_label(territory_line(layout,0),text,AccentInk,12,true);
    for(uint32_t k=0;k<2 && page*2+k<n;++k){
        const uint32_t *name=s->territory_names[k];
        fit_label(territory_line(layout,k+1),*name?name:(chinese()?U"房间信息不可用":U"Room data unavailable"),*name?Ink:MutedInk,12,true);
    }
    const Rect nav=territory_line(layout,3);
    surface_button(equal_button(nav,3,0),U"<",false,page>0,false,12);
    out=text;copy_count(&out,n?page+1:0);*out++='/';copy_count(&out,(n+1)/2);*out=0;
    surface_button(equal_button(nav,3,1),text,false,true,false,12);
    surface_button(equal_button(nav,3,2),U">",false,(page+1)*2<n,false,12);
}
