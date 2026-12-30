#!/usr/bin/env python3
"""Build a native x64 Windows PE from freestanding C and GNU binutils (Linux).
Requires Python 3, Pillow, GCC, GNU ld with i386pep, GNU as. No download.
Creates a standard import table with DLL names, hint/name thunks and IAT.
"""
from pathlib import Path
import struct, subprocess, sys, shutil
from PIL import Image
ROOT=Path(__file__).resolve().parent
BUILD=ROOT/'build'; BUILD.mkdir(exist_ok=True)
OUT=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else ROOT/'Gelthan.exe'
SIZE=224
# Function name, return type, Win32 x64 arguments. No variadic imports.
GROUPS={
 'KERNEL32.dll':[
  ('ExitProcess','void','DWORD'),('GetCommandLineW','WCHAR*','void'),('GetModuleFileNameW','DWORD','HANDLE,WCHAR*,DWORD'),('GetModuleHandleW','HANDLE','const WCHAR*'),('CreateProcessW','BOOL','const WCHAR*,WCHAR*,void*,void*,BOOL,DWORD,void*,const WCHAR*,STARTUPINFO*,PROCESSINFO*'),('CloseHandle','BOOL','HANDLE'),('Sleep','void','DWORD'),('CreateMutexW','HANDLE','void*,BOOL,const WCHAR*'),('GetLastError','DWORD','void'),('GetTickCount64','U64','void'),('LocalFree','HANDLE','HANDLE'),('GetEnvironmentVariableW','DWORD','const WCHAR*,WCHAR*,DWORD'),('CreateDirectoryW','BOOL','const WCHAR*,void*'),('CreateFileW','HANDLE','const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE'),('ReadFile','BOOL','HANDLE,void*,DWORD,DWORD*,void*'),('WriteFile','BOOL','HANDLE,const void*,DWORD,DWORD*,void*'),('DeleteFileW','BOOL','const WCHAR*'),('MoveFileExW','BOOL','const WCHAR*,const WCHAR*,DWORD')],
 'SHELL32.dll':[('CommandLineToArgvW','WCHAR**','const WCHAR*,int*')],
 'USER32.dll':[
  ('FindWindowW','HANDLE','const WCHAR*,const WCHAR*'),('SendMessageTimeoutW','LRESULT','HANDLE,UINT,U64,I64,UINT,UINT,U64*'),('RegisterClassExW','WORD','const WNDCLASSEX*'),('CreateWindowExW','HANDLE','DWORD,const WCHAR*,const WCHAR*,DWORD,int,int,int,int,HANDLE,HANDLE,HANDLE,void*'),('DefWindowProcW','LRESULT','HANDLE,UINT,U64,I64'),('DestroyWindow','BOOL','HANDLE'),('PostQuitMessage','void','int'),('GetMessageW','int','MSG*,HANDLE,UINT,UINT'),('TranslateMessage','BOOL','const MSG*'),('DispatchMessageW','LRESULT','const MSG*'),('SetTimer','U64','HANDLE,U64,UINT,void*'),('KillTimer','BOOL','HANDLE,U64'),('GetDC','HANDLE','HANDLE'),('ReleaseDC','int','HANDLE,HANDLE'),('UpdateLayeredWindow','BOOL','HANDLE,HANDLE,POINT*,SIZE*,HANDLE,POINT*,DWORD,BLENDFUNCTION*,DWORD'),('SetWindowPos','BOOL','HANDLE,HANDLE,int,int,int,int,UINT'),('ShowWindow','BOOL','HANDLE,int'),('SystemParametersInfoW','BOOL','UINT,UINT,void*,UINT'),('GetSystemMetrics','int','int'),('MessageBeep','BOOL','UINT'),('LoadCursorW','HANDLE','HANDLE,const WCHAR*'),('SetProcessDPIAware','BOOL','void'),('GetCursorPos','BOOL','POINT*'),('GetAsyncKeyState','short','int'),('MonitorFromRect','HANDLE','const RECT*,DWORD'),('GetMonitorInfoW','BOOL','HANDLE,MONITORINFO*'),('GetClientRect','BOOL','HANDLE,RECT*'),('GetWindowRect','BOOL','HANDLE,RECT*'),('MoveWindow','BOOL','HANDLE,int,int,int,int,BOOL'),('SetWindowTextW','BOOL','HANDLE,const WCHAR*'),('GetWindowTextLengthW','int','HANDLE'),('GetWindowTextW','int','HANDLE,WCHAR*,int'),('EnableWindow','BOOL','HANDLE,BOOL'),('SetFocus','HANDLE','HANDLE'),('SetForegroundWindow','BOOL','HANDLE'),('SendMessageW','LRESULT','HANDLE,UINT,U64,I64'),('InvalidateRect','BOOL','HANDLE,const RECT*,BOOL'),('FillRect','int','HANDLE,const RECT*,HANDLE'),('FrameRect','int','HANDLE,const RECT*,HANDLE'),('DrawTextW','int','HANDLE,const WCHAR*,int,RECT*,UINT'),('DrawFocusRect','BOOL','HANDLE,const RECT*')],
 'DWMAPI.dll':[('DwmSetWindowAttribute','int','HANDLE,DWORD,const void*,DWORD')],
 'WINMM.dll':[('PlaySoundW','BOOL','const WCHAR*,HANDLE,DWORD')],
 'GDI32.dll':[('CreateCompatibleDC','HANDLE','HANDLE'),('CreateDIBSection','HANDLE','HANDLE,const BITMAPINFO*,UINT,void**,HANDLE,DWORD'),('SelectObject','HANDLE','HANDLE,HANDLE'),('DeleteObject','BOOL','HANDLE'),('DeleteDC','BOOL','HANDLE'),('GetStockObject','HANDLE','int'),('CreateSolidBrush','HANDLE','DWORD'),('SetTextColor','DWORD','HANDLE,DWORD'),('SetBkColor','DWORD','HANDLE,DWORD'),('SetBkMode','int','HANDLE,int'),('CreateFontW','HANDLE','int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,const WCHAR*')]
}
IAT_OFFSET=4096; BLOB_SIZE=8192
# Emit ABI function pointer macros, with one terminating null thunk per DLL.
idx=IAT_OFFSET//8; header=['/* Generated; standard Win32 imports. */']
for dll, funcs in GROUPS.items():
 for name, ret, args in funcs:
  header.append(f'#define IMPORT_SLOT_{name} {idx}')
  header.append(f'#define {name} (({ret} (*)({args}))buddy_imports[IMPORT_SLOT_{name}])');idx+=1
 idx+=1
