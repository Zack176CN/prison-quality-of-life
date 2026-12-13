#include "../cheat_persistence/persistence.h"

enum { MaxCellSlots = 1 << 20 };

static bool graded_cell(Byte *room) {
    const LedgerName *definition=room_definition(AT(uint32_t,room,0x38));
    if (!definition || room[0xc2] || !(AT(uint32_t,definition,0x48)&8)) return false;
    #define CELL_NAME(name) name_matches(definition,name,sizeof(name)-1)
    return CELL_NAME("Cell") || CELL_NAME("Dormitory") || CELL_NAME("FamilyCell") ||
           CELL_NAME("PaddedCell") || CELL_NAME("HoldingCell") || CELL_NAME("Solitary") ||
           CELL_NAME("PaddedSolitary");
    #undef CELL_NAME
}

static bool reserve_cell_slots(Rules *s,uint32_t count) {
    if (count<=s->cell_capacity) return true;
    if (count>MaxCellSlots) return false;
    uint32_t capacity=16;
    while (capacity<count) capacity*=2;
    CellGrade *next=AllocateEconomy(capacity*sizeof(*next));
    if (!next) return false;
    for (uint32_t i=0;i<capacity;++i)
        next[i]=i<s->cell_capacity ? s->cells[i] : (CellGrade){0,0};
    if (s->cells) FreeEconomy(s->cells);
    s->cells=next;
    s->cell_capacity=capacity;
    return true;
}

static uint32_t cell_override(const Rules *s,const Byte *room) {
    uint32_t slot=AT(uint32_t,room,0x34);
    return s && slot<s->cell_capacity && s->cells[slot].uid==AT(uint32_t,room,0x30) ?
           s->cells[slot].value : 0;
}

int32_t EconomyCellGrade(Byte *room,int32_t *details) {
    int32_t actual=NativeRoomGrade(room,details);
    uint32_t value=cell_override(active(),room);
    if (!value || !graded_cell(room)) return actual;
    int32_t grade=(int32_t)value-1, maximum=NativeMaxRoomGrade(room);
    return grade<maximum ? grade : maximum;
}

static Byte *live_room(const Rules *s,uint32_t slot) {
    const Byte *present=AT(Byte *,s->world,0x44a8);
    Byte *const *rooms=AT(Byte **,s->world,0x44a0);
    if (!rooms || !present || !present[slot]) return 0;
    Byte *room=rooms[slot];
    return room && AT(uint32_t,room,0x34)==slot && AT(uint32_t,room,0x30)!=UINT32_MAX ? room : 0;
}

static bool cell_intersects(Byte *room,const CheatRequest *r) {
    if (r->left<0) return true;
    const int32_t *tiles=AT(const int32_t *,room,0x98);
    const int32_t count=AT(int32_t,room,0xa4);
    for (int32_t i=0;tiles && i<count;++i,tiles+=2) {
        if (r->left<=tiles[0] && tiles[0]<=r->right && r->top<=tiles[1] && tiles[1]<=r->bottom)
            return true;
    }
    return false;
}

static int32_t edit_cell_grades(Rules *s,const CheatRequest *r) {
    bool apply=r->mode==CheatApply || r->mode==CheatEnable, clear=r->mode==CheatDisable;
    if ((!apply && !clear && r->mode!=CheatRead && r->mode!=CheatPreview) || (apply && r->amount>15)) return -1;
    bool all=r->left==-1 && r->top==-1 && r->right==-1 && r->bottom==-1;
    if (!all && (r->left<0 || r->top<0 || r->right<r->left || r->bottom<r->top ||
        r->right>=AT(int32_t,s->world,0x60) || r->bottom>=AT(int32_t,s->world,0x64))) return -1;
    if ((apply || clear) && Game[0x3b80]) WaitForEconomyUpdate(Game);
    int32_t count=AT(int32_t,s->world,0x449c);
    if (count<0 || count>MaxCellSlots || (apply && !reserve_cell_slots(s,(uint32_t)count))) return -1;
    const bool minimum_limit=r->mode==CheatRead && r->amount==UINT32_MAX;
    const bool maximum_limit=r->mode==CheatRead && r->amount==UINT32_MAX-1;
    int32_t found=0,grade=-1;
    for (int32_t i=0;i<count;++i) {
        Byte *room=live_room(s,(uint32_t)i);
        if (!room || !graded_cell(room) || !cell_intersects(room,r)) continue;
        if (minimum_limit || maximum_limit) {
            const int32_t limit=NativeMaxRoomGrade(room);
            if (!found || (minimum_limit && limit<grade) || (maximum_limit && limit>grade)) grade=limit;
        } else if (r->mode==CheatRead) {
            int32_t current=AT(int32_t,room,0xc8);
            if (found && current!=grade) return -1;
            grade=current;
        } else if (apply) {
            s->cells[i]=(CellGrade){AT(uint32_t,room,0x30),r->amount+1};
            NativeRefreshRoomGrade(room);
        } else if (clear && cell_override(s,room)) {
            s->cells[i].value=0;
            NativeRefreshRoomGrade(room);
        }
        ++found;
    }
    return r->mode==CheatRead ? grade : found;
}

static void cell_key(char key[12],uint32_t row,char field) {
    key[0]='Q'; key[1]='C'; key[2]='G'; key[3]=field;
    for (unsigned i=0;i<6;++i) key[4+i]=(char)('A'+((row>>(4*i))&15));
    key[10]=0;
}

static void save_cell_grades(const Rules *s,void *root) {
    int32_t rows=0;
    int32_t count=s && s->cell_capacity ? AT(int32_t,s->world,0x449c) : 0;
    for (int32_t slot=0;slot<count && (uint32_t)slot<s->cell_capacity;++slot) {
        const CellGrade *e=&s->cells[slot];
        if (!e->value) continue;
        Byte *room=live_room(s,(uint32_t)slot);
        if (!room || !cell_override(s,room) || !graded_cell(room)) continue;
        char key[12];
        cell_key(key,rows,'S'); QolSaveInt(root,key,slot);
        cell_key(key,rows,'I'); QolSaveInt(root,key,(int32_t)e->uid);
        cell_key(key,rows,'V'); QolSaveInt(root,key,(int32_t)e->value);
        ++rows;
    }
    QolSaveInt(root,"QCellGradeCount",rows);
}

static void load_cell_grades(Rules *s,void *root) {
    int32_t rows=QolLoadInt(root,"QCellGradeCount",0);
    if (rows<0 || rows>MaxCellSlots) return;
    for (int32_t i=0;i<rows;++i) {
        char key[12];
        cell_key(key,i,'S'); int32_t slot=QolLoadInt(root,key,-1);
        cell_key(key,i,'I'); int32_t uid=QolLoadInt(root,key,-1);
        cell_key(key,i,'V'); int32_t value=QolLoadInt(root,key,0);
        if (slot<0 || slot>=MaxCellSlots || uid==-1 || value<1 || value>16) continue;
        if (!reserve_cell_slots(s,(uint32_t)slot+1)) return;
        s->cells[slot]=(CellGrade){(uint32_t)uid,(uint32_t)value};
    }
}
