// SPDX-License-Identifier: MIT
#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <strsafe.h>
#include <wchar.h>
#include <string.h>
#include "../build/files.h"

#define TITLE L"Heygrin  ·  比奇堡打工鱼"
#define N 21
#define ABSENT 0xffffffffu
#define MAGIC 0x48474631u
#define CAP 16384
typedef struct { DWORD type, len; BYTE data[CAP]; } Value;
typedef struct { DWORD magic; Value v[N]; } Snapshot;
static Snapshot before,original,desired;
static const WCHAR *scheme[2]={L"Heygrin Fish 1.0 - Static",L"Heygrin Fish 1.0 - Motion"};
static WCHAR dir[MAX_PATH],paths[19][MAX_PATH];
static HKEY hk[3];
static const WCHAR *keys[]={L"Control Panel\\Cursors",L"Control Panel\\Cursors\\Schemes",L"Software\\Heygrin\\FishCursorsV1"};
static const WCHAR *stage=L"准备";
static BOOL pendingRefresh,remaining;
static HINSTANCE app;
#ifdef TEST_BUILD
static int inject=-1;
#endif
static const WCHAR *name(int i){
 if(i<17)return roles[i];
 if(i==17)return L"";
 if(i==18)return L"Scheme Source";
 return scheme[i-19];
}
static void closekeys(void){for(int i=0;i<3;i++)if(hk[i]){RegCloseKey(hk[i]);hk[i]=NULL;}}
static LONG openkeys(HKEY root){
 for(int i=0;i<3;i++){
  LONG e=RegCreateKeyExW(root,keys[i],0,NULL,0,KEY_QUERY_VALUE|KEY_SET_VALUE,NULL,&hk[i],NULL);
  if(e)return e;
 }
 return 0;
}
static LONG readall(Snapshot *s){
 ZeroMemory(s,sizeof(*s));s->magic=MAGIC;
 for(int i=0;i<N;i++){
  Value *v=&s->v[i];v->len=CAP;
  LONG e=RegQueryValueExW(hk[i>=19],name(i),NULL,&v->type,v->data,&v->len);
  if(e==ERROR_FILE_NOT_FOUND){v->type=ABSENT;v->len=0;}else if(e)return e;
 }
 return 0;
}
static LONG writeall(const Snapshot *s,BOOL rollback){
 LONG first=0;
 for(int i=0;i<N;i++){
  const Value *v=&s->v[i];HKEY k=hk[i>=19];LONG e;
#ifdef TEST_BUILD
  if(i==inject&&!rollback)return ERROR_WRITE_FAULT;
#endif
  if(v->type==ABSENT){e=RegDeleteValueW(k,name(i));if(e==ERROR_FILE_NOT_FOUND)e=0;}
  else e=RegSetValueExW(k,name(i),0,v->type,v->data,v->len);
  if(e&&!first)first=e;
  if(e&&!rollback)break;
 }
 return first;
}
static LONG backup(BOOL restore){
 DWORD n=sizeof(original),kind=0;
 LONG e=RegQueryValueExW(hk[2],L"Original",NULL,&kind,(BYTE*)&original,&n);
 if(e==ERROR_FILE_NOT_FOUND&&!restore){
  if(before.v[19].type!=ABSENT||before.v[20].type!=ABSENT)return ERROR_ALREADY_EXISTS;
  e=RegSetValueExW(hk[2],L"Original",0,REG_BINARY,(BYTE*)&before,sizeof(before));
  if(e)return e;
  e=RegFlushKey(hk[2]);if(e)return e;
  original=before;return 0;
 }
 if(e)return e;
 if(kind!=REG_BINARY||n!=sizeof(original)||original.magic!=MAGIC)return ERROR_INVALID_DATA;
 for(int i=0;i<N;i++)if(original.v[i].len>CAP)return ERROR_INVALID_DATA;
 return 0;
}
static void setstr(int i,DWORD type,const WCHAR *value){
 Value *v=&desired.v[i];v->type=type;v->len=(DWORD)((wcslen(value)+1)*sizeof(WCHAR));CopyMemory(v->data,value,v->len);
}
static LONG settings(BOOL animated){
 ZeroMemory(&desired,sizeof(desired));desired.magic=MAGIC;
 for(int mode=0;mode<=1;mode++){
  WCHAR list[CAP/2]={0};
  for(int i=0;i<17;i++){
   int j=(mode&&i>=2&&i<=3)?i+15:i;
   if(i&&FAILED(StringCchCatW(list,CAP/2,L",")))return ERROR_BUFFER_OVERFLOW;
   if(FAILED(StringCchCatW(list,CAP/2,paths[j])))return ERROR_BUFFER_OVERFLOW;
   if(mode==animated)setstr(i,REG_EXPAND_SZ,paths[j]);
  }
  setstr(19+mode,REG_SZ,list);
 }
 setstr(17,REG_SZ,scheme[animated?1:0]);
 DWORD custom=1;desired.v[18].type=REG_DWORD;desired.v[18].len=sizeof(custom);
 CopyMemory(desired.v[18].data,&custom,sizeof(custom));return 0;
}
static LONG resource(int i,const BYTE **data,DWORD *n){
 HRSRC r=FindResourceW(app,MAKEINTRESOURCEW(200+i),RT_RCDATA);
 if(!r)return ERROR_RESOURCE_DATA_NOT_FOUND;
 *n=SizeofResource(app,r);*data=LockResource(LoadResource(app,r));
 return *data&&*n?0:ERROR_RESOURCE_DATA_NOT_FOUND;
}
static BOOL matches(int i){
 const BYTE *p;DWORD n;
 if(resource(i,&p,&n))return FALSE;
 HANDLE f=CreateFileW(paths[i],GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE)return FALSE;
 LARGE_INTEGER sz;BOOL ok=GetFileSizeEx(f,&sz)&&sz.QuadPart==n;
 BYTE chunk[8192];
 for(DWORD off=0;ok&&off<n;){
  DWORD got=0,want=n-off>sizeof(chunk)?sizeof(chunk):n-off;
  ok=ReadFile(f,chunk,want,&got,NULL)&&got==want&&!memcmp(chunk,p+off,want);off+=want;
 }
 CloseHandle(f);return ok;
}
static LONG extract(int i,BOOL *created,BOOL validate){
 const BYTE *data;DWORD n,done=0;LONG e=resource(i,&data,&n);if(e)return e;
 HANDLE f=CreateFileW(paths[i],GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 if(f==INVALID_HANDLE_VALUE){e=GetLastError();if(e!=ERROR_FILE_EXISTS||!matches(i))return e;}
 else {
  *created=TRUE;
  BOOL ok=WriteFile(f,data,n,&done,NULL)&&done==n&&FlushFileBuffers(f);
  CloseHandle(f);if(!ok){DeleteFileW(paths[i]);return ERROR_WRITE_FAULT;}
 }
 if(!matches(i))return ERROR_CRC;
 if(!validate)return 0;
 HCURSOR c=LoadCursorFromFileW(paths[i]);
 if(!c)return ERROR_INVALID_DATA;
 DestroyCursor(c);return 0;
}
static LONG makedirpaths(const WCHAR *base){
 if(wcschr(base,L',')||wcschr(base,L'%'))return ERROR_INVALID_NAME;
 if(FAILED(StringCchPrintfW(dir,MAX_PATH,L"%ls\\Heygrin-Fish-1.0",base)))return ERROR_FILENAME_EXCED_RANGE;
 for(int i=0;i<19;i++)if(FAILED(StringCchPrintfW(paths[i],MAX_PATH,L"%ls\\%ls",dir,files[i])))return ERROR_FILENAME_EXCED_RANGE;
 return 0;
}
static void refresh(void){
#ifndef TEST_BUILD
 pendingRefresh=!SystemParametersInfoW(SPI_SETCURSORS,0,NULL,SPIF_SENDCHANGE);
#endif
}
static LONG apply(HKEY root,const WCHAR *base,BOOL restore,BOOL animated){
 BOOL made[19]={0};pendingRefresh=remaining=FALSE;
 stage=L"检查安装路径";LONG e=makedirpaths(base);if(e)return e;
 stage=L"读取当前用户指针设置";e=openkeys(root);if(e)goto out;
 e=readall(&before);if(e)goto out;
 if(!restore){
  stage=L"创建指针目录";e=settings(animated);if(e)goto out;
  if(!CreateDirectoryW(dir,NULL)&&GetLastError()!=ERROR_ALREADY_EXISTS){e=GetLastError();goto out;}
  if(GetFileAttributesW(dir)&FILE_ATTRIBUTE_REPARSE_POINT){e=ERROR_INVALID_NAME;goto out;}
  for(int i=0;i<19;i++){stage=files[i];e=extract(i,&made[i],i<17||animated);if(e)goto cleanup;}
 }
 stage=restore?L"读取首次安装的备份":L"保存原方案";
 e=backup(restore);if(e)goto cleanup;
 stage=L"写入鼠标指针方案";e=writeall(restore?&original:&desired,FALSE);
 if(e){
  LONG back=writeall(&before,TRUE);refresh();
  if(back){stage=L"回滚未完成，请保留文件和备份后重试";e=back;goto out;}
  goto cleanup;
 }
 refresh();
 if(restore){
  stage=L"清理备份";e=RegDeleteValueW(hk[2],L"Original");if(e)goto out;
  DWORD attr=GetFileAttributesW(dir);
  if(attr!=INVALID_FILE_ATTRIBUTES){
   if(attr&FILE_ATTRIBUTE_REPARSE_POINT)remaining=TRUE;
   else {
    for(int i=0;i<19;i++)if(matches(i)&&!DeleteFileW(paths[i]))remaining=TRUE;
    if(!RemoveDirectoryW(dir))remaining=TRUE;
   }
  }
 }
 goto out;
cleanup:
 if(!restore){for(int i=0;i<19;i++)if(made[i]&&matches(i))DeleteFileW(paths[i]);RemoveDirectoryW(dir);}
out:
 closekeys();return e;
}
#ifndef TEST_BUILD
static BOOL hasbackup(void){
 DWORD size=0;return RegGetValueW(HKEY_CURRENT_USER,keys[2],L"Original",RRF_RT_ANY,NULL,NULL,&size)==ERROR_SUCCESS;
}
static INT_PTR CALLBACK dialog(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 (void)lp;
 if(msg==WM_INITDIALOG){
  SendMessageW(w,WM_SETICON,ICON_BIG,(LPARAM)LoadIconW(app,MAKEINTRESOURCEW(101)));
  EnableWindow(GetDlgItem(w,503),hasbackup());return TRUE;
 }
 if(msg==WM_CLOSE){EndDialog(w,0);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 int id=LOWORD(wp);
 if(id==IDCANCEL){EndDialog(w,0);return TRUE;}
 if(id<501||id>503)return FALSE;
 BOOL restore=id==503;
 if(restore&&MessageBoxW(w,L"恢复首次安装前的 17 项指针设置？这将替换安装后对这些指针的修改，并移除本套方案。",TITLE,MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES)return TRUE;
 WCHAR base[MAX_PATH],message[1100]={0};stage=L"获取当前用户目录";
 LONG e=FAILED(SHGetFolderPathW(NULL,CSIDL_LOCAL_APPDATA|CSIDL_FLAG_CREATE,NULL,SHGFP_TYPE_CURRENT,base))?ERROR_PATH_NOT_FOUND:apply(HKEY_CURRENT_USER,base,restore,id==501);
 if(e){
  WCHAR detail[480]={0};FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM|FORMAT_MESSAGE_IGNORE_INSERTS,NULL,e,0,detail,480,NULL);
  StringCchPrintfW(message,1100,L"操作未完成。\n%ls  ·  错误 %ld\n%ls\n请保留此程序和已有备份。",stage,e,detail);
 }else{
  StringCchCopyW(message,1100,restore?L"已恢复首次安装前的指针设置。":L"已写入 17 项指针设置。\n在鼠标属性的“指针”页可以切换 Heygrin Fish 动态和静态方案。\n卸载时请再次运行此程序。");
  if(pendingRefresh)StringCchCatW(message,1100,L"\n系统未确认刷新。请在鼠标属性中应用方案，或注销后重新登录。");
  if(remaining)StringCchCatW(message,1100,L"\n部分文件被修改或占用，已保留。请检查 %LOCALAPPDATA%\\Heygrin-Fish-1.0。");
 }
 EnableWindow(GetDlgItem(w,503),hasbackup());
 MessageBoxW(w,message,TITLE,MB_OK|(e?MB_ICONERROR:(remaining||pendingRefresh?MB_ICONWARNING:MB_ICONINFORMATION)));return TRUE;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE prev,LPWSTR args,int show){
 (void)prev;(void)args;(void)show;app=h;
 HANDLE mutex=CreateMutexW(NULL,FALSE,L"Local\\HeygrinFishCursorSetupV1");
 if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){MessageBoxW(NULL,L"请关闭已打开的安装窗口后再试。",TITLE,MB_OK);return 1;}
 INT_PTR r=DialogBoxParamW(h,MAKEINTRESOURCEW(100),NULL,dialog,0);CloseHandle(mutex);
 if(r==-1){MessageBoxW(NULL,L"无法打开安装窗口。",TITLE,MB_ICONERROR);return 1;}return 0;
}
#endif
