/* Visible selectors for live grants and event instances. Only stable native
   identifiers are kept in the UI. Roll the list on explicit input, not on paint. */
enum {ExtendedListFirst=2260, ExtendedListSearch=2268, ExtendedListRefresh,
      ExtendedDayAbsolute, ExtendedDayRelative, ExtendedDailyIncome, ExtendedSales};
extern bool CheatSelectorMatches(const WideText *name,const WideText *query);
static bool list_current(void) {
    if(!CheatExtendedState)return false;
    const uint32_t id=extended_current();
    return (id==73 || id==151) && CheatExtendedState->list_id==id &&
        extended_is_list(id,ext_draft(id)->field);
}
static uint32_t list_rows(SuiteLayout l) {
    int32_t n=(button_row(l).y-l.detail.y-107)/22;
    return n<1?1:(uint32_t)dock_min(n,7);
}
static Rect list_row(SuiteLayout l,int32_t n) {
    return (Rect){l.detail.x,l.detail.y+44+n*22,l.detail.width,20};
}
static Rect list_tools(SuiteLayout l,uint32_t i) {
    return equal_button(list_row(l,(int32_t)list_rows(l)),4,i);
}
static uint32_t list_identifier(uint32_t id,uint32_t position) {
    CheatRequest q=extended_request(id,CheatRead,id==151);
    q.amount=position;q.flags=0;
    int32_t n=RunExtendedCheat(&q);
    return n>0 ? (uint32_t)n : 0;
}
static const uint32_t *list_name(uint32_t id,uint32_t key,uint32_t *buf) {
    const uint32_t *name=NULL;
    if(id==73)name=CheatGrantName(key);
    else {
        int32_t slot=event_lookup(key,true);
        if(slot>0){
            const char *raw=CheatEventName((uint32_t)slot);
            if(raw)name=event_caption(buf,88,raw);
        }
    }
    if(name && *name)return name;
    uint32_t *out=buf;
    copy_text(&out,id==73?(chinese()?U"补助 ":U"Grant "):(chinese()?U"事件 ":U"Event "));
    copy_count(&out,key);*out=0;
    return buf;
}
static uint64_t list_mix(uint64_t hash,uint32_t number) {
    return (hash^number)*UINT64_C(1099511628211);
}
static uint64_t list_title_signature(uint32_t key,const uint32_t *name) {
    uint64_t hash=list_mix(UINT64_C(14695981039346656037),key);
    for(uint32_t j=0;j<256 && name[j];++j)hash=list_mix(hash,name[j]);
    return hash;
}
static bool list_selection_visible(uint32_t id) {
    ExtendedState *s=CheatExtendedState;
    if(!s || s->list_id!=id || !s->list_has_selection)return false;
    const uint32_t rows=list_rows(suite_layout(entry_box()));
    const uint32_t key=ext_draft(id)->value[id==151];
    for(uint32_t i=0;i<s->list_count && i<rows;i++)
        if(key && key==s->list_entries[i] && s->selected_signature==s->list_signatures[i])return true;
    return false;
}
static int32_t list_grant_quote(uint32_t key) {
    CheatRequest q=extended_request(73,CheatRead,0);
    q.flags=0x4752414eu;
    q.amount=key;
    return RunExtendedCheat(&q);
}
static uint64_t list_signature(uint32_t id) {
    ExtendedDraft *d=ext_draft(id);
    const uint32_t n=list_identifier(id,0);
    if(!n||n>(id==151?1024u:32768u))return 0;
    uint64_t hash=UINT64_C(14695981039346656037);
    int64_t total_quote=0;
    uint32_t valid=0;
    for(uint32_t i=1;i<=n;i++) {
        const uint32_t key=list_identifier(id,i);
        if(!key)return 0;
        if(id==73 ? (d->field?grant_mark(CheatRead,key)<=0:key!=d->value[0]) : (d->field && key!=d->value[1]))continue;
        hash=list_mix(hash,key);
        if(id==73) {
            uint32_t buf[88];
            const uint32_t *name=list_name(id,key,buf);
            const uint64_t sign=list_title_signature(key,name);
            if(!d->field && sign!=CheatExtendedState->selected_signature)return 0;
            const int32_t quote=list_grant_quote(key);
            if(quote<0)total_quote=-1;
            else if(total_quote>=0)total_quote+=quote;
            hash=list_mix(hash,(uint32_t)quote);
            hash=list_mix(hash,(uint32_t)(sign>>32));hash=list_mix(hash,(uint32_t)sign);
        }
        ++valid;
    }
    if(id==73 && total_quote!=CheatExtendedState->grant_estimate)return 0;
    if(!valid || (id==73 && d->field && (int32_t)valid!=grant_mark(CheatRead,0)))return 0;
    return hash;
}
static void list_reload(uint32_t id,bool reset) {
    ExtendedState *s=CheatExtendedState;
    ExtendedDraft *d=ext_draft(id);
    if(reset || s->list_id!=id || s->list_field!=d->field){
        s->filter[0]=s->filter_len=s->filter_lead=s->list_first=0;
        s->filter_focus=s->filter_consumed=false;
    }
    s->list_id=id;s->list_field=d->field;
    const bool batch=id==73 && d->field;
    const uint32_t total=list_identifier(id,0);
    s->list_count=s->list_total=s->list_marks=s->list_picked=0;
    s->list_has_selection=false;
    s->grant_estimate=0;
    if (!total || total>(id==151?1024u:32768u))return;
    const WideText query={s->filter,0,s->filter_len,s->filter_len<4?4:s->filter_len};
    const int32_t picked=batch?grant_mark(CheatRead,0):0;
    s->list_picked=picked>0?(uint32_t)picked:0;
    for (uint32_t i=1;i<=total;++i) {
        const uint32_t key=list_identifier(id,i);
        if(!key)continue;
        uint32_t buf[88];
        const uint32_t *name=list_name(id,key,buf);
        const bool marked=batch && grant_mark(CheatRead,key)>0;
        const bool quoted=marked || (id==73 && !batch && key==d->value[0]);
        const int32_t amount=quoted?list_grant_quote(key):-1;
        if(quoted && s->grant_estimate>=0){
            if(amount<0)s->grant_estimate=-1;
            else s->grant_estimate+=amount;
        }
        const uint32_t length=text_length(name);
        const WideText title={name,0,length,length<4?4:length};
        if(s->filter_len && !CheatSelectorMatches(&title,&query))continue;
        const uint32_t row=s->list_total++;
        if(row<s->list_first || s->list_count>=COUNT(s->list_entries))continue;
        const uint32_t k=s->list_count++;
        s->list_entries[k]=key; s->list_positions[k]=i;
        s->list_signatures[k]=list_title_signature(key,name);
        if(!batch && key==d->value[id==151]){
            s->list_has_selection=true;
            s->selected_signature=s->list_signatures[k];
        }
        uint32_t n=0;
        while(n+1<COUNT(s->list_names[k])&&name[n]){s->list_names[k][n]=name[n];++n;}
        s->list_names[k][n]=0;
        if(id==73)s->grant_quotes[k]=quoted?amount:list_grant_quote(key);
        if(marked)s->list_marks|=1u<<k;
    }
    const uint32_t rows=list_rows(suite_layout(entry_box()));
    const uint32_t last=s->list_total>rows?s->list_total-rows:0;
    if(s->list_first>last) {
        s->list_first=last;
        list_reload(id,false);
    }
}
static bool extended_list_focused(void) {
    ExtendedState *s=CheatExtendedState;
    if(!s || !list_current())return false;
    if(s->filter_consumed){s->filter_consumed=false;return true;}
    return s->filter_focus;
}
static bool extended_list_capture(uint32_t message,uint64_t wparam) {
    ExtendedState *s=CheatExtendedState;
    if(!s || !s->filter_focus || !CheatPanelState.open || CheatAppearance.open ||
       CheatPanelSession.category_menu || search_active() || catalog_query_focused() || !list_current())return false;
    if(message==0x100) {
        if(wparam==13 || wparam==27) {
            if(wparam==27) {s->filter_len=s->filter[0]=s->list_first=0;list_reload(s->list_id,false);}
            s->filter_focus=false;s->filter_consumed=true;
        }
        return true;
    }
    if(message!=0x102 && message!=0x109)return false;
    uint32_t cp=(uint32_t)wparam;
    if(cp>=0xd800 && cp<=0xdbff){s->filter_lead=cp;return true;}
    if(cp>=0xdc00 && cp<=0xdfff) {
        if(!s->filter_lead)return true;
        cp=0x10000+((s->filter_lead-0xd800)<<10)+(cp-0xdc00);
    }
    s->filter_lead=0;
    if(cp==8 && s->filter_len)--s->filter_len;
    else if(cp>=32 && cp<=0x10ffff && s->filter_len+1<COUNT(s->filter))s->filter[s->filter_len++]=cp;
    else return true;
    s->filter[s->filter_len]=0;
    s->list_first=0;s->confirmed=false;s->wrote=false;
    list_reload(s->list_id,false);
    return true;
}
static bool list_scroll(SuiteLayout l,int32_t delta) {
    if(!list_current() || !delta)return false;
    ExtendedState *s=CheatExtendedState;
    const uint32_t rows=list_rows(l),last=s->list_total>rows?s->list_total-rows:0;
    if(s->list_first>last)s->list_first=last;
    else if(delta>0 && s->list_first)--s->list_first;
    else if(delta<0 && s->list_first<last)++s->list_first;
    s->confirmed=false;
    list_reload(s->list_id,false);
    return true;
}
static uint32_t list_selector_hit(SuiteLayout l,uint32_t id,int32_t x,int32_t y) {
    ExtendedState *s=CheatExtendedState;
    const bool batch=id==73 && s->list_field;
    const Rect search=list_row(l,-1);
    if(contains(search,x,y))return x<search.x+search.width-70?ExtendedListSearch:ExtendedListRefresh;
    const uint32_t rows=list_rows(l);
    for(uint32_t i=0;i<rows&&i<s->list_count;i++)
        if(contains(list_row(l,(int32_t)i),x,y))return ExtendedListFirst+i;
    if(contains(list_tools(l,0),x,y))return s->list_first?GrantPrev:Blocked;
    if(contains(list_tools(l,3),x,y))return s->list_first+rows<s->list_total?GrantNext:Blocked;
    if(batch && contains(list_tools(l,1),x,y))return s->list_total?GrantAll:Blocked;
    if(batch && contains(list_tools(l,2),x,y))return s->list_picked?GrantClear:Blocked;
    return Blocked;
}
static bool select_grant_results(void) {
    ExtendedState *s=CheatExtendedState;
    if(!s->filter_len)return grant_mark(CheatEnable,0)>=0;
    const uint32_t total=list_identifier(73,0);
    const WideText query={s->filter,0,s->filter_len,s->filter_len<4?4:s->filter_len};
    if(!total||total>32768)return false;
    for(uint32_t i=1;i<=total;i++) {
        const uint32_t key=list_identifier(73,i);
        if(!key)return false;
        uint32_t buf[88];
        const uint32_t *name=list_name(73,key,buf);
        const uint32_t len=text_length(name);
        const WideText title={name,0,len,len<4?4:len};
        if(CheatSelectorMatches(&title,&query) && grant_mark(CheatEnable,key)<0)return false;
    }
    return true;
}
static bool list_activate(SuiteLayout l,uint32_t hit) {
    if(!list_current())return false;
    ExtendedState *s=CheatExtendedState;
    const uint32_t id=s->list_id;
    ExtendedDraft *d=ext_draft(id);
    if(hit==ExtendedListSearch){s->filter_focus=true;return true;}
    if(hit==GrantPrev || hit==GrantNext)return list_scroll(l,hit==GrantPrev?1:-1);
    if(hit==ExtendedListRefresh) {
        s->wrote=false;
        list_reload(id,false);
        return true;
    }
    if((hit==GrantAll || hit==GrantClear) && id==73 && d->field) {
        const bool ok=hit==GrantAll?select_grant_results():grant_mark(CheatDisable,0)>=0;
        s->wrote=!ok;
        if(!ok)s->result=-1;
        list_reload(id,false);
        return true;
    }
    if(hit<ExtendedListFirst || hit>=ExtendedListFirst+7)return false;
    const uint32_t row=hit-ExtendedListFirst;
    if(row>=s->list_count || row>=list_rows(l))return true;
    const uint32_t index=s->list_positions[row],key=s->list_entries[row];
    bool valid=key && list_identifier(id,index)==key;
    if(valid) {
        uint32_t buf[88];
        valid=list_title_signature(key,list_name(id,key,buf))==s->list_signatures[row];
    }
    if(valid && id==73 && d->field) {
        const int32_t now=grant_mark(CheatRead,key);
        valid=now>=0 && grant_mark(now?CheatDisable:CheatEnable,key)>=0;
    }
    if(valid){d->choice=index;d->value[id==151]=key;d->values_set|=1u<<(id==151);}
    s->wrote=false;s->changed_targets=!valid;
    list_reload(id,false);
    return true;
}
static void list_selector_draw(SuiteLayout l,uint32_t id) {
    ExtendedState *s=CheatExtendedState;
    const ExtendedDraft *d=ext_draft(id);
    const bool batch=id==73 && d->field;
    Rect search=list_row(l,-1);
    search.width-=72;
    surface_button(search,s->filter_len?s->filter:(chinese()?U"名称或拼音筛选":U"Search name or Pinyin"),s->filter_focus,true,true,12);
    surface_button((Rect){search.x+search.width+2,search.y,70,search.height},chinese()?U"刷新":U"Reload",false,true,false,12);
    const uint32_t rows=list_rows(l);
    for(uint32_t i=0;i<rows && i<s->list_count;++i) {
        Rect row=list_row(l,(int32_t)i);
        bool chosen=batch?(s->list_marks&(1u<<i))!=0:s->list_entries[i]==d->value[id==151];
        surface_button(row,U"",chosen,true,true,12);
        if(batch){draw_native_check(row,chosen);row.x+=24;row.width-=24;}
        if(id==151) {
            uint32_t token[20],*t=token;
            *t++='#';copy_count(&t,s->list_entries[i]);*t=0;
            int32_t width=dock_min(100,row.width/3);
            fit_label((Rect){row.x+row.width-width,row.y,width,row.height},token,MutedInk,11,false);
            row.width-=width;
        }
        if(id==73) {
            uint32_t amount[32],*a=amount;
            if(s->grant_quotes[i]<0)copy_text(&a,chinese()?U"待结算":U"At payout");
            else {*a++='~';*a++='$';copy_count(&a,(uint32_t)s->grant_quotes[i]);}
            *a=0;
            const int32_t width=dock_min(112,row.width*2/5);
            nav_text((Rect){row.x+row.width-width,row.y,width,row.height},amount,NULL,AccentInk,11,false);
            row.width-=width;
        }
        fit_label(row,s->list_names[i],Ink,12,true);
    }
    if(!s->list_count)fit_label(list_row(l,0),s->filter_len?(chinese()?U"没有匹配项":U"No matches"):
        (id==73?(chinese()?U"没有可结算的补助":U"No accepted grants"):(chinese()?U"没有可结束的事件":U"No eligible events")),MutedInk,12,true);
    surface_button(list_tools(l,0),U"<",false,s->list_first>0,false,13);
    surface_button(list_tools(l,3),U">",false,s->list_first+rows<s->list_total,false,13);
    if(batch) {
        surface_button(list_tools(l,1),s->filter_len?(chinese()?U"全选":U"All"):(chinese()?U"全选":U"All"),false,s->list_total>0,false,11);
        surface_button(list_tools(l,2),chinese()?U"清空":U"Clear",false,s->list_picked>0,false,11);
    }else{
        Rect middle=list_tools(l,1); middle.width=2*middle.width;
        uint32_t page[40],*out=page;
        copy_count(&out,s->list_count?s->list_first+1:0);*out++='-';
        copy_count(&out,s->list_first+(uint32_t)dock_min(rows,s->list_count));copy_text(&out,U" / ");
        copy_count(&out,s->list_total);*out=0;
        fit_label(middle,page,MutedInk,12,false);
    }
}
