// 160 x 56 motifs for the panel and browser. No image files are loaded on the board.
static void line(int x,int y,int a,int b,Color c){stroke(x,y,a,b,0,c);}
static void ring(int x,int y,int r,Color c,Color bg){disc(x,y,r,c);disc(x,y,r-2,bg);}
static void stripes(int x,int y,int n,Color c){
    for(int i=0;i<n;i++)for(int j=0;j<4;j++)line(x+8*i+j,y+9,x+8*i+j+5,y,c);
}
static void hill(int x,int y,int r,Color c){
    for(int j=max(y,base);j<min(base+BAND,56);j++){
        int a=(j-y)*r/10;
        for(int k=max(160,x-a);k<=min(319,x+a);k++)dot(k,j,c);
    }
}
static void starfield(int seed){
    for(int j=0;j<38;j++){
        int x=162+(j*67+seed*27)%151,y=3+((j*j*11+17*j+seed*7)%49);
        dot(x,y,j%4?dim:mint);
        if(j%9==0){line(x-2,y,x+2,y,white);line(x,y-2,x,y+2,white);}
    }
}
static void pine(int x,int y,int h,Color c){
    for(int j=0;j<h;j++){
        int w=j/5+j%(h/3+1)/3;
        if((unsigned)(y+j-base)<BAND)for(int i=-w;i<=w;i++)dot(x+i,y+j,c);
    }
}
static void motif(int id){
    if(base>=56 || !id)return;
    int k=(id-1)%4;
    Color haze=blend(ink,mint,4),low=blend(ink,ice,6),pop=palette[id].d;
    if(id<=4){
        for(int x=171;x<316;x+=8)for(int y=6;y<54;y+=8)dot(x,y,low);
        if(!k){
            for(int i=0;i<12;i++){
                int x=177+i*11,h=7+i*3;
                for(int j=0;j<6;j++)line(x+j,48,x+j+10,48-h,i>8?pop:i>5?mint:low);
            }
            line(175,52,311,52,dim);
        }else if(k==1){
            for(int j=0;j<3;j++){
                int y=36-9*j;
                layer(243,y,32,j?ink:haze);
                for(int s=-1;s<=1;s+=2){
                    line(243,y-16,243+s*32,y,mint);line(243,y+16,243+s*32,y,ice);
                }
            }
            for(int x=192;x<=301;x+=109){line(x,6,x,50,dim);line(x-3,6,x+3,6,dim);line(x-3,50,x+3,50,dim);}
        }else if(k==2){
            for(int i=0;i<8;i++)for(int j=0;j<4;j++)
                if((i+j)%2)box(222+10*i-j*4,8+j*10,10,10,0,i<3?dim:white);
            stripes(169,18,4,mint);stripes(169,30,4,pop);
        }else{
            for(int x=170;x<316;x+=5)box(x,6,1,x%20==10?9:4,0,low);
            int a[]={167,192,201,209,218,230,244,255,267,273,287,310};
            int b[]={35,35,26,43,12,50,24,38,32,35,35,35};
            for(int i=1;i<12;i++)stroke(a[i-1],b[i-1],a[i],b[i],1,mint);
            disc(287,35,4,ice);
        }
    }else if(id<=8){
        if(!k){
            starfield(2);disc(262,24,18,mint);
            for(int j=0;j<5;j++)box(242,24+4*j,40,1+j/3,0,ink);
            hill(212,26,17,pop);hill(297,16,13,low);hill(242,32,20,haze);
            hill(206,38,16,tile);hill(267,42,25,tile);
        }else if(k==1){
            disc(226,18,13,ice);hill(258,13,14,pop);hill(212,28,20,low);
            for(int i=0;i<15;i++){int h=10+(i*17)%24;pine(178+i*9,56-h,h,tile);}
            pine(273,4,52,ink);pine(294,16,40,ink);pine(183,24,32,ink);
            pine(287,13,43,mint);pine(260,30,26,mint);
        }else if(k==2){
            disc(273,23,17,pop);
            for(int i=0;i<3;i++){
                int x=195+i*32,y=17+12*(i==1)+4*i;
                box(x,y,20,56-y,2,haze);hill(x+9,y+4,13,haze);
            }
            for(int x=165;x<320;x++){
                int y=41+(x-257)*(x-257)/440;
                if(y<56)box(x,y,1,56-y,0,mint);
                y=45+(x-213)*(x-213)/500;
                if(y<56)box(x,y,1,56-y,0,ice);
            }
            box(216,23,4,28,2,white);box(208,31,9,4,2,white);box(208,26,3,7,1,white);
            box(217,36,10,4,2,white);box(224,29,3,9,1,white);
        }else{
            disc(281,18,12,amber);
            for(int i=0;i<4;i++){
                Color c=i==0?pop:i==1?ice:i==2?mint:tile;
                for(int x=174;x<320;x++){
                    int u=(x+18*i)%62-31;
                    int y=22+7*i+mag(u)/4;
                    box(x,y,1,56-y,0,c);
                }
            }
            for(int i=0;i<3;i++){int x=210+18*i,y=16-4*(i%2);
                line(x-5,y-3,x,y,dim);line(x,y,x+5,y-3,dim);}
        }
    }else if(id<=12){
        if(k==0){
            for(int x=169;x<317;x+=10)box(x,45,6,3,0,pop);
            for(int i=0;i<3;i++){
                int x=191+i*47,y=21-(i%2)*6;
                box(x-11,y-3,22,20,0,pop);box(x-7,y-7,14,28,0,pop);
                box(x-9,y-5,18,21,0,mint);box(x-6,y-8,12,27,0,mint);
                box(x-3,y-3,6,17,0,ink);box(x-1,y-3,4,14,0,amber);
            }
        }else if(k==1){
            for(int i=0;i<5;i++){box(169+i*29,43,28,9,0,ice);box(171+i*29,45,24,2,0,pop);}
            for(int i=0;i<3;i++){
                int x=181+47*i,y=10+i%2*8;
                box(x,y,23,7,0,ice);box(x+5,y-4,13,4,0,ice);
            }
            int h[]={4,8,13,19,26,32,24,16,8};
            for(int i=0;i<9;i++)box(205+i*8,43-h[i],8,h[i],0,mint);
            box(247,17,3,4,0,tile);box(255,24,3,4,0,tile);
        }else if(k==2){
            starfield(0);disc(248,21,17,mint);
            for(int i=0;i<6;i++)box(228,17+3*i,40,1+i/4,0,ink);
            box(167,32,150,24,0,ink);
            for(int i=-4;i<5;i++)line(246+i*6,32,clamp(246+i*25,164,319),55,pop);
            for(int i=0;i<5;i++)line(169,32+i*i,313,32+i*i,i==0?ice:pop);
        }else{
            int heights[]={2,1,3,3,2,4,1,2,3,2,1,1};
            for(int i=0;i<12;i++)for(int j=0;j<heights[i];j++){
                Color c=(i+j)%3==0?ice:(i+j)%3==1?pop:mint;
                box(172+i*12,42-12*j,11,11,1,white);
                box(173+i*12,43-12*j,8,8,0,c);
            }
        }
    }else if(id<=16){
        if(k==0){
            disc(202,28,23,mint);box(226,5,45,46,0,pop);
            for(int j=0;j<46;j++)box(273,5+j,j,1,0,ice);
            disc(249,28,10,ink);
        }else if(k==1){
            for(int i=0;i<8;i++)ring(244,28,26-i*3,i%2?pop:mint,ink);
            for(int i=0;i<8;i++){box(174+i*5,6,1+i%3,44,0,mint);box(282+i*4,6,3-i%3,44,0,mint);}
        }else if(k==2){
            for(int i=0;i<3;i++){
                int x=201+i*43,y=28+(i%2)*5;
                Color c=i==0?pop:i==1?mint:ice;
                for(int a=-1;a<=1;a+=2)for(int b=-1;b<=1;b+=2)disc(x+8*a,y+8*b,12,c);
                disc(x,y,6,ink);
            }
        }else{
            for(int i=0;i<4;i++){
                int x=170+36*i;
                for(int j=0;j<30;j++){
                    int w=min(j,29-j)+4;
                    box(x+16-w,5+j+i%2*13,2*w,1,1,i%2?pop:mint);
                }
                line(x+16,16+i%2*13,x+16,53,white);
            }
        }
    }else if(id<=20){
        starfield(k);
        if(k==0){
            disc(246,28,24,pop);disc(241,25,20,mint);
            for(int i=-52;i<=52;i++){
                int y=28-i/4+(52*52-i*i)/330;
                dot(246+i,y,ice);dot(246+i,y+1,ice);
                if(mag(i)>23)dot(246+i,28-i/4-(52*52-i*i)/330,ice);
            }
        }else if(k==1){
            disc(250,28,25,mint);disc(258,30,20,pop);
            for(int i=0;i<6;i++)box(233+i%3*8,14+i*5,22,2,1,i%2?amber:haze);
            disc(195,14,6,ice);
        }else if(k==2){
            for(int r=26;r>19;r--)disc(247,28,r,blend(ink,mint,15-(r-20)*2));
            disc(245,27,20,ink);line(195,34,221,34,pop);line(269,22,301,22,pop);
            disc(266,21,3,white);
        }else{
            for(int x=166;x<317;x++){
                int u=(x-165)%90-45;
                int y=9+u*u/92;
                for(int j=0;j<22;j++)dot(x,y+j,blend(ink,x>245?mint:ice,14-j*2/3));
            }
            hill(232,33,20,tile);hill(274,27,15,ink);
        }
    }else{
        if(k==0){
            for(int i=0;i<24;i++){
                int h=1+((i*7+i*i*2)%13);
                for(int j=0;j<h;j++)box(170+i*6,50-3*j,4,2,0,j>9?ice:j>6?pop:mint);
            }
        }else if(k==1){
            for(int i=0;i<3;i++){
                int x=194+i*48,y=26+i%2*5;
                disc(x,y,21,i==0?mint:i==1?ice:pop);
                disc(x,y,15,ink);disc(x,y,12,i==0?mint:i==1?ice:pop);
                disc(x,y,4,tile);
            }
        }else if(k==2){
            for(int i=0;i<4;i++){
                Color c=i%2?mint:pop;
                box(168,9+i*10,52+i*13,7,3,c);
                stroke(220+i*13,12+i*10,238+i*13,42-i*10,3,c);
                box(238+i*13,39-i*10,77-i*13,7,3,c);
            }
        }else{
            for(int i=0;i<3;i++){
                int x=189+46*i;
                ring(x,28,20,i==1?mint:dim,tile);
                int dx=i==1?11:i==2?1:-10;
                stroke(x,28,x+dx,16,1,i==1?mint:ice);
                disc(x,28,4,white);
            }
        }
    }
}
