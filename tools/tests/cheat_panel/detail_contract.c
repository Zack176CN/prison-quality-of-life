#include "panel.c"
extern void inject_key(unsigned key,unsigned value);

static Byte viewport_bytes[64], input_bytes[1024], dummy_game[0x5000];
static CatalogUIState catalog;
static ExtendedState drafts;
static uint32_t backend[152][32], nscope, ngroup, nhigh, nsystems;
static CheatRequest submitted;
static uint32_t writes[152][32],fail_action,fail_kind;
static int32_t live_preview=3;
static CheatBalance ledger;
static uint64_t tick_stub(void) { return 10000; }
uint64_t (*const PanelTickCount)(void)=tick_stub;
const uint32_t *CheatGrantName(uint32_t id) {
    return id==11?U"基础建设":id==27?U"基础教育":id==55?U"改造":NULL;
}
static unsigned scoped_id, scoped_field, nenabled;
static bool remaining_rule, interaction_fixture;
static uint32_t course_rates[64], course_choices, grant_available, grant_selected, batch_submits;
static CheatRequest last_batch_preview;
static unsigned live_events, finished_event;
static int32_t suppression_lock;
static const uint32_t *const course_names[64] = {
    [3]=U"基础教育", [17]=U"通识教育", [37]=U"工坊安全"
};
static uint64_t search_pool[6][512];
static bool pool_used[6];

void *CheatSearchAllocate(size_t bytes) {
    if (interaction_fixture && bytes<=sizeof(search_pool[0])) {
        for (unsigned i=0;i<COUNT(search_pool);++i) if (!pool_used[i]) {
            pool_used[i]=true;
            return search_pool[i];
        }
    }
    return NULL;
}
void CheatSearchFree(void *allocation) {
    for (unsigned i=0;i<COUNT(search_pool);++i) if (allocation==search_pool[i]) pool_used[i]=false;
}
void NativeCourseCaption(WideText *out,int32_t type) {
    const uint32_t *name=type>=0 && type<64 ? course_names[type] : NULL;
    const unsigned n=name?text_length(name):0;
    *out=(WideText){name,0,n,n<4?4:n};
}
void FreeCourseCaption(WideText *unused,const uint32_t *characters,uint64_t capacity) {}

const Byte *const Viewport=viewport_bytes, *const Input=input_bytes;
Byte *const Game=dummy_game;
void *const Font=dummy_game;
void *const WindowManager=dummy_game;
const NativeName GameLanguage={.value.inline_text="chinese",.length=7,.capacity=15};
CheatPanelStateValue CheatPanelState;
PanelSession CheatPanelSession;
CatalogUIState *CheatCatalogState=&catalog;
ExtendedState *CheatExtendedState=&drafts;
CheatDockState CheatDock;
AppearanceState CheatAppearance;
CategoryLayout CheatCategoryLayout;
PersonnelUI *CheatPersonnelUI;
ResearchUI *CheatResearchUI;
SearchPreference *CheatSearchPreferences;
CheatSearchStateValue *CheatSelectorSearch;
const uint32_t CheatAvailable=UINT32_MAX;
float MeasureNativeLabel(void *ignored,const WideText *s,float size) {return s->length*size;}
unsigned char StockToolbarMatch(const WideText *name,const WideText *term) {
    for(unsigned i=0;i+term->length<=name->length;++i) {
        unsigned j=0;
        while(j<term->length && name->characters[i+j]==term->characters[j]) ++j;
        if(j==term->length)return 1;
    }
    return 0;
}
// Stable grant IDs are deliberately sparse to distinguish them from row indices.
static int sample_awards[]={100,250,3250};
static int grant_service(const CheatRequest *q) {
    static const unsigned ids[]={11,27,55};
    if(q->mode==6) return q->kind<2?1:-1;
    if(!q->kind && q->mode==CheatRead && q->flags==0x4752414eu) {
        for(unsigned i=0;i<COUNT(ids);++i)
            if(ids[i]==q->amount && (grant_available&(1u<<i)))return sample_awards[i];
        return -1;
    }
    if(!q->kind && q->mode==CheatRead) {
        unsigned n=0;
        for(unsigned i=0;i<COUNT(ids);++i) if(grant_available&(1u<<i)) {
            if (++n==q->amount) return (int)ids[i];
        }
        return !q->amount?(int)n:-1;
    }
    if(!q->kind && q->mode==CheatApply) {
        for(unsigned i=0;i<COUNT(ids);++i)if(ids[i]==q->amount && (grant_available&(1u<<i))){
            grant_available&=~(1u<<i);
            if(ledger.mode!=BalanceLocked)ledger.current+=sample_awards[i];
            submitted=*q;
            return 1;
        }
        return -1;
    }
    if(q->kind!=1) return -1;
    unsigned selection=q->amount?0:grant_available;
    for(unsigned i=0;i<COUNT(ids);++i) if(q->amount==ids[i]) selection=grant_available&(1u<<i);
    if (q->mode==CheatRead) {
        const unsigned mask=selection&grant_selected;
        return ((mask&1)!=0)+((mask&2)!=0)+((mask&4)!=0);
    }
    if(q->mode==CheatEnable) grant_selected|=selection;
    else if(q->mode==CheatDisable) grant_selected&=~selection;
    else if(q->mode==CheatApply && !q->amount) {
        int applied=0;
        for(unsigned i=0;i<COUNT(ids);++i)if(grant_selected&grant_available&(1u<<i)){
            if(ledger.mode!=BalanceLocked)ledger.current+=sample_awards[i];
            ++applied;
        }
        grant_available&=~grant_selected;
        grant_selected=0;
        submitted=*q;
        return applied;
    } else return -1;
    submitted=*q;
    return 1;
}

