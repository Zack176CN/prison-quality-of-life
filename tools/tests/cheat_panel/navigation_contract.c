#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#define COUNT(a) (sizeof(a)/sizeof((a)[0]))
typedef struct { int32_t x,y,width,height; } Rect;
typedef struct { uint32_t english[56],chinese[24]; } Caption;
typedef struct { Rect panel,list,detail,systems; int32_t row_height; } SuiteLayout;
typedef uint32_t ActionDraft,ExtendedDraft,FundsDraft,CheatSelectionSnapshot;
enum {NumberIdle,NoHit=0,Blocked=255,NavHideContext=1,NavHideMoney=2};
static struct {bool category_menu;} CheatPanelSession;
static struct {uint32_t action,field;} CheatPanelState;

#include "catalog_model.inc"
static bool catalog_matches(uint32_t i){return st.length || catalog_entries[i].category==st.category;}
static void catalog_save(void){}
static void catalog_select(uint32_t i){
    const uint32_t category=catalog_entries[i].category;
    if(st.category!=category)st.cache_valid=false;
    st.category=category;st.choose_result=false;st.selected=i;st.remembered[category]=i;
    CheatPanelState.action=catalog_entries[i].action;
    CheatPanelSession.category_menu=false;
}
static unsigned test_mode,save_fail,profile_present,no_seed;
static NavProfile persisted;
static bool catalog_entry_active(uint32_t i){return test_mode?i==7||i==9:i%3==0;}
static bool catalog_direct_match(uint32_t i){return st.query[0]=='!' || (st.query[0]=='m' && i==7);}
static int32_t context_rank(uint32_t i){return i==5?3:i==0?1:0;}
static void context_refresh(void){}
static void reset_entry_transients(void){}
static Rect entry_box(void){return (Rect){0};}
static SuiteLayout suite_layout(Rect e){
    return (SuiteLayout){{0,0,628,337},{10,48,203,277},{226,47,391,279},{0},22};
}
static bool read_profile_record(const uint16_t *path,void *record,uint32_t n) {
    if(!profile_present || n!=sizeof(persisted))return false;
    for(unsigned i=0;i<n;++i)((uint8_t*)record)[i]=((uint8_t*)&persisted)[i];
    return true;
}
static bool write_profile_record(const uint16_t *path,const void *record,uint32_t n) {
    if(save_fail || n!=sizeof(persisted))return false;
    profile_present=1;
    for(unsigned i=0;i<n;++i)((uint8_t*)&persisted)[i]=((const uint8_t*)record)[i];
    return true;
}
static int32_t CheatLogisticsChoice(unsigned id,int32_t previous,int32_t direction,uint32_t *out,unsigned n) {
    if(!direction)return previous==374 && !no_seed ? previous : -1;
    if(previous<0)return 372;
    if(previous==372 && !no_seed)return 374;
    return 372;
}

#include "catalog_functions.inc"

