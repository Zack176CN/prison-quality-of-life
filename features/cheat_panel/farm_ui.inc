/* Diagnostics are captured only after an explicit preview/apply, never during rendering. */
static void farm_cache(const CheatRequest *base,uint32_t scope) {
    if (!CheatCatalogState) return;
    CheatCatalogState->farm_valid=false;
    if (!base) return;
    CheatRequest request=*base;
    int32_t bounds[4];
    if (!CheatAreaSelectionBounds(10,scope,bounds)) return;
    request.left=bounds[0];
     request.top=bounds[1];
    request.right=bounds[2];
     request.bottom=bounds[3];
    CheatSelectionSnapshot selection;
    request.target=scope==PointScope&&CheatAreaExportSelection(10,&selection)?selection.target:UINT64_MAX;
    request.mode=CheatPreview;
    CheatCatalogState->farm_valid=CheatFarmDiagnostics(&request,scope,CheatCatalogState->farm_counts)>=0;
}

static void farm_number(uint32_t **out,const uint32_t *label,uint32_t number) {
    copy_text(out,label);
    copy_count(out,number);
}

static void draw_farm_diagnostics(SuiteLayout layout) {
    if (!CheatCatalogState || !CheatCatalogState->farm_valid) return;
    const uint32_t *counts=CheatCatalogState->farm_counts;
    uint32_t line[120],*out=line;
    farm_number(&out,chinese()?U"匹配":U"Match",counts[0]);
    farm_number(&out,chinese()?U" 就绪":U" Ready",counts[1]);
    farm_number(&out,chinese()?U" 忙":U" Busy",counts[2]);
    farm_number(&out,chinese()?U" 满箱":U" Full",counts[5]);
    *out=0;
    const Rect row=field_row(layout,0);
    fit_label((Rect){layout.detail.x,row.y+row.height+7,layout.detail.width,20},line,MutedInk,12,true);
    out=line;
    farm_number(&out,chinese()?U"停用/断电":U"Off",counts[3]);
    farm_number(&out,chinese()?U" 供水条件不足":U" WaterCond",counts[4]);
    farm_number(&out,chinese()?U" 路线不足":U" Route",counts[6]);
    farm_number(&out,chinese()?U" 无效":U" Invalid",counts[7]);
    *out=0;
    fit_label((Rect){layout.detail.x,row.y+row.height+28,layout.detail.width,20},line,MutedInk,12,true);
}
