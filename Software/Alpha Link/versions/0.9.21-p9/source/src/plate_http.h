#pragma once
static void plate_reply(httpd_req_t *r){
    JobView j=job_snapshot();
    PlateBank b=plate_view();
    PrintView m=monitor_snapshot();
    bool ready=j.phase==JOB_IDLE && j.source==SOURCE_NONE && j.motor_state!=MOTOR_RELEASING &&
        m.state==MON_LIVE && !m.seconds && tools_idle(m.temp,m.target,m.drive);
    char buf[896];
    int len=snprintf(buf,sizeof buf,
        "{\"result\":{\"session\":\"%lu.%lu.%lu\",\"idle\":%d,\"busy\":%d,\"sd\":%d,"
        "\"lower_mm\":%u,\"seconds\":%u,\"xyz\":[%u,%u,%u],\"error\":%u,\"active\":%u,\"mask\":%u,\"gauge_centi_mm\":%u,\"full_height\":1,\"trim_centi_mm\":[%d,%d],\"maps\":[",
        (unsigned long)boot_id,(unsigned long)j.seq,(unsigned long)j.revision,ready,j.source==SOURCE_JOG,
        card_status().state==SD_READY,jog_unhomed(j.jog,j.present_left)?1u:0u,j.referenced && j.jog.op?j.present_left:0,
        j.jog.x,j.jog.y,j.jog.z,j.jog.error,b.active,b.draft.mask,(unsigned)alpha_plate_gauge(),b.trim[0],b.trim[1]);
    for(unsigned i=0;i<3;i++){
        PlateMap p=i==0?b.draft:b.saved[i-1];
        for(unsigned k=0;k<9;k++){
            int z=(p.mask&(1u<<k))?p.z[k]:-1;
            len+=snprintf(buf+len,sizeof buf-len,"%s%d",k?",":i?",[":"[",z);
        }
        buf[len++]=']';
    }
    int point=j.referenced && j.jog.op && j.present_left>1?plate_at(j.jog):-1;
    int value=0;
    bool measured=ready && point==4 && plate_manual_center(j.jog) && b.active &&
        plate_center_value(&b,j.jog,b.active-1,&value);
    len+=snprintf(buf+len,sizeof buf-len,
        "],\"near_z\":%u,\"coarse_floor\":%u,\"center_ready\":%u,\"center_trim\":%d,\"guide\":%u,\"guide_ready\":%u,\"last_z\":[",
        plate_near(&b,point),plate_floor(&b,point),measured?1u:0u,measured?value:0,
        (unsigned)j.guide,(ready && point>=0 && guide_measured(j.guide,j.jog))?1u:0u);
    for(unsigned k=0;k<9;k++)len+=snprintf(buf+len,sizeof buf-len,"%s%d",k?",":"",
        b.last.mask&(1u<<k)?b.last.z[k]:-1);
    memcpy(buf+len,"]}}",3);
    headers(r,200);httpd_resp_send(r,buf,len+3);
}
