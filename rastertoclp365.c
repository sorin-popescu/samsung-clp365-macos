/* CUPS raster -> Samsung CLP-360/365 (QPDL) for macOS. Uses foo2qpdl (GPLv2+). */
/* SPDX-License-Identifier: GPL-2.0-or-later */#include <cups/raster.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>
extern int foo2qpdl_main(int, char **);
typedef struct { const char *name; int w, h, code, X, Y, cx; } Paper; /* pts; 1200x600 dots; side clip */
static const Paper papers[] = {
 {"Letter",612,792,0,10200,6600,150},{"A4",595,842,2,9920,7016,150},{"Legal",612,1008,1,10200,8400,150},
 {"Executive",522,756,3,8700,6300,150},{"A5",420,595,16,6992,4960,168},{"A6",297,420,17,4960,3496,176},
 {"B5",499,709,12,8314,5906,189},{"Env10",297,684,6,4950,5700,171},{"EnvDL",312,624,9,5200,5200,168},
 {"EnvC5",459,649,8,7650,5408,150},{0}};
/* clustered-dot screens; lattice vector (a,b) in 1/1200 inch */
static const int SC[4][2] = {{3,8},{8,3},{8,0},{7,6}}; /* C M Y K */
static unsigned char *T[4]; static int P[4];
typedef struct { double v; int i; } R;
static int cmp(const void *a, const void *b){ const R*x=a,*y=b; return x->v<y->v?-1:x->v>y->v?1:x->i-y->i; }
static void screens(void){
  for(int k=0;k<4;k++){ int a=SC[k][0],b=SC[k][1],n=a*a+b*b; if(!b) n=a*2; P[k]=n; int N=n*n;
    T[k]=malloc(N); R*r=malloc(N*sizeof*r); double d=a*a+b*b;
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){ double X=x+.5,Y=2*y+.5,u=(a*X+b*Y)/d,v=(-b*X+a*Y)/d;
      r[y*n+x].v=-(cos(2*M_PI*u)+cos(2*M_PI*v)); r[y*n+x].i=y*n+x; }
    qsort(r,N,sizeof*r,cmp);
    for(int i=0;i<N;i++) T[k][r[i].i]=(unsigned char)((long)i*255/N); /* on when value > threshold */
    free(r); } }
static void sep(int r,int g,int b,int o[4]){
  int c=255-r,m=255-g,y=255-b,k=c<m?c:m; if(y<k)k=y;
  c-=k;m-=k;y-=k;
  int cm=c<m?c:m, cy=c<y?c:y; m-=cm*30/100; c-=cy*12/100;
  o[0]=c;o[1]=m;o[2]=y;o[3]=k; }
