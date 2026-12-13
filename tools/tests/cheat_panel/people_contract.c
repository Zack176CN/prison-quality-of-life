/* Link to real people, research and course code. Only the stock engine is stubbed. */
#include "detail_contract.c"
#include "../cheat_persistence/persistence.h"
/* In-memory property table with the same key/value contract as the engine.
   All save/load callbacks below are compiled from the production sources. */
typedef struct { Byte records[512][0x28]; uint32_t count; } TestSave;
static TestSave old_save, updated_save, empty_save;
const Byte *FindSaveProperty(void *root,const QolSaveKey *key) {
    TestSave *save=root;
    if(!root || key->length>=16) return NULL;
    for(unsigned i=0;i<save->count;++i) {
        unsigned k=0;
        while(k<key->length && save->records[i][k]==key->data.small[k]) ++k;
        if(k==key->length && !save->records[i][k]) return save->records[i];
    }
    return NULL;
}
Byte *InsertSaveProperty(void *root,const QolSaveKey *key) {
    TestSave *save=root;
    const Byte *before=FindSaveProperty(root,key);
    if(before) return (Byte *)before;
    if(!save || save->count>=512 || key->length>=16) return NULL;
    Byte *p=save->records[save->count++];
    for(unsigned k=0;k<key->length;++k) p[k]=key->data.small[k];
    return p;
}
void SavePersonnelSettings(Byte *,void *), LoadPersonnelSettings(Byte *,void *), BindPersonnelSettings(Byte *);
void SavePeopleSettings(Byte *,void *), LoadPeopleSettings(Byte *,void *), BindPeopleSettings(Byte *);
void SaveResearchSettings(Byte *,void *), LoadResearchSettings(Byte *,void *);
uint64_t CheatConstructionSettings[8];
static Byte world[0x5100], actor[2][0x1100], needs[2][0x60], food[2][0x50], table[0x180];
static Byte class_room[0x80];
const Byte *NativeActorRoom(const Byte *person) { return person==actor[0]?class_room:NULL; }
bool NativeIsAttending(const Byte *course,const Byte *person) { return true; }
enum { Population = 512 };
static Byte *objects[Population], *lists[2][2], present[Population]={1,1}, crowd[Population-2][0x320];
static Byte arena[65536];
static unsigned resolved;
static size_t cursor;
void *PeopleAllocate(size_t bytes) {
    size_t base=cursor;
    cursor=(cursor+bytes+15)&~(size_t)15;
    return cursor>sizeof(arena)?NULL:arena+base;
}
void PeopleFree(void *p) {}
void *RulesAllocate(size_t bytes) { return PeopleAllocate(bytes); }
void RulesFree(void *p) {}
const int32_t CourseDefinitionCount=48, NeedDefinitionCount=40, ObjectDefinitionCount=0;
const Byte *const ObjectDefinitions=NULL;
uint64_t CheatPeopleEpoch=1;
PeopleBatchState *CheatPeopleState;
uint64_t CheatPersonnelState[11], CheatRules[20], *CheatPersonalRules, *InmateTerms;
int32_t CheatPersonnel(const CheatRequest *request);
int32_t CheatPeopleRule(const CheatRequest *request);
int32_t CheatPeopleApplyRule(const CheatRequest *request) { return CheatPeopleRule(request); }
int32_t CheatConstruction(const CheatRequest *request);
int32_t RunCheat(const CheatRequest *request) { return request->id==7?CheatConstruction(request):CheatPersonnel(request); }
bool CheatAreaStartSelection(const CheatRequest *r,uint32_t scope) { return scope<=2; }
#define FIELD(t,p,k) (*(t *)((p)+(k)))
Byte *ResolvePeopleObject(Byte *w,const uint64_t *h) {
    ++resolved;
    unsigned slot=(unsigned)(*h>>32);
    return slot<Population && present[slot] && FIELD(uint64_t,objects[slot],0x38)==*h?objects[slot]:NULL;
}
static Byte *lookup(Byte *a) { return needs[a==actor[1]]; }
static Byte research[20][0x80];
Byte *ResearchTable=research[0];
int32_t ResearchCount=16;
uint64_t CheatResearchSettings[4];
void AdvanceResearch(void *u,int id,float dt) {
    if(id>0 && id<ResearchCount && dt>0) FIELD(float,research[id],0x70)=1;
}
static void enter(unsigned id,unsigned kind) {
    for(unsigned i=0;i<COUNT(catalog_entries);++i)
        if(catalog_entries[i].action==id && catalog_entries[i].kind==kind) {
            catalog.selected=i; CheatPanelState.action=id;
            return;
        }
}
static void init_people(void) {
    interaction_fixture=true;
    CheatPanelState.open=true;
    CheatPanelState.world=world;
    CheatDock.loaded=true;
    CheatAppearance.loaded=true;
    CheatAppearance.current=default_appearance;
    FIELD(Byte *,dummy_game,0x198)=world;
    FIELD(Byte *,dummy_game,0xf78)=world;
    FIELD(Byte *,world,0x48e8)=world;
    FIELD(int,world,0x60)=128;
    FIELD(int,world,0x64)=128;
    FIELD(int,world,0x44b4)=2;
    FIELD(Byte **,world,0x44b8)=objects;
    FIELD(Byte *,world,0x44c0)=present;
    FIELD(void *,table,0x158)=lookup;
    for(unsigned i=0;i<2;++i) {
        objects[i]=actor[i];
        FIELD(Byte *,actor[i],0)=table;
        FIELD(uint64_t,actor[i],0x38)=1+((uint64_t)i<<32);
        FIELD(int,actor[i],0x40)=0x6d;
        FIELD(float,actor[i],0x48)=(float)(i+3);
        FIELD(float,actor[i],0x4c)=(float)3;
        FIELD(float,actor[i],0xd4c)=10+i;
        FIELD(float,actor[i],0xd54)=4+i;
        FIELD(int,actor[i],0xa34)=i+1;
        FIELD(Byte *,needs[i],0x20)=actor[i];
        FIELD(Byte **,needs[i],0x28)=lists[i];
        FIELD(int,needs[i],0x34)=2;
        lists[i][1]=food[i]; FIELD(int,food[i],0x20)=4; FIELD(float,food[i],0x30)=7;
    }
    for(unsigned i=1;i<16;++i) {
        FIELD(int,research[i],0x58)=100;
        FIELD(int,research[i],0x74)=-1;
        research[i][0x6c]=i<5;
    }
    FIELD(int,research[4],0x44)=9;
}
static void restore_people(TestSave *save) {
    ++CheatPeopleEpoch;
    LoadPersonnelSettings(world,save);
    LoadPeopleSettings(world,save);
    LoadResearchSettings(world,save);
    BindPersonnelSettings(world);
    BindPeopleSettings(world);
    personnel_ui_reset();
    research_ui_reset();
}
__declspec(dllexport) int verify_people(void) {
    init_people();
    FIELD(int,viewport_bytes,0x20)=480;
    FIELD(int,viewport_bytes,0x24)=420;
    uint32_t passed[2][21]={0};
    for(uint32_t i=0;i<2;++i){
        FIELD(Byte*,actor[i],0xe50)=actor[i]; FIELD(Byte*,actor[i],0xe60)=world;
        FIELD(uint32_t*,actor[i],0xe90)=passed[i]; FIELD(uint32_t*,actor[i],0xe98)=passed[i]+21;
    }
    passed[0][1]=passed[0][20]=passed[1][1]=1;
    CheatRequest qp={112,CheatRead,0,UINT32_MAX,-1,-1,-1,-1,UINT64_MAX};
    VERIFY(CheatPeopleRule(&qp)==2);
    qp.kind=5; qp.flags=17; VERIFY(CheatPeopleRule(&qp)==1);
    qp.left=qp.right=4;qp.top=qp.bottom=3;VERIFY(CheatPeopleRule(&qp)==0);
    qp.mode=CheatPreview;qp.amount=0;VERIFY(CheatPeopleRule(&qp)==1 && !passed[1][20]);
    qp.mode=CheatRead;qp.amount=UINT32_MAX;FIELD(uint32_t*,actor[1],0xe98)=passed[1]+20;VERIFY(CheatPeopleRule(&qp)<0);
    PeopleSample snap;
    CheatRequest check={112,CheatPreview,5,0,-1,-1,-1,-1,UINT64_MAX};
    VERIFY(CheatPeopleSnapshot(&check,&snap)<0);
    FIELD(uint32_t*,actor[1],0xe98)=passed[1]+21;
    VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.eligible==2 && snap.held[0]==2 && snap.held[4]==1);
    check.id=90;check.kind=0;check.amount=100;
    FIELD(float,actor[1],0x68)=0.25f;
    VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.low==75 && snap.high==100 && snap.eligible==2);
    FIELD(float,actor[1],0x68)=0.0f;
    check.id=97;FIELD(float,world,0x2064)=42.0f;
    VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.low==42);
    check.id=96;check.kind=2;VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && !snap.personal && !snap.global);
    check.id=103;check.kind=0;
    FIELD(float,actor[0],0xaac)=33.25f;FIELD(float,actor[1],0xaac)=175.0f;
    VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.total==208.25 && snap.change==-8.25);
    check.kind=2; VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.change==-100 && snap.total==208.25);
    check.mode=CheatApply; VERIFY(CheatPeopleSnapshot(&check,&snap)<0 && CheatPeopleRule(&check)==1);
    check.mode=CheatPreview; VERIFY(CheatPeopleSnapshot(&check,&snap)==1 && snap.total==108.25 && snap.change==0);
    Byte program[0xa0]={0};Byte *programs[]={program};uint64_t students[]={1,UINT64_C(0x100000001)};
    FIELD(Byte**,world,0x2370)=programs; FIELD(int,world,0x237c)=1;
    FIELD(int,program,0x30)=27; FIELD(int,program,0x34)=1; FIELD(float,program,0x58)=0.3f;program[0x5c]=1;
    FIELD(uint64_t*,program,0x88)=students;FIELD(int,program,0x94)=2;
    uint32_t class_id=27;
    VERIFY(CheatPeopleCourses(&class_id,1,CheatPreview,1)==1 && CheatPeopleCourses(&class_id,1,CheatPreview,0)==2);
    FIELD(int,class_room,0x30)=12;VERIFY(CheatPeopleCourses(&class_id,1,CheatPreview,1)==0 && program[0x5c]);
    FIELD(int,world,0x237c)=0;FIELD(Byte**,world,0x2370)=NULL;
    enter(14,0);
    PersonnelPage *p=personnel_page();
    VERIFY(p && !p->hold && !personnel_status(p,14).apply);
    personnel_ui_activate(4082);
    VERIFY(p->scope==3 && CheatPeopleCount(2)==2);
    personnel_ui_activate(4081);
    VERIFY(CheatPersonnelUI->pending && p->scope==3);
    VERIFY(personnel_ui_selection_complete(4) && p->scope==3 && CheatPeopleCount(2)==2);
    CheatRequest empty={.amount=2,.kind=0,.left=100,.top=100,.right=101,.bottom=101,.target=UINT64_MAX};
    VERIFY(CheatCommitPeopleSelection(&empty,2)<0 && CheatPeopleCount(2)==2);
    p->needs=16;
    personnel_ui_activate(4092);
    p->hours=721;
    VERIFY(!personnel_status(p,14).apply);
    p->hours=3;
    personnel_ui_activate(4070);
    VERIFY(FIELD(float,food[0],0x30)==0 && personnel_status(p,14).minutes==180);
    FIELD(double,world,0x80)=17.5;
    FIELD(float,food[0],0x30)=9;
    personnel_ui_activate(4092);
    personnel_ui_activate(4070);
    VERIFY(FIELD(float,food[0],0x30)==0 && personnel_status(p,14).minutes==163);
    VERIFY(CheatPersonnelUI->outcome[2]==PeopleOnce && p->result==2);
    personnel_ui_activate(4071);
    VERIFY(!personnel_status(p,14).remove);
    /* One member has a timer and one does not. Release exactly one. */
    PeopleSelectionRequest one={2,1,0,CheatApply,3,3,3,3,1};
    VERIFY(CheatSelectPeople(&one)==1);
    personnel_ui_activate(4092); personnel_ui_activate(4070);
    personnel_ui_activate(4082);
    VERIFY(personnel_status(p,14).selected==2 && personnel_status(p,14).removable==1);
    personnel_ui_activate(4071);
    VERIFY(p->result==1 && !personnel_status(p,14).remove);
    enter(19,0); p=personnel_page(); personnel_ui_activate(4082);
    personnel_ui_activate(4050); personnel_ui_activate(4070);
    VERIFY(personnel_status(p,19).removable==2);
    personnel_ui_activate(4071); VERIFY(!personnel_status(p,19).remove);
    one.slot=4; VERIFY(CheatSelectPeople(&one)==1);
    personnel_ui_activate(4070); personnel_ui_activate(4082);
    VERIFY(personnel_status(p,19).removable==1);
    personnel_ui_activate(4071); VERIFY(p->result==1 && !personnel_status(p,19).remove);
    enter(52,0); CheatPanelState.action=17; drafts.inmate=CheatPanelState.inmate=UINT64_MAX;
    VERIFY(personnel_ui_begin_selection(0,0,3));
    VERIFY(inmate_value(52,0)==-2 && inmate_value(17,0)==-2 && inmate_value(17,1)==600);
    drafts.inmate=CheatPanelState.inmate;
    drafts.term_mode=InmateSetTerm; drafts.term_amount=30; drafts.edit_served=true;
    drafts.served_amount=31; CheatPanelState.security=3;
    VERIFY(inmate_issue()!=NULL);
    drafts.served_amount=25; VERIFY(inmate_issue()==NULL);
    inmate_form_apply();
    VERIFY(drafts.result==2 && inmate_value(52,0)==3000 && inmate_value(17,0)==3 && inmate_value(17,1)==500);
    enter(17,0);
    apply_action(17,true);
    VERIFY(CheatPanelState.release_confirm && inmate_value(17,1)==500);
    CheatPanelState.release_confirm=false;
    const uint64_t h=1;
    CheatRequest health={.id=48,.kind=1,.mode=CheatApply,.flags=2};
    VERIFY(CheatPeopleRule(&health)>=0 && CheatPersonalHealth(&h,1,CheatRead,0)==2 && CheatPersonalHealth(&h,1,CheatRead,1)==0);
    VERIFY(CheatPersonalHealth(&h,1,CheatApply,3)==1 && CheatPersonalHealth(&h,1,CheatRead,1)==3);
    VERIFY(CheatPersonalHealth(&h,1,CheatDisable,0)==1 && CheatPersonalHealth(&h,1,CheatRead,0)==2);
    for(unsigned i=2;i<Population;++i) {
        present[i]=1; objects[i]=crowd[i-2];
        FIELD(uint64_t,objects[i],0x38)=1+((uint64_t)i<<32);
        FIELD(int,objects[i],0x40)=0x6d;
        FIELD(float,objects[i],0x48)=10; FIELD(float,objects[i],0x4c)=10;
    }
    FIELD(int,world,0x44b4)=Population;
    for(unsigned i=0;i<COUNT(catalog_entries);++i)
        if(catalog_entries[i].action==48 && catalog_entries[i].field==2) catalog.selected=i;
    CheatPanelState.action=48; p=personnel_page();
    VERIFY(personnel_ui_index()==7);
    const uint64_t outsider=1+((uint64_t)2<<32);
    VERIFY(CheatPersonalHealth(&outsider,1,CheatApply,3)==1);
    PeopleSelectionRequest pair={5,2,2,CheatApply,3,3,4,3,UINT64_MAX};
    VERIFY(CheatSelectPeople(&pair)==2 && CheatProtectionActive(2)==1);
    VERIFY(!personnel_status(p,48).remove && personnel_status(p,48).removable==0);
    VERIFY(CheatPersonalHealth(&h,1,CheatApply,2)==1);
    VERIFY(personnel_status(p,48).removable==1);
    personnel_ui_activate(4071);
    VERIFY(p->result==1 && !personnel_status(p,48).remove && CheatPersonalHealth(&outsider,1,CheatRead,1)==3);
    VERIFY(CheatPersonalHealth(&h,1,CheatRead,0)==2 && CheatPersonalHealth(&h,1,CheatRead,1)==0);
    personnel_ui_activate(4082); resolved=0;
    PersonnelStatus snapshot=personnel_status(p,48);
    VERIFY(snapshot.selected==Population && snapshot.removable==1 && resolved==Population);
    uint64_t highlights[33]={0};
    VERIFY(CheatSelectedPeople(5,highlights,32)==32 && !highlights[32]);
    VERIFY(!CheatSelectedPeople(5,NULL,0) && CheatSelectedPeople(5,NULL,32)<0);
    present[0]=0; FIELD(uint64_t,objects[1],0x38)++;
    VERIFY(CheatSelectedPeople(5,highlights,32)==32 && highlights[0]==outsider && !highlights[32]);
    for(unsigned k=0;k<32;++k) VERIFY(highlights[k]==CheatSelectedPerson(5,k));
    present[0]=1; FIELD(uint64_t,objects[1],0x38)--;
    personnel_ui_activate(4070);
    VERIFY(p->result==Population && personnel_status(p,48).removable==Population);
    personnel_ui_activate(4071);
    VERIFY(p->result==Population && !personnel_status(p,48).remove && !CheatProtectionActive(2));
    FIELD(int,world,0x44b4)=2;
    enter(57,0);
    p=personnel_page(); personnel_ui_activate(4050);
    VERIFY(p->course_count==3 && course_summary(p,suite_layout(entry_box()),57).changed==3);
    personnel_ui_activate(4070);
    VERIFY(CheatCourseTypeMask()==((1ull<<3)|(1ull<<17)|(1ull<<37)));
    personnel_ui_activate(4053);
    VERIFY(personnel_course_capture(0x102,'g') && personnel_course_capture(0x102,'f'));
    personnel_ui_activate(4051);
    VERIFY(course_filter()->visible==1 && course_summary(p,suite_layout(entry_box()),57).changed==1);
    personnel_ui_activate(4070);
    VERIFY(CheatCourseTypeMask()==((1ull<<3)|(1ull<<17)));
    enter(7,0);
    VERIFY(research_ui_read(7,0,4)==4 && research_ui_read(8,0,4)==1);
    research_ui_activate(5000); VERIFY(CheatResearchUI->result[0]==3 && research_ui_read(7,0,4)==1);
    enter(7,2); research_ui_activate(5000);
    VERIFY(research_ui_read(2,0,0)==1 && research_ui_read(7,0,4)==1);
    research_ui_activate(5001); VERIFY(research_ui_read(2,0,0)==0);
    enter(7,1);
    research_ui_activate(5003);
    VERIFY(CheatResearchUI->first[1]>0);
    research_ui_activate(5000);
    VERIFY(CheatResearchUI->confirm && research_ui_read(7,0,6)==12);
    personnel_blur(0); VERIFY(!CheatResearchUI->confirm);
    research_ui_activate(5000);
    FIELD(float,research[14],0x70)=1;
    research_ui_activate(5000);
    VERIFY(CheatResearchUI->confirm && research_ui_read(7,0,6)==11);
    research_ui_activate(5000);
    VERIFY(!CheatResearchUI->confirm && research_ui_read(7,0,6)==0 && CheatResearchUI->result[1]==11);
    /* Personal rules must survive disabling the two unrelated legacy masks. */
    enter(7,2); research_ui_activate(5000);
    VERIFY(CheatPersonalHealth(&h,1,CheatApply,3)==1);
    const PeopleNeedRequest timer={2,CheatApply,0,3,16,0,0}, freeze={4,CheatApply,0,0,16,0,1};
    one.slot=2; VERIFY(CheatSelectPeople(&one)==1 && CheatPeopleNeeds(&timer)==1);
    one.slot=4; VERIFY(CheatSelectPeople(&one)==1 && CheatPeopleNeeds(&freeze)==1);
    const CheatRequest staff={.id=13,.mode=CheatApply,.hours=4};
    VERIFY(CheatPersonnel(&staff)>=0);
    SavePersonnelSettings(world,&old_save); SavePeopleSettings(world,&old_save); SaveResearchSettings(world,&old_save);
    QolSaveInt(&old_save,"QN_000001_04",1);
    QolSaveInt(&old_save,"QN_000001_00",16);
    QolSaveInt(&old_save,"QN_000002_00",1<<24);
    restore_people(&old_save);
    VERIFY(!CheatPeopleCount(2) && !CheatSelectedPeople(5,highlights,32));
    VERIFY(research_ui_read(2,0,0)==1 && CheatCourseTypeMask()==((1ull<<3)|(1ull<<17)));
    VERIFY(CheatPersonalHealth(&h,1,CheatRead,1)==3);
    enter(14,0); p=personnel_page();
    VERIFY(personnel_status(p,14).legacy==-2 && !personnel_status(p,14).remove);
    SuiteLayout l=suite_layout(entry_box());
    Rect old=equal_button(personnel_row(l,1),2,1);
    VERIFY(personnel_ui_hit(l,cx(old),cy(old))==4072);
    personnel_ui_activate(4072);
    VERIFY(!personnel_status(p,14).legacy && personnel_ui_hit(l,cx(old),cy(old))!=4072);
    personnel_ui_activate(4082); p->needs=16;
    VERIFY(personnel_status(p,14).removable==1 && personnel_status(p,14).minutes==180);
    enter(19,0); p=personnel_page();
    VERIFY(personnel_status(p,19).legacy==1);
    personnel_ui_activate(4072); personnel_ui_activate(4082); p->needs=16;
    VERIFY(!personnel_status(p,19).legacy && personnel_status(p,19).removable==1);
    enter(13,0); p=personnel_page(); VERIFY(personnel_status(p,13).legacy==240);
    personnel_ui_activate(4072); VERIFY(!personnel_status(p,13).legacy);
    enter(19,1); p=personnel_page(); VERIFY(personnel_status(p,19).legacy==1);
    personnel_ui_activate(4072); VERIFY(!personnel_status(p,19).legacy);
    SavePersonnelSettings(world,&updated_save);
    restore_people(&updated_save);
    VERIFY(!CheatCourseTypeMask() && !research_ui_read(2,0,0) && !CheatPersonalHealth(&h,1,CheatRead,0));
    enter(14,0); p=personnel_page(); personnel_ui_activate(4082); p->needs=16;
    VERIFY(!personnel_status(p,14).legacy && personnel_status(p,14).minutes==180);
    enter(19,0); p=personnel_page(); personnel_ui_activate(4082); p->needs=16;
    VERIFY(!personnel_status(p,19).legacy && personnel_status(p,19).removable==1);
    restore_people(&empty_save);
    VERIFY(!CheatPeopleNeedActive(0,0) && !CheatPeopleNeedActive(0,1) && !CheatPeopleCount(2));
    return 0;
}
__declspec(dllexport) int verify_layout(int width,int height,int wide,int font) {
    FIELD(int,viewport_bytes,0x20)=width; FIELD(int,viewport_bytes,0x24)=height;
    CheatAppearance.current.font=font; catalog.wide=wide;
    /* At the smallest setting, the 11 px secondary labels used to become
       9 px even with ample space. Keep the 3 px vertical clearance too. */
    for (int h=12; h<=32; ++h) {
        const int caption=appearance_size(11,h);
        VERIFY(caption >= (h<14 ? h-3 : 11) && caption <= h-3);
        VERIFY(appearance_size(FontDefault,h) == (font<h-3 ? font : h-3));
    }
    SuiteLayout l=suite_layout((Rect){40,309,70,28});
    const Rect bar=personnel_need_toolbar(l,1);
    VERIFY(fits(l.detail,bar) && bar.y+bar.height<=personnel_feedback(l).y);
    for(unsigned id=13;id<=19;++id) {
        if(id!=13 && id!=14 && id!=19) continue;
        enter(id,0); PersonnelPage *p=personnel_page(); p->first=0;
        const int start=id==19?2:3;
        const uint32_t count=options(19,personnel_ui_group()).count;
        bool seen[32]={0};
        for(unsigned i=0;i<32;++i) {
            const PersonnelNeedGrid grid=personnel_need_grid(l,p,count,start);
            for(unsigned col=0;col<3;++col) for(unsigned row=0;row<grid.rows;++row) {
                const unsigned index=(grid.first+col)*grid.rows+row;
                if(index>=count) continue;
                Rect b=personnel_need_cell(l,start,col,row);
                VERIFY(fits(l.detail,b) && b.y+b.height<=bar.y);
                VERIFY(personnel_ui_hit(l,cx(b),cy(b))==4000+index);
                seen[index]=true;
            }
            if(grid.first==grid.last) {
                Rect next=personnel_need_toolbar(l,3);
                VERIFY(personnel_ui_hit(l,cx(next),cy(next))==Blocked);
                break;
            }
            ++p->first;
        }
        for(unsigned j=0;j<count;++j) VERIFY(seen[j]);
    }
    enter(52,0);
    Rect last=inmate_form_row(l,2), first=inmate_form_row(l,0), target=inmate_scope_row(l);
    VERIFY(fits(l.detail,first) && fits(l.detail,last) && target.y+target.height<first.y && last.y+last.height<=button_row(l).y-26);
    Rect final=research_ui_row(l,research_ui_rows(l));
    VERIFY(fits(l.detail,final) && final.y+final.height<=research_ui_tools(l).y);
    return 0;
}