(BUILD/'imports.h').write_text('\n'.join(header)+'\n')
# Sprite contract: six 352x352 transparent GIFs, 13 frames; first == last.
# Pillow seek handles GIF disposal/compositing. Alpha remains transparent.
ASSETS = {'working':140,'done':140,'talking':140,'listening':140,'idle':200,'bored':200}
SOURCE_SIZE = 352
FRAME_COUNT = 13
def convert_frame(im):
 f=im.convert('RGBA').resize((SIZE,SIZE),Image.Resampling.NEAREST)
 b=bytearray()
 for r,g,bb,a in (f.get_flattened_data() if hasattr(f,'get_flattened_data') else f.getdata()):
  b.extend((bb*a//255,g*a//255,r*a//255,a))
 if 0 not in b[3::4] or 255 not in b[3::4]:
  raise ValueError('Each frame must contain transparent background and opaque character pixels')
 return bytes(b)
for kind, duration in ASSETS.items():
 with Image.open(ROOT/'assets'/f'{kind}.gif') as im:
  if im.size!=(SOURCE_SIZE,SOURCE_SIZE) or im.n_frames!=FRAME_COUNT or im.info.get('loop')!=0:
   raise ValueError(f'{kind}: expected {SOURCE_SIZE}x{SOURCE_SIZE}, {FRAME_COUNT} frames and infinite looping')
  frames=[];first=None
  for i in range(im.n_frames):
   im.seek(i)
   if im.info.get('duration')!=duration:
    raise ValueError(f'{kind}: frame {i+1} must be {duration} ms')
   rgba=im.convert('RGBA');raw=rgba.tobytes()
   if i==0: first=raw
   if i==FRAME_COUNT-1 and raw!=first:
    raise ValueError(f'{kind}: first and final decoded RGBA frames must be identical')
   frames.append(convert_frame(im))
  if frames[0]!=frames[-1]: raise ValueError(f'{kind}: compiled loop is not closed')
  (BUILD/f'{kind}.bgra').write_bytes(b''.join(frames))
  print(f'Validated {kind}: {FRAME_COUNT} frames, {duration} ms, exact closed loop')
(BUILD/'assets.S').write_text(' .section .rodata,"a",@progbits\n'+''.join(f' .balign 16\n .global {kind}_frames\n{kind}_frames:\n .incbin "{kind}.bgra"\n' for kind in ASSETS))
(BUILD/'assets.h').write_text(f'#define SPRITE_SIZE {SIZE}\n#define FRAME_COUNT {FRAME_COUNT}\n#define FRAME_MS 140\n#define FRAME_MS_IDLE 200\n#define FRAME_MS_BORED 200\nextern const unsigned char '+','.join(f'{kind}_frames[]' for kind in ASSETS)+';\n')
def run(cmd): subprocess.run(cmd,cwd=BUILD,check=True)
run(['gcc','-c','-mabi=ms','-mcmodel=large','-fshort-wchar','-Os','-Wall','-Wextra','-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-ident','-fno-pic','-fno-pie','-I.','-o','buddy.o',str(ROOT/'buddy.c')])
run(['as','--64','-o','assets.o','assets.S'])
run(['ld','-mi386pep','--subsystem','windows','--major-subsystem-version','6','--minor-subsystem-version','1','--image-base','0x140000000','--dynamicbase','--nxcompat','--high-entropy-va','-e','mainCRTStartup','-s','-o','buddy-unpatched.exe','buddy.o','assets.o'])
# Standard PE manipulation: fill reserved writable section with normal import directory.
b=bytearray((BUILD/'buddy-unpatched.exe').read_bytes()); pe=struct.unpack_from('<I',b,0x3c)[0]
assert b[pe:pe+4]==b'PE\0\0'
sections=struct.unpack_from('<H',b,pe+6)[0]; optsz=struct.unpack_from('<H',b,pe+20)[0]; opt=pe+24
assert struct.unpack_from('<H',b,opt)[0]==0x20b
start=opt+optsz
for i in range(sections):
 h=start+i*40; name=b[h:h+8].rstrip(b'\0'); vs, rva, rs, raw=struct.unpack_from('<IIII',b,h+8)
 if name==b'.buddyim': break
else: raise RuntimeError('import reservation section missing')
assert rs>=BLOB_SIZE and vs>=BLOB_SIZE and struct.unpack_from('<I',b,h+36)[0]&0x80000000
blob=bytearray(BLOB_SIZE); cursor=(len(GROUPS)+1)*20; iat=IAT_OFFSET
for j,(dll,funcs) in enumerate(GROUPS.items()):
 dlloff=cursor; nm=dll.encode()+b'\0';blob[cursor:cursor+len(nm)]=nm;cursor+=len(nm)
 cursor=(cursor+7)&~7; ilt=cursor;cursor+=8*(len(funcs)+1); first=iat
 for name,_,_ in funcs:
  cursor=(cursor+1)&~1; hn=cursor;nm=b'\0\0'+name.encode()+b'\0';blob[cursor:cursor+len(nm)]=nm;cursor+=len(nm)
  struct.pack_into('<Q',blob,iat,rva+hn);struct.pack_into('<Q',blob,ilt,rva+hn);iat+=8;ilt+=8
 iat+=8; struct.pack_into('<IIIII',blob,j*20,rva+ilt-8*len(funcs),0,0,rva+dlloff,rva+first)
assert cursor<IAT_OFFSET and iat<BLOB_SIZE
b[raw:raw+BLOB_SIZE]=blob
# Optional header data-directory slots: imports and IAT.
struct.pack_into('<II',b,opt+112+8,rva,(len(GROUPS)+1)*20)
struct.pack_into('<II',b,opt+112+12*8,rva+IAT_OFFSET,iat-IAT_OFFSET)
# Checksum is optional for ordinary GUI executables; clear stale linker checksum.
struct.pack_into('<I',b,opt+64,0)
OUT.parent.mkdir(parents=True,exist_ok=True);OUT.write_bytes(b)
print(f'Built {OUT.name}: {len(b):,} bytes; {sum(len(x) for x in GROUPS.values())} native imports')