#define CHECK(x) do { if (!(x)) return __LINE__; } while (0)
static bool inside(Rect outer,Rect inner) {
    return inner.width>0 && inner.height>0 && inner.x>=outer.x && inner.y>=outer.y &&
           inner.x+inner.width<=outer.x+outer.width && inner.y+inner.height<=outer.y+outer.height;
}
static bool overlaps(Rect a,Rect b) {
    return a.x<b.x+b.width && b.x<a.x+a.width && a.y<b.y+b.height && b.y<a.y+a.height;
}
__declspec(dllexport) int run(void) {
    static uint32_t ids[CatalogEntryCapacity];
    CHECK(CatalogSystemCount==23 && CatalogEntryCapacity>=208);
    for(unsigned i=0;i<CatalogSystemCount;i++)st.remembered[i]=UINT32_MAX;
    for(unsigned i=0;i<CatalogSystemCount;i++) {
        st.length=3; catalog_select_system(i); CHECK(st.length==0 && st.category==i);
        unsigned n=catalog_results(ids);
        if(n)CHECK(st.selected<COUNT(catalog_entries) && catalog_entries[st.selected].category==i);
        else CHECK(st.selected==UINT32_MAX && !CheatPanelState.action);
    }
    CHECK(st.sequence_count==EXPECTED_ROWS);
    CHECK(catalog_seed_option(&catalog_entries[44],372)==374);
    CHECK(catalog_seed_option(&catalog_entries[44],373)==374);
    CHECK(catalog_seed_option(&catalog_entries[44],374)==374);
    no_seed=1;
    CHECK(catalog_seed_option(&catalog_entries[44],426)==UINT32_MAX);
    #ifdef REGISTERED
    CHECK(COUNT(catalog_sections)==60 && st.sequence_count==228);
    for(unsigned i=0;i<COUNT(catalog_entries);++i) {
        CHECK(st.section[i]<COUNT(catalog_sections));
        CHECK(catalog_sections[st.section[i]].category==catalog_entries[i].category);
        CHECK(favorite_key(i)!=0);
        for(unsigned j=0;j<i;++j)CHECK(favorite_key(i)!=favorite_key(j));
    }
    for(unsigned i=0;i<COUNT(catalog_sections);++i){
        catalog_select_system(catalog_sections[i].category);
        CHECK(catalog_jump(i));
        CHECK(st.selected==catalog_sections[i].items[0]);
        const uint32_t origin=st.selected,offset=*catalog_first();
        st.jump_section=catalog_visible_section(catalog_results(NULL),offset,5);
        CHECK(st.jump_section==i);
        for(uint32_t slot=0;slot<2;++slot){
            st.section_menu=CheatPanelSession.category_menu=true;
            uint32_t dst=catalog_related_target(slot);
            CHECK(dst<COUNT(catalog_entries) && dst!=origin);
            CHECK(catalog_follow(slot) && st.selected==dst && !CheatPanelSession.category_menu);
            CHECK(!catalog_follow(2));
            st.section_menu=CheatPanelSession.category_menu=true;
            CHECK(catalog_follow(2) && st.selected==origin && *catalog_first()==offset && !st.history_count);
            CHECK(!catalog_follow(2));
        }
    }
    for(unsigned i=0;i<COUNT(catalog_entries);++i) {
        catalog_select(i);
        st.jump_section=st.section[i];
        const unsigned a=catalog_related_target(0),b=catalog_related_target(1);
        CHECK(a!=b && a<COUNT(catalog_entries) && b<COUNT(catalog_entries));
        CHECK(catalog_entries[a].category!=st.category || catalog_entries[b].category!=st.category);
    }
    catalog_select(141);
    for(unsigned i=0;i<16;++i) {
        st.section_menu=CheatPanelSession.category_menu=true;
        st.jump_section=st.section[st.selected];
        CHECK(catalog_follow(0));
        CHECK(st.selected==(i%2?141:41));
        CHECK(st.history_count<=COUNT(st.history));
    }
    for(unsigned i=0;i<COUNT(st.history);++i){
        st.section_menu=CheatPanelSession.category_menu=true;
        CHECK(catalog_follow(2) && st.selected==(i%2?141:41));
    }
    CHECK(!st.history_count);
    for(unsigned i=0;i<COUNT(catalog_sections);++i){
        CHECK(catalog_relations[i][0]!=catalog_relations[i][1]);
    }
    #endif
    load_navigation(&st.profile);
    catalog_select_system(0);
    catalog_choose(7);
    catalog_favorite();
    CHECK(catalog_is_favorite(7) && !catalog_is_favorite(6));
    save_fail=1;
    catalog_favorite();CHECK(st.favorite_error && catalog_is_favorite(7));
    save_fail=0;
    load_navigation(&st.profile);
    catalog_change_tab(NavFavorites);
    CHECK(!catalog_detail_ready() && catalog_results(ids)==1 && ids[0]==7);
    CHECK(catalog_key(13) && catalog_detail_ready() && st.selected==7);
    catalog_favorite();CHECK(!catalog_detail_ready() && catalog_results(ids)==0);
    catalog_change_tab(NavContext);
    CHECK(catalog_results(ids)==2 && ids[0]==5 && ids[1]==0);
    navigation_settings_open();
    navigation_settings_toggle(NavHideContext|NavHideMoney);
    CHECK(navigation_settings_apply() && catalog_tabs()==3 && st.tab==NavOrdinary);
    CHECK(!catalog_money_visible(suite_layout(entry_box())));
    navigation_settings_toggle(navigation_settings_flags());CHECK(navigation_settings_apply());
    persisted.magic=0;load_navigation(&st.profile);
    CHECK(!catalog_is_favorite(7)&&st.profile.magic==NavRecordMagic);
    for(unsigned i=1;i<40;i++)catalog_choose(i);
    catalog_change_tab(NavRecent);
    CHECK(catalog_results(ids)==16 && ids[0]==39 && ids[15]==24);
    catalog_change_tab(NavOrdinary);
    st.length=1;st.query[0]='!';st.cache_valid=false;st.choose_result=true;
    CHECK(catalog_results(ids)==COUNT(catalog_entries));
    catalog_move_rows(999);
    CHECK(st.search_first==COUNT(catalog_entries)-catalog_page_rows(suite_layout(entry_box())));
    catalog_move_rows(-999);CHECK(!st.search_first);
    CHECK(catalog_key(0x23) && st.cursor==COUNT(catalog_entries)-1);
    CHECK(catalog_key(0x24) && st.cursor==0);
    st.query[0]='m';st.cache_valid=false;
    CHECK(catalog_results(ids)>0 && ids[0]==7 && !catalog_detail_ready());
    CHECK(catalog_key(13) && st.selected==7 && catalog_detail_ready());
    st.length=1;st.query[0]=0;st.cache_valid=false;
    unsigned all=catalog_results(ids);CHECK(all==EXPECTED_ROWS && COUNT(catalog_entries)==EXPECTED_RECORDS);
#ifdef LARGER_CATALOG
    CHECK(COUNT(panel_groups)>=28 && all>255 && ids[all-1]>255);
#if FAKE_GROUPS
    CHECK(grouped_index(COUNT(catalog_entries)-1)==(int)COUNT(panel_groups)-1);
#endif
    st.selected=ids[all-1];st.reveal_entry=true;
    CHECK(catalog_position(ids,all,5)==(all-1)/5*5 && *catalog_first()>255);
#endif
    st.reveal_entry=true;st.selected=ids[all-1];
    CHECK(catalog_position(ids,all,5)==(all-1)/5*5);
    test_mode=1;st.active_only=true;
    CHECK(enabled_entries()==1 && st.enabled_cache[0]==7);
    const int g=grouped_index(7);
    CHECK(g>=0 && st.group_live[g]==2 && st.group_total[g]==4 && !st.enabled_flags[6]);
    test_mode=0;st.enabled_valid=false;
    uint32_t expected=0;
    for(uint32_t i=0;i<COUNT(catalog_entries);i+=3) {
        bool duplicate=false;
        for(uint32_t j=0;j<i;j+=3)if(grouped_same(i,j))duplicate=true;
        if(!duplicate)++expected;
    }
    CHECK(enabled_entries()==expected);
    CHECK(st.enabled_cache[st.enabled_count-1]<COUNT(catalog_entries));
    for(int w=320;w<=848;w+=24)for(int h=218;h<=406;h+=7) {
        SuiteLayout l={{10,10,w,h},{20,58,w*35/100-16,h-60},{w*35/100+17,57,w-w*35/100-18,h-58},{17,58,105,h-60},h<350?22:26};
        Rect menu=catalog_menu_rect(l);
        for(unsigned i=0;i<CatalogSystemCount;i++) {
            CHECK(inside(menu,catalog_menu_entry(l,i)));
            for(unsigned j=0;j<i;j++)CHECK(!overlaps(catalog_menu_entry(l,i),catalog_menu_entry(l,j)));
        }
        st.system_first=0;st.reveal_system=true; st.category=22;
        unsigned first=catalog_system_first(l), rows=catalog_system_rows(l);
        CHECK(first+rows==23);
        catalog_scroll_systems(l,false,23);CHECK(!st.system_first);
        catalog_scroll_systems(l,true,123);CHECK(st.system_first==23-rows);
        for(unsigned i=0;i<rows;i++){
            Rect row=catalog_system_rect(l,i);CHECK(inside(l.systems,row));
            CHECK(!overlaps(row,catalog_system_arrow(l,false)) && !overlaps(row,catalog_system_arrow(l,true)));
        }
        for(int enabled=0;enabled<2;enabled++){
            st.active_only=enabled;
            unsigned nr=catalog_page_rows(l);CHECK(nr);
            CHECK(inside(l.panel,catalog_query_rect(l)) && inside(l.panel,catalog_favorite_rect(l)));
            CHECK(!overlaps(catalog_favorite_rect(l),catalog_query_rect(l)));
            CHECK(!overlaps(catalog_mode_rect(l),catalog_favorite_rect(l)));
            CHECK(!overlaps(catalog_tabs_rect(l),catalog_page_rect(l,1)));
            if(catalog_money_visible(l))CHECK(!overlaps(catalog_quick_funds(l,0),catalog_page_rect(l,0)));
            for(unsigned j=0;j<6;++j){
                Rect cell=catalog_jump_cell(l,j,6);
                CHECK(inside(catalog_jump_box(l),cell));
                for(unsigned k=0;k<3;++k){
                    Rect link=catalog_link_cell(l,k);
                    CHECK(inside(catalog_jump_box(l),link) && !overlaps(cell,link));
                    for(unsigned t=0;t<k;++t)CHECK(!overlaps(catalog_link_cell(l,t),link));
                }
            }
            for(unsigned i=0;i<nr;i++){
                Rect row=catalog_list_row(l,i);
                CHECK(inside(l.list,row) && !overlaps(row,catalog_page_rect(l,0)));
                if(enabled && catalog_enabled_height(l))CHECK(!overlaps(row,enabled_nav(l,0)) && !overlaps(row,enabled_row(l,0)));
            }
            if(enabled && catalog_enabled_height(l)){
                CHECK(inside(l.list,enabled_row(l,0)) && inside(l.list,enabled_nav(l,2)));
                CHECK(!overlaps(enabled_nav(l,2),enabled_row(l,0)));
            }
        }
    }
    return 0;
}
