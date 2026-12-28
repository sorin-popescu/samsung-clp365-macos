/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Wi-Fi setup for Samsung CLP-360 series over USB (macOS, IOKit).
   clpwifi status | scan | join "<network name>"   (join asks for the password, hidden)
   Message format learned from eguerrao/samsung-ml2165w-wifi-panel (MIT). */
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/usb/IOUSBLib.h>
#include <readpassphrase.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
typedef unsigned char u8;
static IOUSBInterfaceInterface300 **I; static UInt8 pin,pout;
static int die(const char*m,int r){fprintf(stderr,"%s (0x%x)\n",m,r);if(I)(*I)->USBInterfaceClose(I);exit(1);}
static void opn(void){
  CFMutableDictionaryRef d=IOServiceMatching("IOUSBHostInterface"); int v=0x04e8,p=0x331a,z=0,o=1;
  CFDictionarySetValue(d,CFSTR("idVendor"),CFNumberCreate(0,kCFNumberIntType,&v));
  CFDictionarySetValue(d,CFSTR("idProduct"),CFNumberCreate(0,kCFNumberIntType,&p));
  CFDictionarySetValue(d,CFSTR("bInterfaceNumber"),CFNumberCreate(0,kCFNumberIntType,&z));
  CFDictionarySetValue(d,CFSTR("bConfigurationValue"),CFNumberCreate(0,kCFNumberIntType,&o));
  io_service_t s=IOServiceGetMatchingService(kIOMainPortDefault,d); if(!s)die("Printer not found over USB",0);
  IOCFPlugInInterface**pl=0;SInt32 sc; int r=IOCreatePlugInInterfaceForService(s,kIOUSBInterfaceUserClientTypeID,kIOCFPlugInInterfaceID,&pl,&sc);
  IOObjectRelease(s); if(r||!pl)die("Cannot access the printer",r);
  (*pl)->QueryInterface(pl,CFUUIDGetUUIDBytes(kIOUSBInterfaceInterfaceID300),(void**)&I); (*pl)->Release(pl); if(!I)die("Cannot access the printer",0);
  r=(*I)->USBInterfaceOpen(I); if(r){IOUSBInterfaceInterface300**t=I;I=0;(void)t;die("Printer is busy; wait for printing to finish",r);}
  UInt8 n=0;(*I)->GetNumEndpoints(I,&n);
  for(UInt8 i=1;i<=n;i++){UInt8 dir,num,tt,iv;UInt16 mp;if(!(*I)->GetPipeProperties(I,i,&dir,&num,&tt,&mp,&iv)&&tt==kUSBBulk){if(dir==kUSBIn)pin=i;else if(dir==kUSBOut)pout=i;}}
  if(!pin||!pout)die("Printer has no two-way channel",n); }
static void wr(const void*b,int n,int ms){int r=(*I)->WritePipeTO(I,pout,(void*)b,n,ms,ms);if(r)die("Sending to the printer failed",r);}
static void rd(u8*b,int n,int ms){int g=0;while(g<n){u8 t[4096];UInt32 k=sizeof t;int r=(*I)->ReadPipeTO(I,pin,t,&k,ms,ms);if(r)die("No reply from the printer",r);
  if(!k)die("Empty reply from the printer",0);if((int)k>n-g)k=n-g;memcpy(b+g,t,k);g+=k;}}
static char*query(int c,int ms){u8 h[8]={0x1b,0x24,c},q[8];wr(h,8,4000);rd(q,8,ms);if(q[0]!=0x1b||q[1]!=0x24||q[2]!=c)die("Unexpected reply",q[0]<<16|q[1]<<8|q[2]);
  int n=q[4]<<24|q[5]<<16|q[6]<<8|q[7];if(n<0||n>262144)die("Bad reply length",n);char*b=calloc(n+1,1);if(n){h[3]=1;wr(h,8,4000);rd((u8*)b,n,ms);}return b;}
static void esc(char*o,const char*s){for(;*s;s++){const char*e=*s=='&'?"&amp;":*s=='<'?"&lt;":*s=='>'?"&gt;":*s=='"'?"&quot;":0;if(e){strcpy(o,e);o+=strlen(e);}else*o++=*s;}*o=0;}
static void show(const char*x){ /* one tag per line, hide keys */
  for(const char*p=x;(p=strchr(p,'<'));p++){const char*e=strchr(p,'>');if(!e)break;if(p[1]=='/')continue;
    char t[64]={0};sscanf(p+1,"%63[^ />]",t);const char*c=strstr(p,"current");if(!strcmp(t,"INFORMATION"))puts("--");if(!c||c>e)continue;
    const char*a=strchr(c,'"');const char*z=a?strchr(a+1,'"'):0;if(!z||z>e)continue;
    if(strstr(t,"KEY")&&!strstr(t,"INDEX"))printf("%s: %s\n",t,z-a>1?"(hidden)":"(empty)");else printf("%s: %.*s\n",t,(int)(z-a-1),a+1);} }
int main(int c,char**v){
  if(c==2&&!strcmp(v[1],"status")){opn();show(query(0xF0,4000));}
  else if(c==2&&!strcmp(v[1],"scan")){opn();show(query(0xF1,25000));}
  else if(c==3&&!strcmp(v[1],"join")){
    size_t L=strlen(v[2]);if(!L||L>32){fputs("Network name must be 1-32 characters\n",stderr);return 1;}
    char pw[128];if(!readpassphrase("Wi-Fi password (hidden): ",pw,sizeof pw,RPP_REQUIRE_TTY))return 1;
    size_t P=strlen(pw);if(P<8||P>63){fputs("Password must be 8-63 characters\n",stderr);return 1;}
    char es[256],ep[512];static char x[2048];esc(es,v[2]);esc(ep,pw);memset(pw,0,sizeof pw);
    int n=snprintf(x+6,sizeof x-6,"<ROOT><PRINTERSETTINGSINFO><INFORMATION><SSID current=\"%s\"/><SELF current=\"OFF\"/><OPMODE current=\"Infrastructure\"/><ENCRYPTION current=\"AES\"/><SECURITY current=\"WPA2\"/><WPA_KEY current=\"%s\"/><IPSETTINGTYPE current=\"DHCP\"/></INFORMATION></PRINTERSETTINGSINFO></ROOT>",es,ep);
    u8 h[6]={0x1b,0x24,0xF2,n>>16,n>>8,n};memcpy(x,h,6);opn();wr(x,n+6,8000);memset(x,0,sizeof x);memset(ep,0,sizeof ep);sleep(1);
    u8 q[8];rd(q,8,8000);if(q[2]!=0xF2||q[5]<2||q[7])die("The printer rejected the settings",q[5]<<8|q[7]);puts("The printer accepted the settings. Give it a minute to connect.");}
  else{fputs("Usage: clpwifi status | scan | join \"network name\"\n",stderr);return 1;}
  (*I)->USBInterfaceClose(I);return 0;}
