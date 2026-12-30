#pragma once
// Included by card.c. A single volatile authorization, scoped to an exact
// record on this boot. Only the lease holder touches the file or hash buffers.
// Other tasks see only a small immutable summary via card_plan_details().
#define CHECK_PATH STORE "/CHECK.TMP"
enum { CHUNK=4096, HASHES=128, GROUP=CHUNK*HASHES };
static struct {
    Record file;
    PlaStats stats;
    PlateMap mesh;unsigned active;bool edges;int16_t trim;
} checked;
static FIL table;
static uint8_t leaves[HASHES][32], (*roots)[32];
static uint32_t groups,leaf_count;
static PlaReader parser;
static PlaStats replay;
static bool table_open, dynamic;
static bool table_close(void){
    if(!table_open)return true;
    table_open=false;
    return f_close(&table)==FR_OK;
}
static void clear_check(void){
    portENTER_CRITICAL(&lock);
    if(checked.file.seq)status.generation++;
    checked.file.seq=0;
    portEXIT_CRITICAL(&lock);
    table_close();
    free(roots);roots=NULL;groups=leaf_count=0;
}
void card_forget_check(void){clear_check();}
static bool check_begin(const Record *r){
    memset(&parser,0,sizeof(parser));
    PlateBank b=plate_view();
    checked.active=b.active;
    checked.trim=b.active?b.trim[b.active-1]:0;
    if(b.active){
        if(!plate_effective(&b.saved[b.active-1],checked.trim,&checked.mesh) ||
           !alpha_grid(&parser,checked.mesh.z))return false;
    }
    groups=(r->item.size+GROUP-1)/GROUP;
    roots=calloc(groups,sizeof(*roots));
    if(!roots || f_open(&table,CHECK_PATH,FA_CREATE_ALWAYS|FA_WRITE)!=FR_OK){
        clear_check();return false;
    }
    table_open=true;return true;
}
static bool check_chunk(const uint8_t *data,unsigned n,bool last){
    unsigned group=leaf_count/HASHES,index=leaf_count%HASHES;
    if(group>=groups || mbedtls_sha256(data,n,leaves[index],0))return false;
    leaf_count++;
    if(index+1==HASHES || last){
        UINT got=0;unsigned size=(index+1)*32;
        if(mbedtls_sha256((const uint8_t*)leaves,size,roots[group],0) ||
           f_write(&table,leaves,size,&got)!=FR_OK || got!=size)return false;
    }
    return true;
}
static bool check_commit(const Record *r,PlaStats stats){
    if(stats.error || !stats.finish_z || stats.bytes!=r->item.size || !stats.commands || !stats.layers ||
       !stats.markers || !stats.seconds || !table_open ||
       leaf_count!=(stats.bytes+CHUNK-1)/CHUNK || f_sync(&table)!=FR_OK ||
       !table_close())return false;
    portENTER_CRITICAL(&lock);
    checked.edges=alpha_edges(&parser);checked.file=*r;checked.stats=stats;status.generation++;
    portEXIT_CRITICAL(&lock);
    return true;
}
bool card_plan_details(const char *id,PlanInfo *dest){
    if(!id || strlen(id)<16)return false;
    portENTER_CRITICAL(&lock);
    const Record *r=&checked.file;
    bool ok=status.state==SD_READY && r->seq && !memcmp(id,r->item.name,16);
    if(ok && dest){
        // Conservative machine envelope for this job in hundredths of a mm.
        // Include the Z5 approach, the Orca hop allowance and the final lift.
        int low=20,high=20;
        if(checked.active){
            low=high=checked.mesh.z[0];
            for(unsigned i=1;i<9;i++){
                if(checked.mesh.z[i]<low)low=checked.mesh.z[i];
                if(checked.mesh.z[i]>high)high=checked.mesh.z[i];
            }
            // All input Z moves have a 0.20 mm minimum. Convert gauge
            // readings to that physical plane before bounding Live Z.
            int shift=20-(int)alpha_plate_gauge();
            low+=shift;high+=shift;
        }
        int top=(checked.stats.max_z+999)/1000+40;
        if(top<500)top=500;
        int room=8500-top-(high-20),finish=(90-(int)checked.stats.finish_z)*100;
        dest->zmin=1-low;
        dest->zmax=room<0?0:room<finish?room:finish;
        dest->stats=checked.stats;dest->active=checked.active;dest->edges=checked.edges;dest->trim=checked.trim;
        memcpy(dest->name,r->item.name+17,sizeof(dest->name)-1);
        dest->name[sizeof(dest->name)-1]=0;
    }
    portEXIT_CRITICAL(&lock);
    return ok;
}
static bool open_table(const char *id,Record *r){
    if(!card_plan_details(id,NULL) || !roots || !read_record(checked.file.seq,r) ||
       memcmp(r,&checked.file,sizeof(*r)) || f_open(&table,CHECK_PATH,FA_READ)!=FR_OK)return false;
    table_open=true;
    if(f_size(&table)!=leaf_count*32){table_close();return false;}
    memset(&parser,0,sizeof(parser));replay=(PlaStats){0};
    PlateBank b=plate_view();
    PlateMap effective;
    if(b.active!=checked.active || (b.active &&
        (b.trim[b.active-1]!=checked.trim ||
        !plate_effective(&b.saved[b.active-1],checked.trim,&effective) ||
        memcmp(&checked.mesh,&effective,sizeof(PlateMap)) ||
        !alpha_grid(&parser,checked.mesh.z)))){
        table_close();return false;
    }
    return true;
}
static bool check_leaf(unsigned index,const uint8_t *hash){
    if(!roots || index>=leaf_count || !table_open)return false;
    if(!(index%HASHES)){
        unsigned count=leaf_count-index;
        unsigned n=(count>HASHES?HASHES:count)*32;
        uint8_t digest[32];UINT got=0;
        if(f_read(&table,leaves,n,&got)!=FR_OK || got!=n ||
           mbedtls_sha256((const uint8_t*)leaves,n,digest,0) ||
           memcmp(digest,roots[index/HASHES],32))return false;
    }
    return !memcmp(hash,leaves[index%HASHES],32);
}