int32_t RunExtendedCheat(const CheatRequest *q) {
    if(interaction_fixture && q->id==120 && q->kind && q->mode==CheatDisable){
        submitted=*q;
        backend[q->id][q->kind]=backend[120][0];
        return 1;
    }
    if(interaction_fixture && (q->id==144||q->id==145) && q->mode==CheatApply)
        backend[q->id==144?145:144][0]=0;
    if(q->id==27){
        if(q->mode==6)return 1;
        if(q->mode==CheatRead && q->kind==FundsRead && q->target && q->target!=UINT64_MAX) {
            *(CheatBalance *)(uintptr_t)q->target=ledger;
            return 1;
        }
        if(q->mode!=CheatApply && q->mode!=CheatDisable)return -1;
        if(q->mode==CheatDisable)ledger.mode=BalanceFree;
        else if(q->kind==FundsDeposit)ledger.current+=(int32_t)q->amount;
        else if(q->kind==FundsWithdraw)ledger.current-=(int32_t)q->amount;
        else if(q->kind==FundsSet)ledger.current=(int32_t)q->amount;
        else if(q->kind==FundsLock){ledger.mode=BalanceLocked;ledger.target=ledger.current;}
        else if(q->kind==FundsMinimum){
            ledger.mode=BalanceMinimum;ledger.target=(int32_t)q->amount;
            if(ledger.current<ledger.target)ledger.current=ledger.target;
        }else return -1;
        submitted=*q;
        return 1;
    }
    if (interaction_fixture && q->id==151 && q->kind==1) {
        static const unsigned tokens[]={201,307,411}, types[]={5,3,3};
        if (q->mode==6) return 1;
        unsigned n=0;
        for(unsigned i=0;i<COUNT(tokens);++i) if(live_events&(1u<<i)) {
            ++n;
            if(q->mode==CheatRead && q->amount) {
                if(q->flags==1 && q->amount==tokens[i]) return (int)types[i];
                if(!q->flags && q->amount==n) return (int)tokens[i];
            } else if(q->mode==CheatApply && q->amount==tokens[i]) {
                submitted=*q;
                finished_event=q->amount;
                live_events&=~(1u<<i);
                return 1;
            }
        }
        return q->mode==CheatRead && !q->amount && !q->flags ? (int)n : -1;
    }
    if (interaction_fixture && q->id==73) return grant_service(q);
    if (interaction_fixture && ((q->id==66 && q->kind==1) || (q->id==95 && q->kind==2) || (q->id==112 && q->kind==5))) {
        const unsigned choices=q->id==66?4:q->kind;
        if (q->mode==6) return 1;
        if (q->mode==CheatRead) return 0;
        if (q->mode==CheatPreview) last_batch_preview=*q;
        if (!q->flags || q->flags>=(1u<<choices)) return -1;
        if (q->mode==CheatPreview) return 3;
        if (q->mode!=CheatApply) return -1;
        submitted=*q;
        ++batch_submits;
        return 3;
    }
    if (interaction_fixture && q->id==57 && q->mode==6)
        return q->kind<64 && course_names[q->kind] ? 1 : -1;
    if (interaction_fixture && q->id==137 && q->kind==1) {
        if (q->mode==6) return 1;
        if (q->mode==CheatRead && q->flags==UINT32_MAX) {
            for (unsigned i=1;i<64;++i) if (course_rates[i]) return 1;
            return 0;
        }
        if (q->flags>=64 || !course_names[q->flags]) return -1;
        if (q->mode==CheatRead) return (int32_t)course_rates[q->flags];
        if (q->mode!=CheatDisable && (q->mode!=CheatApply || !cheat_valid_rate(q->amount))) return -1;
        submitted=*q;
        course_rates[q->flags]=q->mode==CheatDisable?0:q->amount;
        return 1;
    }
    if (interaction_fixture && q->id==105 && q->kind<2) {
        if (q->mode==6) return 1;
        if (q->mode==CheatRead) return q->kind?suppression_lock:0;
        if (q->mode==CheatPreview) return 3;
        if (q->mode!=CheatApply && (q->mode!=CheatDisable || !q->kind)) return -1;
        if (q->kind) suppression_lock=q->mode==CheatDisable?-1:(int32_t)q->amount;
        submitted=*q;
        return 3;
    }
    if(q->id<27 || q->id>151 || q->kind>=COUNT(backend[0])) return -1;
    if(q->mode==6)return 1;
    if(q->mode==CheatRead && q->id==scoped_id && q->kind==scoped_field) {
        const bool all=q->left==-1 && q->top==-1 && q->right==-1 && q->bottom==-1 && q->target==UINT64_MAX;
        if (!all || !remaining_rule) return -1;
        // A stored 0 is a valid money, grade, risk or suppression lock.
        return q->id==103 || q->id==105 || q->id==110 || q->id==111 ? 0 : 1;
    }
    if(q->mode==CheatRead)return backend[q->id][q->kind];
    if(q->mode==CheatPreview)return live_preview;
    if(q->id==fail_action&&q->kind==fail_kind)return -1;
    ++writes[q->id][q->kind];
    submitted=*q;
    backend[q->id][q->kind]=q->mode==CheatDisable ? (q->id==134 || ext_field(q->id,q->kind)->type==ExtRate?100:0) : q->amount;
    return 1;
}
static uint32_t rowid(uint32_t action,uint32_t field) {
    for(uint32_t i=0;i<COUNT(catalog_entries);++i)
        if(catalog_entries[i].action==action && catalog_entries[i].field==field)return i;
    return UINT32_MAX;
}
static bool fits(Rect outer,Rect inner) {
    return inner.width>0 && inner.height>0 && inner.x>=outer.x && inner.y>=outer.y &&
           inner.x+inner.width<=outer.x+outer.width && inner.y+inner.height<=outer.y+outer.height;
}
static int32_t cx(Rect r){return r.x+r.width/2;}
static int32_t cy(Rect r){return r.y+r.height/2;}
#define VERIFY(x) do{if(!(x))return __LINE__;}while(0)
#include "interaction_contract.inc"