static void wr(int fd,const void*b,size_t n){ const char*p=b; while(n){ ssize_t r=write(fd,p,n); if(r<=0){fputs("ERROR: Printer encoder stopped\n",stderr);exit(1);} p+=r;n-=r; } }
int main(int ac,char**av){
  if(ac<6){fputs("Usage: rastertoclp365 job user title copies options [file]\n",stderr);return 1;}
  if(ac>6 && !freopen(av[6],"rb",stdin)){perror("ERROR: input");return 1;}
  signal(SIGPIPE,SIG_IGN); screens();
  cups_raster_t*ras=cupsRasterOpen(0,CUPS_RASTER_READ); cups_page_header2_t h; int fd=-1,page=0; pid_t pid=0; const Paper*pp=0;
  while(cupsRasterReadHeader2(ras,&h)){
    int ch=h.cupsNumColors, cs=h.cupsColorSpace;
    if(h.cupsBitsPerColor!=8||h.cupsColorOrder!=CUPS_ORDER_CHUNKED||h.HWResolution[0]!=600||h.HWResolution[1]!=600||
       h.cupsBitsPerPixel%8||(ch!=1&&ch!=3)){
      fprintf(stderr,"ERROR: Unsupported raster bpc=%u bpp=%u cs=%d res=%ux%u\n",h.cupsBitsPerColor,h.cupsBitsPerPixel,cs,h.HWResolution[0],h.HWResolution[1]);return 1;}
    const Paper*q=0; for(const Paper*t=papers;t->name;t++) if(abs(t->w-(int)h.PageSize[0])<=4&&abs(t->h-(int)h.PageSize[1])<=4){q=t;break;}
    if(!q){fprintf(stderr,"ERROR: Unsupported paper %ux%u\n",h.PageSize[0],h.PageSize[1]);return 1;}
    if(!pid){ pp=q; int p[2]; if(pipe(p)){perror("ERROR: pipe");return 1;}
      fflush(0); pid=fork(); if(pid<0){perror("ERROR: fork");return 1;}
      if(!pid){ close(p[1]); dup2(p[0],0); close(p[0]); clearerr(stdin); fpurge(stdin);
        char g[32],pc[16],u[32],m[16],s[16]; snprintf(g,32,"-g%dx%d",q->X,q->Y);snprintf(pc,16,"-p%d",q->code);
        snprintf(u,32,"%dx100",q->cx);snprintf(m,16,"-m%u",h.cupsMediaType);snprintf(s,16,"-s%u",h.MediaPosition?h.MediaPosition:1);
        char*a[]={"foo2qpdl","-r1200x600",g,pc,m,"-n1","-d1",s,"-z3","-c","-u",u,"-l",u,"-L3","-JPrint","-UMac",0};
        int n=0; while(a[n])n++; int rc=foo2qpdl_main(n,a); fflush(0); _exit(rc); }
      close(p[0]); fd=p[1]; }
    else if(q!=pp){fputs("ERROR: Mixed paper sizes in one job are not supported\n",stderr);return 1;}
    fprintf(stderr,"PAGE: %d 1\n",++page);
    int W=pp->X,H=pp->Y,bpl=(W+7)/8,bpp=h.cupsBitsPerPixel/8,cw=h.cupsWidth,rows=h.cupsHeight;
    /* raster may cover the whole sheet or only the printable box */
    int full=abs(cw-W/2)<=24, ox=full?0:(int)lround(h.cupsImagingBBox[0]*600/72.), oy=0;
    if(abs(rows-H)>24) oy=(int)lround((h.PageSize[1]-h.cupsImagingBBox[3])*600/72.);
    fprintf(stderr,"DEBUG: raster %dx%d cs=%d bpp=%d offset %d,%d\n",cw,rows,cs,bpp,ox,oy);
    unsigned char*pl[4],*line=malloc(h.cupsBytesPerLine); for(int k=0;k<4;k++)pl[k]=calloc(bpl,H);
    for(int y=0;y<rows;y++){
      if(!cupsRasterReadPixels(ras,line,h.cupsBytesPerLine)){fputs("ERROR: Page data ended early\n",stderr);return 1;}
      int Y=y+oy; if(Y<0||Y>=H)continue;
      for(int x=0;x<cw;x++){ unsigned char*s=line+x*bpp; int o[4]={0,0,0,0};
        if(ch==1){ o[3]=cs==CUPS_CSPACE_K?*s:255-*s; if(!o[3])continue; }
        else { if(s[0]==255&&s[1]==255&&s[2]==255)continue; sep(s[0],s[1],s[2],o); }
        for(int e=0;e<2;e++){ int X=(x+ox)*2+e; if(X<0||X>=W)continue;
          for(int k=0;k<4;k++) if(o[k]&&o[k]>T[k][(Y%P[k])*P[k]+X%P[k]]) pl[k][Y*bpl+(X>>3)]|=0x80>>(X&7); } } }
    char hd[32]; int n=snprintf(hd,32,"P4\n%d %d\n",W,H);
    for(int k=0;k<4;k++){wr(fd,hd,n);wr(fd,pl[k],(size_t)bpl*H);free(pl[k]);} free(line);
  }
  if(!pid){fputs("ERROR: No pages found\n",stderr);return 1;}
  close(fd); int st; waitpid(pid,&st,0); cupsRasterClose(ras);
  if(st){fprintf(stderr,"ERROR: Encoder failed (%d)\n",st);return 1;} return 0; }
