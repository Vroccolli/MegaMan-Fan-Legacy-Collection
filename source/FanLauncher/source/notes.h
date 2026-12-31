#include <time.h>
#include <stdlib.h>
#include <ft2build.h>
#include FT_FREETYPE_H

#define JOURNAL ROOT "MegaManFanLegacy/notes.tsv"
#define INK 0xfffceadc
#define GOLD 0xff46dfff
#define CYAN 0xffffe660
#define PANEL 0xff45270e
static const char* const titles[N]={"Mega Man W","Mega Man Unlimited","Mega Man Rock Force","Mega Man Super Fighting Robot","Mega Man Rock N Roll","Rokko Chan","Mega Met","MaGMML 1 Remastered","MaGMML 2","MaGMML 3","MaGMML Episode Zero","Make a Good 48 Hour Mega Man Level","Street Fighter X Mega Man","Mega Man Literal Force","Mega Man 8 FC"};
static const char* const labels[]={"Controls","Speed","Where","Audio","Details"};
static const char* const choices[][9]={
 {"Untested","Working","Jump issue","Shoot issue","Other issue"},
 {"Untested","Full speed","Occasional dips","Slow","Freezes"},
 {"Unspecified","Menu","Boss select","Small stage","Large stage","Boss fight","All levels","Other"},
 {"Untested","Working","No music","No effects","Silent","Stutters","Other issue"}
};
typedef struct {int v[4];char text[1024];char stamp[48];} Entry;
static Entry drafts[N],history;
static int row,back;
static const char *status="";
static FT_Library library;
static FT_Face face;
static PlFontData shared;
static bool loadFont(void){
 if(face)return true;
 if(R_FAILED(plInitialize(PlServiceType_User)))return false;
 if(R_FAILED(plGetSharedFontByType(&shared,PlSharedFontType_Standard))||FT_Init_FreeType(&library)||FT_New_Memory_Face(library,shared.address,shared.size,0,&face)){
  if(library)FT_Done_FreeType(library);
  library=NULL;plExit();return false;
 }
 return true;
}
static void box(int x,int y,int w,int h,u32 rgb){
 for(int j=y;j<y+h;j++)for(int i=x;i<x+w;i++)screen[j*W+i]=rgb;
}
static void label(int x,int y,int size,u32 color,const char *s,int right,int lines){
 int start=x;
 FT_Set_Pixel_Sizes(face,0,size);
 while(*s){
  u32 ch;ssize_t n=decode_utf8(&ch,(const u8*)s);if(n<=0)break;s+=n;
  if(FT_Load_Char(face,ch,FT_LOAD_RENDER))continue;
  FT_GlyphSlot glyph=face->glyph;
  int advance=glyph->advance.x>>6;
  if(x+advance>right){if(--lines<=0)break;y+=size+6;x=start;}
  FT_Bitmap *b=&glyph->bitmap;
  for(unsigned j=0;j<b->rows;j++)for(unsigned i=0;i<b->width;i++){
   int xx=x+glyph->bitmap_left+(int)i, yy=y-glyph->bitmap_top+(int)j;
   if(xx<0||xx>=W||yy<0||yy>=H)continue;
   unsigned alpha=b->buffer[j*b->pitch+i];if(!alpha)continue;
   u32 *pixel=&screen[yy*W+xx],out=0xff000000;
   for(int shift=0;shift<24;shift+=8)out|=((((color>>shift)&255)*alpha+((*pixel>>shift)&255)*(255-alpha))/255)<<shift;
   *pixel=out;
  }
  x+=advance;
 }
}
static bool storeEntry(void){
 Entry *d=&drafts[pos];
 time_t now=time(NULL);struct tm t={0};localtime_r(&now,&t);
 strftime(d->stamp,sizeof d->stamp,"%Y-%m-%d %H:%M:%S",&t);
 FILE *f=fopen(JOURNAL,"a+");if(!f)return false;
 fseek(f,0,SEEK_END);
 if(ftell(f)==0)fputs("Time\tGame\tControls\tSpeed\tWhere\tAudio\tDetails\n",f);
 for(char *p=d->text;*p;p++)if(*p=='\n'||*p=='\r'||*p=='\t')*p=' ';
 int n=fprintf(f,"%s\t%s\t%s\t%s\t%s\t%s\t%s\n",d->stamp,titles[pos],choices[0][d->v[0]],choices[1][d->v[1]],choices[2][d->v[2]],choices[3][d->v[3]],d->text);
 bool ok=n>0&&!ferror(f);
 return fclose(f)==0&&ok;
}
static bool recall(int depth){
 FILE *f=fopen(JOURNAL,"r");if(!f)return false;
 char line[1536];int total=0;
 for(int pass=0;pass<2;pass++){
  rewind(f);int seen=0;
  while(fgets(line,sizeof line,f)){
   char *part[7],*p=line;int i;
   for(i=0;i<6;i++){part[i]=p;p=strchr(p,'\t');if(!p)break;*p++=0;}
   if(i<6||strcmp(part[1],titles[pos]))continue;
   if(!pass){total++;continue;}
   if(++seen!=total-depth+1)continue;
   memset(&history,0,sizeof history);
   snprintf(history.stamp,sizeof history.stamp,"%.40s",part[0]);
   for(i=0;i<4;i++)for(int j=0;choices[i][j];j++)if(!strcmp(choices[i][j],part[i+2]))history.v[i]=j;
   p[strcspn(p,"\r\n")]=0;snprintf(history.text,sizeof history.text,"%.1023s",p);
   fclose(f);return true;
  }
 }
 fclose(f);return false;
}
static void notesDraw(void){
 Entry *d=back?&history:&drafts[pos];
 box(0,0,W,H,0xff291306);
 label(64,58,25,CYAN,"FAN LEGACY    /    PLAYTEST NOTES",1200,1);
 label(64,114,37,INK,titles[pos],915,1);
 label(924,110,23,GOLD,back?d->stamp:"New entry",1220,1);
 for(int i=0;i<5;i++){
  int y=144+i*68;bool active=!back&&i==row;
  box(64,y,1152,i==4?166:60,active?0xff65401c:PANEL);
  if(active)box(64,y,6,i==4?166:60,CYAN);
  label(91,y+39,24,active?CYAN:INK,labels[i],314,1);
  if(i<4){
   label(345,y+39,26,active?GOLD:INK,choices[i][d->v[i]],1100,1);
   if(active)label(1100,y+39,23,CYAN,"<    >",1205,1);
  }else label(345,y+37,22,INK,*d->text?d->text:back?"No details":"Press X to type a stage name or describe the issue",1190,5);
 }
 label(65,617,23,GOLD,*status?status:back?"Saved entry   /   L older    R newer    B new entry":"Up / Down select    Left / Right change    X type details",1215,1);
 label(65,676,22,INK,back?"A   Copy to new entry                                      B   Return to draft":"+   Save entry          L   Review notes          B   Back to games",1210,1);
}
static void notesInput(u64 k,PadState *pad){
 status="";
 if(k&HidNpadButton_L){if(recall(back+1))back++;else status="No earlier notes for this game";return;}
 if(back){
  if(k&HidNpadButton_A){drafts[pos]=history;back=0;}
  else if(k&HidNpadButton_B)back=0;
  else if(k&HidNpadButton_R){if(back==1)back=0;else if(recall(back-1))back--;}
  return;
 }
 Entry *d=&drafts[pos];
 if(k&HidNpadButton_Plus){
  if(storeEntry()){memset(d,0,sizeof *d);row=0;status="Saved to notes.tsv    /    L to review";}
  else status="Save failed. Check SD card space and try again.";
 }else if(k&HidNpadButton_AnyDown)row=(row+1)%5;
 else if(k&HidNpadButton_AnyUp)row=(row+4)%5;
 else if((k&HidNpadButton_X)||(row==4&&(k&HidNpadButton_A))){
  SwkbdConfig c;char buffer[1024]={0};
  if(R_FAILED(swkbdCreate(&c,0))){status="Keyboard unavailable";return;}
  swkbdConfigMakePresetDefault(&c);swkbdConfigSetReturnButtonFlag(&c,0);
  swkbdConfigSetStringLenMax(&c,160);swkbdConfigSetInitialText(&c,d->text);
  swkbdConfigSetHeaderText(&c,titles[pos]);swkbdConfigSetOkButtonText(&c,"Done");
  Result rc=swkbdShow(&c,buffer,sizeof buffer);swkbdClose(&c);
  if(R_SUCCEEDED(rc)){snprintf(d->text,sizeof d->text,"%s",buffer);status="Press + to save this entry";}
  padUpdate(pad);
 }else if(row<4&&(k&(HidNpadButton_AnyLeft|HidNpadButton_AnyRight|HidNpadButton_A))){
  int n=0;while(choices[row][n])n++;
  d->v[row]=(d->v[row]+((k&HidNpadButton_AnyLeft)?n-1:1))%n;
 }
}