__declspec(dllexport) unsigned detail_count(unsigned i){return i==0?nscope:i==1?ngroup:i==2?COUNT(panel_groups):i==3?nhigh:i==4?nsystems:i==5?nenabled:i==6?course_choices:batch_submits;}
__declspec(dllexport) int verify_details(int width,int height,int wide,int dock_y) {
    for(size_t i=0;i<sizeof(catalog);++i)((Byte*)&catalog)[i]=0;
    for(size_t i=0;i<sizeof(drafts);++i)((Byte*)&drafts)[i]=0;
    *(int*)(viewport_bytes+0x20)=width;*(int*)(viewport_bytes+0x24)=height;
    CheatDock.loaded=true;
    CheatAppearance.loaded=true;CheatAppearance.current=default_appearance;
    catalog.wide=wide!=0;catalog.selected=UINT32_MAX;
    CheatPanelState.inmate=UINT64_MAX;CheatPanelSession.inmate=UINT64_MAX;
    for(unsigned i=0;i<CatalogSystemCount;++i)catalog.remembered[i]=UINT32_MAX;
    for(unsigned id=58;id<152;++id)for(unsigned k=0;k<ext_action(id)->count;++k)
        backend[id][k]=id==134 || ext_field(id,k)->type==ExtRate?100:0;
    Rect entry={40,dock_y,70,28};
    const SuiteLayout l=suite_layout(entry);
    nscope=ngroup=nhigh=nsystems=nenabled=0;
    for(unsigned index=0;index<COUNT(catalog_entries);++index) {
        const CatalogEntry *e=&catalog_entries[index];
        if(e->action<58 || !(ext_action(e->action)->flags&ExtArea))continue;
        // The two prison-wide addiction switches share the same service as per-prisoner rules.
        if(e->action==96 && e->field<2)continue;
        catalog_select(index);
        VERIFY(catalog_current_field(e->action)==e->field && grouped_index(index)<0);
        VERIFY(!extended_scope(e->action) && !extended_can_apply(e->action,false));
        const Rect row=extended_input(l,e->action,1);
        const TextButtons buttons=scope_buttons(row,12);
        for(unsigned i=0;i<3;i++){
            const Rect b=buttons.boxes[i];
            VERIFY(fits(l.detail,b));
            unsigned hit=suite_hit(entry,cx(b),cy(b));
            VERIFY(hit==ExtendedScopeHit+i);
            VERIFY(activate_extended(l,hit) && extended_scope(e->action)==i+1);
            ExtendedDraft *draft=ext_draft(e->action);
            if(i==0){draft->has_point=true;draft->point[0]=2;draft->point[1]=7;draft->point_target=293;}
            if(i==1){draft->has_rectangle=true;draft->rectangle[0]=1;draft->rectangle[1]=2;draft->rectangle[2]=5;draft->rectangle[3]=7;}
            drafts.awaiting=0;refresh_extended(e->action);
            if (e->action==66 && e->field==1 && !draft->choice) {
                const Rect tree=kind_box(l,66,0);
                VERIFY(suite_hit(entry,cx(tree),cy(tree))==BatchKindHit && activate_extended(l,BatchKindHit));
            }
            const CheatRequest q=extended_request(e->action,CheatApply,e->field);
            VERIFY(q.id==e->action && q.kind==e->field);
            VERIFY(i==0?(q.left==2&&q.top==7&&q.right==2&&q.bottom==7&&q.target==293):
                   i==1?(q.left==1&&q.top==2&&q.right==5&&q.bottom==7):(q.left==-1&&q.top==-1&&q.right==-1&&q.bottom==-1));
            if(e->action==65||e->action==66||e->action==67||e->action==113||e->action==114||e->action==131) {
                const Rect apply=equal_button(button_row(l),2,0);
                VERIFY(suite_hit(entry,cx(apply),cy(apply))==ExtendedApply);
                submitted.id=0;
                if(i==2 && (e->flags&CatalogOnce)){
                    VERIFY(activate_extended(l,ExtendedApply) && !submitted.id && drafts.confirmed);
                }
                VERIFY(activate_extended(l,ExtendedApply) && submitted.id==q.id && submitted.kind==q.kind && !drafts.confirmed);
                VERIFY(submitted.left==q.left && submitted.top==q.top && submitted.right==q.right && submitted.bottom==q.bottom);
            }
            ++nscope;
        }
    }
    for(unsigned g=0;g<COUNT(panel_groups);++g) {
        const PanelGroup *group=&panel_groups[g];
        const unsigned first=rowid(group->fields[0].action,group->fields[0].field);
        VERIFY(first!=UINT32_MAX);
        catalog_select(first);
        VERIFY(grouped_current()==(int)g);
        for(unsigned i=0;i<group->count;++i){
            const uint32_t *unit=group->fields[i].action==134 ? U"%" : U"×";
            Rect r=group->mode==GroupChecks ? group_row(l,g,i) : numeric_field_rect(group_input(l,g,i),unit);
            VERIFY(fits(l.detail,r));
            unsigned hit=suite_hit(entry,cx(r),cy(r));
            VERIFY(hit==GroupFieldHit+i);
            VERIFY(grouped_activate(hit));
            if(group->mode!=GroupChecks){
                inject_key('0'+i+2,1);VERIFY(grouped_keys());inject_key('0'+i+2,0);
                VERIFY(group_draft(g)->values[i]==(group->fields[i].action==134 ? 1u : 100u)*(i+2));
                if(group->mode==GroupCheckedNumbers) {
                    Rect label=group_row(l,g,i);
                    VERIFY(suite_hit(entry,label.x+8,label.y+3)==GroupCheckHit+i);
                    VERIFY(group_draft(g)->mask&(1u<<i));
                    VERIFY(grouped_activate(GroupCheckHit+i) && !(group_draft(g)->mask&(1u<<i)));
                    VERIFY(grouped_activate(GroupCheckHit+i) && (group_draft(g)->mask&(1u<<i)));
                }
                SuiteLayout compact=l;
                compact.detail.height=160;
                const Rect short_input=numeric_field_rect(group_input(compact,g,i),unit);
                VERIFY(fits(compact.detail,short_input));
                VERIFY(grouped_hit(compact,short_input.x+short_input.width-1,short_input.y)==GroupFieldHit+i);
            }
            ++ngroup;
        }
        const Rect apply=equal_button(button_row(l),2,0);
        VERIFY(suite_hit(entry,cx(apply),cy(apply))==GroupApply);
        VERIFY(grouped_activate(GroupApply));
        for(unsigned i=0;i<group->count;++i) {
            const GroupField f=group->fields[i];
            VERIFY(backend[f.action][f.field]==(group->mode==GroupChecks?1:(f.action==134?1u:100u)*(i+2)));
        }
        if(group->mode==GroupNumbers) {
            for(unsigned i=0;i<group->count;++i) suite_activate(GroupCancelField+i);
        } else suite_activate(GroupCancel);
        for(unsigned i=0;i<group->count;++i) {
            const GroupField f=group->fields[i];
            VERIFY(backend[f.action][f.field]==(ext_field(f.action,f.field)->type==ExtRate || f.action==134 ? 100 : 0));
            VERIFY(!catalog_entry_active(rowid(f.action,f.field)));
        }
    }
    for(unsigned kind=0;kind<3;++kind) {
        const unsigned index=rowid(134,kind);
        VERIFY(index!=UINT32_MAX);
        catalog_select(index);
        const int g=grouped_current();
        VERIFY(g>=0 && catalog_current_field(134)==kind);
        const Rect input=numeric_field_rect(group_input(l,g,kind),U"%"),row=group_row(l,g,kind);
        const Rect apply=equal_button(button_row(l),2,0),restore={row.x+row.width-70,row.y,70,group_header_height(row)};
        VERIFY(suite_hit(entry,cx(restore),cy(restore))==Blocked && !group_dirty(index));
        VERIFY(!catalog_entry_active(index));
        for(unsigned n=0;n<2;++n) {
            VERIFY(suite_hit(entry,cx(input),cy(input))==GroupFieldHit+kind && grouped_activate(GroupFieldHit+kind));
            const char *digits=n?"0":"200";
            for(const char *d=digits;*d;++d) {
                inject_key(*d,1);VERIFY(grouped_keys());inject_key(*d,0);
            }
            VERIFY(suite_hit(entry,cx(apply),cy(apply))==GroupApply && grouped_activate(GroupApply));
            VERIFY(submitted.id==134 && submitted.kind==kind && submitted.amount==(n?0:200) && catalog_entry_active(index));
        }
        VERIFY(suite_hit(entry,cx(restore),cy(restore))==GroupCancelField+kind && grouped_activate(GroupCancelField+kind));
        VERIFY(backend[134][kind]==100 && !catalog_entry_active(index));
    }
    // Keep one rule outside the most recently removed area or selected prisoner.
    static const unsigned scoped_actions[]={67,96,103,105,106,107,108,110,111,114,131};
    for (unsigned a=0;a<COUNT(scoped_actions);++a) {
        scoped_id=scoped_actions[a];
        for (scoped_field=0;scoped_field<ext_action(scoped_id)->count;++scoped_field) {
            const unsigned index=rowid(scoped_id,scoped_field);
            VERIFY(index!=UINT32_MAX);
            if (catalog_entries[index].flags & CatalogOnce) continue;
            catalog_select(index);
            ExtendedDraft *draft=ext_draft(scoped_id);
            const bool area_rule=(ext_action(scoped_id)->flags&ExtArea) && !(scoped_id==96 && scoped_field<2);
            for (unsigned scope=PointScope;scope<=RectangleScope;++scope) {
                if (area_rule) {
                    draft->scope=scope; draft->has_point=draft->has_rectangle=true;
                    draft->point_target=293; draft->point[0]=2; draft->point[1]=7;
                    draft->rectangle[0]=1; draft->rectangle[1]=2; draft->rectangle[2]=4; draft->rectangle[3]=5;
                    const CheatRequest local=extended_request(scoped_id,CheatRead,scoped_field);
                    VERIFY(local.left!=-1 && RunExtendedCheat(&local)==-1);
                }
                remaining_rule=true;
                enabled_invalidate();
                VERIFY(enabled_cached_active(index));
                catalog_select(rowid(65,0)); // Check the saved draft as well as the current one.
                enabled_invalidate();
                VERIFY(enabled_cached_active(index));
                remaining_rule=false;
                enabled_invalidate();
                VERIFY(!enabled_cached_active(index));
                catalog_select(index);
                draft=ext_draft(scoped_id);
            }
            ++nenabled;
        }
    }
    scoped_id=0;
    int interaction_error=check_interactions();
    if (interaction_error) return 1000+interaction_error;
    const unsigned area=rowid(65,2),map=1,farm=7;
    if(area!=UINT32_MAX) {
        catalog_select(area);ext_draft(65)->scope=RectangleScope;
        ext_draft(65)->rectangle[2]=17;ext_draft(65)->has_rectangle=true;
        catalog_select_system(farm);catalog_select_system(map);
        VERIFY(catalog.selected==area && extended_scope(65)==RectangleScope && ext_draft(65)->rectangle[2]==17);
    }
    for(unsigned sys=0;sys<CatalogSystemCount;++sys) {
        VERIFY(catalog_activate(CatalogCategoryHit+sys));
        VERIFY(catalog.category==sys);
        uint32_t ids[CatalogEntryCapacity];
        const unsigned n=catalog_results(ids);
        VERIFY(n && catalog_entries[ids[0]].category==sys);
        ++nsystems;
    }
    CheatPanelState.open=true;
    uint32_t ids[CatalogEntryCapacity];
    const SuiteLayout actual=suite_layout(entry_box());
    catalog.length=0;catalog.cache_valid=false;catalog.query_focus=true;
    VERIFY(catalog_capture(0x102,'e'));
    const unsigned hits=catalog_results(ids), rows=catalog_page_rows(actual);
    unsigned high_page=0;
    VERIFY(hits>rows && rows>0);
    *catalog_first()=0; catalog.reveal_entry=false;
    for(unsigned i=0;i<hits;++i) if(ids[i]>255) {high_page=(i/rows)*rows;break;}
    VERIFY(high_page>0);
    while(*catalog_first()<high_page) {
        const Rect next=catalog_page_rect(actual,2);
        VERIFY(catalog_hit(actual,cx(next),cy(next))==CatalogNextHit);
        VERIFY(catalog_activate(CatalogNextHit));
    }
    VERIFY(*catalog_first()==high_page && catalog_activate(CatalogPreviousHit) && *catalog_first()==high_page-rows);
    VERIFY(catalog_activate(CatalogNextHit) && *catalog_first()==high_page);
    for(unsigned j=0;j<rows && j+high_page<hits;++j) if(ids[j+high_page]>255) {
        const Rect cell=catalog_list_row(actual,j);
        const unsigned hit=catalog_hit(actual,cx(cell),cy(cell));
        VERIFY(hit==CatalogEntryHit+ids[j+high_page] && catalog_activate(hit) && catalog.selected==ids[j+high_page]);
        break;
    }
    for(unsigned i=256;i<COUNT(catalog_entries);++i) {
        catalog.length=0; catalog.cache_valid=false; catalog.query_focus=true;
        for(const uint32_t *ch=catalog_entries[i].title.chinese;*ch;++ch) VERIFY(catalog_capture(0x102,*ch));
        const unsigned size=catalog_results(ids);
        bool found=false;
        for(unsigned j=0;j<size;++j) if(ids[j]==i)found=true;
        VERIFY(found);
        VERIFY(catalog_activate(CatalogEntryHit+i) && catalog.selected==i);
        ++nhigh;
    }
    VERIFY(nhigh>0);
    return 0;
}
