// Test only in a new temporary HKCU subkey. No SPI_SETCURSORS call in this build.
#include <stdio.h>
#define TEST_BUILD
#include "../src/main.c"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x);return 1;}}while(0)
static Snapshot seed,check;
static LONG checked_apply(HKEY root,const WCHAR *base,BOOL restore,BOOL animated){
 LONG result=apply(root,base,restore,animated);
 char where[512]="";WideCharToMultiByte(CP_UTF8,0,stage,-1,where,sizeof(where),NULL,NULL);
 fprintf(stderr,"apply restore=%d animated=%d inject=%d result=%ld stage=%s\n",restore,animated,inject,result,where);
 return result;
}
int main(int argc,char **argv){
 app=argc==2?LoadLibraryExA(argv[1],NULL,LOAD_LIBRARY_AS_DATAFILE|LOAD_LIBRARY_AS_IMAGE_RESOURCE):GetModuleHandleW(NULL);
 CHECK(app!=NULL);
 WCHAR temp[MAX_PATH],base[MAX_PATH],key[128];HKEY root;DWORD disp;
 CHECK(GetTempPathW(MAX_PATH,temp)>0);
 CHECK(SUCCEEDED(StringCchPrintfW(key,128,L"Software\\HeygrinTest-%lu-%llu",GetCurrentProcessId(),GetTickCount64())));
 CHECK(!RegCreateKeyExW(HKEY_CURRENT_USER,key,0,NULL,0,KEY_ALL_ACCESS,NULL,&root,&disp)&&disp==REG_CREATED_NEW_KEY);
 CHECK(GetTempFileNameW(temp,L"hgf",0,base)&&DeleteFileW(base)&&CreateDirectoryW(base,NULL));
 CHECK(!openkeys(root));
 WCHAR test[]=L"%SystemRoot%\\Cursors\\aero_arrow.cur";
 CHECK(!RegSetValueExW(hk[0],L"Arrow",0,REG_EXPAND_SZ,(BYTE*)test,sizeof(test)));
 CHECK(!RegSetValueExW(hk[0],L"Unrelated",0,REG_SZ,(BYTE*)L"ok",6));
 CHECK(!readall(&seed));closekeys();
 CHECK(!makedirpaths(base)&&CreateDirectoryW(dir,NULL));
 for(int i=0;i<19;i++){
  BOOL made=FALSE;LONG e=extract(i,&made,FALSE);
  CHECK(!e&&made);SetLastError(0);
  HCURSOR c=LoadCursorFromFileW(paths[i]);DWORD err=GetLastError();
  fprintf(stderr,"cursor %d: %s (Windows %lu)\n",i,c?"loaded":"FAILED",err);
  if(c)DestroyCursor(c);
  CHECK(DeleteFileW(paths[i]));
 }
 CHECK(RemoveDirectoryW(dir));
 inject=7;CHECK(checked_apply(root,base,FALSE,TRUE)==ERROR_WRITE_FAULT);inject=-1;
 CHECK(!openkeys(root)&&!readall(&check)&&!memcmp(&seed,&check,sizeof(seed)));closekeys();
 for(int mode=0;mode<3;mode++){
  BOOL animated=mode%2;CHECK(!checked_apply(root,base,FALSE,animated));
  CHECK(!openkeys(root)&&!readall(&check));
  for(int i=0;i<17;i++){
   int j=animated&&(i==2||i==3)?15+i:i;
   CHECK(!wcscmp((WCHAR*)check.v[i].data,paths[j]));
   HCURSOR c=LoadCursorFromFileW(paths[j]);ICONINFO info;
   CHECK(c&&GetIconInfo(c,&info)&&!info.fIcon);
   CHECK(info.hbmMask!=NULL);DeleteObject(info.hbmMask);if(info.hbmColor)DeleteObject(info.hbmColor);DestroyCursor(c);
  }
  CHECK(!wcscmp((WCHAR*)check.v[17].data,scheme[animated]));closekeys();
 }
 CHECK(!checked_apply(root,base,TRUE,FALSE)&&!remaining);
 CHECK(!openkeys(root)&&!readall(&check)&&!memcmp(&seed,&check,sizeof(seed)));
 DWORD n=0;CHECK(RegQueryValueExW(hk[2],L"Original",NULL,NULL,NULL,&n)==ERROR_FILE_NOT_FOUND);
 CHECK(!RegQueryValueExW(hk[0],L"Unrelated",NULL,NULL,NULL,&n)&&n==6);
 closekeys();RegCloseKey(root);CHECK(!RegDeleteTreeW(HKEY_CURRENT_USER,key));
 CHECK(RemoveDirectoryW(base));puts("Windows cursor loading, rollback, reinstall, switching and restore passed.");return 0;
}
