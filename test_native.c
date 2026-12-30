/* Linux-hosted unit test of C state logic using mocked Win32 calls.
   This exercises movement, persistence, sound selection, and click behavior.
   It is not a GUI/Windows integration test. */
#define memcpy buddy_memcpy
#define memset buddy_memset
#include "buddy.c"
#undef memcpy
#undef memset
const unsigned char working_frames[FRAME_BYTES*FRAME_COUNT]={0};
const unsigned char done_frames[FRAME_BYTES*FRAME_COUNT]={0};
const unsigned char talking_frames[FRAME_BYTES*FRAME_COUNT]={0};
const unsigned char listening_frames[FRAME_BYTES*FRAME_COUNT]={0};
const unsigned char idle_frames[FRAME_BYTES*FRAME_COUNT]={0};
const unsigned char bored_frames[FRAME_BYTES*FRAME_COUNT]={0};
static POINT cursor;
static RECT workarea={0,0,1920,1040};
static PositionRecord stored;
static int has_record, plays, beeps, audio_ok, wrong_flags;
static WCHAR mock_input[INPUT_CHARS+1], last_path[1200], fixture[256];
static int response_fixture, bridge_written;

static DWORD mock_copy_w(WCHAR*dest,DWORD cap,const WCHAR*s){DWORD i=0;while(s[i]&&i+1<cap){dest[i]=s[i];i++;}dest[i]=0;return i;}
static DWORD fake_module(HANDLE h,WCHAR*dst,DWORD cap){(void)h;return mock_copy_w(dst,cap,L"C:\\Pets with spaces\\Gelthan.exe");}
static DWORD fake_env(const WCHAR*n,WCHAR*dst,DWORD cap){(void)n;return mock_copy_w(dst,cap,L"C:\\Users\\Test\\AppData\\Local");}
static BOOL fake_dir(const WCHAR*p,void*a){(void)p;(void)a;return 1;}
static BOOL fake_cursor(POINT*p){*p=cursor;return 1;}
static HANDLE fake_monitor(const RECT*r,DWORD flags){(void)r;(void)flags;return (HANDLE)1;}
static BOOL fake_info(HANDLE h,MONITORINFO*i){(void)h;i->rcWork=workarea;return 1;}
static HANDLE fake_open(const WCHAR*p,DWORD access,DWORD share,void*sec,DWORD create,DWORD attrs,HANDLE t){copy_w(last_path,p,1200);(void)access;(void)share;(void)sec;(void)attrs;(void)t;if(create==3&&!has_record&&!response_fixture)return INVALID_HANDLE;return (HANDLE)1;}
static BOOL fake_read(HANDLE h,void*p,DWORD n,DWORD*got,void*x){(void)h;(void)x;if(response_fixture&&n>sizeof(stored)){DWORD i=0;while(fixture[i])i++;buddy_memcpy(p,fixture,i*2);*got=i*2;return 1;}if(n!=sizeof(stored)||!has_record)return 0;*(PositionRecord*)p=stored;*got=n;return 1;}
static BOOL fake_write(HANDLE h,const void*p,DWORD n,DWORD*got,void*x){(void)h;(void)x;if(n!=sizeof(stored)){bridge_written=1;*got=n;return 1;}stored=*(const PositionRecord*)p;has_record=1;*got=n;return 1;}
static BOOL fake_close(HANDLE h){(void)h;return 1;}
static BOOL fake_move(const WCHAR*a,const WCHAR*b,DWORD flags){(void)a;(void)flags;copy_w(last_path,b,1200);return 1;}
static int fake_get_text(HANDLE h,WCHAR*dst,int cap){(void)h;return (int)mock_copy_w(dst,(DWORD)cap,mock_input);}
static U64 fake_now=1000;
static U64 tick64(void){return fake_now;}
static BOOL fake_delete(const WCHAR*p){(void)p;has_record=0;return 1;}
static BOOL fake_sys(UINT a,UINT u,void*p,UINT flags){(void)a;(void)u;(void)flags;*(RECT*)p=workarea;return 1;}
static int fake_metrics(int i){return i?1080:1920;}
static BOOL fake_play(const WCHAR*p,HANDLE h,DWORD flags){(void)h;plays++;if(flags!=0x20003u||!eq(p,L"C:\\Pets with spaces\\jobs-done.wav"))wrong_flags++;return audio_ok;}
static BOOL fake_beep(UINT u){(void)u;beeps++;return 1;}
#define MOCK(api,f) buddy_imports[IMPORT_SLOT_##api]=(U64)(f)
#define CHECK(x,n) do {if(!(x))return(n);}while(0)
int main(void){
 MOCK(GetTickCount64,tick64);MOCK(GetWindowTextW,fake_get_text);MOCK(MoveFileExW,fake_move);MOCK(GetModuleFileNameW,fake_module);MOCK(GetEnvironmentVariableW,fake_env);MOCK(CreateDirectoryW,fake_dir);MOCK(GetCursorPos,fake_cursor);MOCK(MonitorFromRect,fake_monitor);MOCK(GetMonitorInfoW,fake_info);MOCK(CreateFileW,fake_open);MOCK(ReadFile,fake_read);MOCK(WriteFile,fake_write);MOCK(CloseHandle,fake_close);MOCK(DeleteFileW,fake_delete);MOCK(SystemParametersInfoW,fake_sys);MOCK(GetSystemMetrics,fake_metrics);MOCK(PlaySoundW,fake_play);MOCK(MessageBeep,fake_beep);
 init_paths();init_bridge();CHECK(eq(bridge_dir,L"C:\\Pets with spaces\\.gelthan-bridge"),20);CHECK(token_valid(L"0123456789abcdef0123456789abcdef"),21);CHECK(!token_valid(L"../bad"),22);CHECK(make_bridge_path(bridge_file,L"in-",L"0123456789abcdef0123456789abcdef"),23);CHECK(eq(bridge_file,L"C:\\Pets with spaces\\.gelthan-bridge\\in-0123456789abcdef0123456789abcdef.txt"),24);CHECK(eq(audio_path,L"C:\\Pets with spaces\\jobs-done.wav"),1);CHECK(eq(position_path,L"C:\\Users\\Test\\AppData\\Local\\OpenCodeBuddy\\position.dat"),2);
 was_visible=1;position_x=100;position_y=200;position_ready=1;cursor=(POINT){120,220};begin_drag();cursor=(POINT){220,320};update_drag();CHECK(drag_moved&&position_x==200&&position_y==300,3);end_drag();CHECK(!hidden&&has_record&&stored.x==200&&stored.y==300,4);
 position_x=position_y=0;position_ready=0;load_position();CHECK(position_ready&&position_x==200&&position_y==300,5);
 workarea=(RECT){-1280,0,0,720};position_x=-1800;position_y=800;clamp_to_work_area();CHECK(position_x==-1280&&position_y==496,6);
 workarea=(RECT){0,0,1920,1040};reset_position();CHECK(!has_record&&position_x==1680&&position_y==804,7);
 hidden=0;cursor=(POINT){100,100};begin_drag();cursor=(POINT){102,101};end_drag();CHECK(!hidden&&resident&&!drag_active&&!has_record,8);
 hidden=0;done_until=500;cursor=(POINT){100,100};begin_drag();end_drag();CHECK(!hidden&&done_until==0,9);
 audio_ok=1;play_done_sound();CHECK(plays==1&&beeps==0&&!wrong_flags,10);
 audio_ok=0;play_done_sound();CHECK(plays==2&&beeps==1,11);muted=1;play_done_sound();CHECK(plays==2&&beeps==1,12);
 /* Two independent tabs; out-of-order responses and replies. */
 clear_chat();session_work(101,L"RAG");session_work(202,L"PLC");CHECK(tab_count()==2,30);
 session_done(202,1000);session_done(101,1000);
 Command ca={0},cb={0};ca.session=101;cb.session=202;
 copy_token(ca.token,L"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");copy_token(cb.token,L"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
 copy_w(ca.name,L"RAG",97);copy_w(cb.name,L"PLC",97);response_fixture=1;
 copy_w(fixture,L"Respuesta del PLC",256);CHECK(accept_response(&cb,3000),31);
 copy_w(fixture,L"Respuesta del RAG",256);CHECK(accept_response(&ca,3000),32);
 int a=find_tab(101),b=find_tab(202);CHECK(a!=b&&eq(tabs[a].body,L"Respuesta del RAG")&&eq(tabs[b].body,L"Respuesta del PLC"),33);
 selected=a;tabs[a].reply=1;chat_input=(HANDLE)1;copy_w(mock_input,L"Borrador RAG",INPUT_CHARS+1);select_tab(b);CHECK(eq(tabs[a].draft,L"Borrador RAG"),34);
 tabs[b].reply=1;copy_w(mock_input,L"Borrador PLC",INPUT_CHARS+1);select_tab(a);CHECK(eq(tabs[b].draft,L"Borrador PLC"),35);
 chat_visible=1;copy_w(mock_input,L"Enviar RAG",INPUT_CHARS+1);send_reply();CHECK(bridge_written&&tabs[a].waiting&&!tabs[b].waiting&&eq(last_path,L"C:\\Pets with spaces\\.gelthan-bridge\\out-aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa.txt"),36);
 notice_reply(cb.token,1);CHECK(tabs[a].waiting&&tabs[b].state==ST_READY,37);
 notice_reply(ca.token,1);CHECK(tabs[a].state==ST_SENT&&tabs[b].state==ST_READY,38);
 chat_visible=0;chat_input=NULL;session_work(101,L"RAG");CHECK(tabs[a].state==ST_WORK&&tabs[b].state==ST_READY,39);CHECK(!accept_response(&ca,4000),40);
 expire_reply(cb.token);CHECK(tabs[b].state==ST_EXPIRED&&tabs[a].state==ST_WORK,41);
 clear_chat();show_demo_response(1000);CHECK(tab_count()==3&&tabs[0].state==ST_DEMO,42);
 /* Idle/boredom state machine. A closed dialogue never speaks. */
 clear_chat();resident=0;hidden=0;demo_until=0;zero(sessions,sizeof(sessions));
 Command cmd={0};cmd.command=CMD_START;fake_now=10000;CHECK(apply(&cmd)==1,50);
 CHECK(choose_animation(fake_now)==ANIM_IDLE,51);
 CHECK(choose_animation(fake_now+119999)==ANIM_IDLE,52);
 CHECK(choose_animation(fake_now+120000)==ANIM_BORED,53);
 fake_now+=120001;click_pet();CHECK(choose_animation(fake_now)==ANIM_IDLE,54);
 cmd.command=CMD_PREVIEW_BORED;CHECK(apply(&cmd)==1&&choose_animation(fake_now)==ANIM_BORED,55);
 cmd.command=CMD_WORK;cmd.session=500;copy_w(cmd.name,L"Concurrent session",97);CHECK(apply(&cmd)==1,56);
 CHECK(choose_animation(fake_now+300000)==ANIM_WORK,57);fake_now+=300000;
 cmd.command=CMD_DONE;CHECK(apply(&cmd)==1,58);CHECK(choose_animation(fake_now)==ANIM_HOLY,59);
 int f=find_tab(500);CHECK(f>=0&&tabs[f].state==ST_FETCH,60);
 /* User closes while fetching; response must not reopen that turn. */
 chat_visible=1;hide_chat();CHECK(tabs[f].dismissed&&!chat_visible,61);
 CHECK(choose_animation(fake_now)==ANIM_IDLE,62);
 fake_now+=2000;copy_w(fixture,L"Late response",256);ca.session=500;
 CHECK(accept_response(&ca,fake_now)==1&&tabs[f].dismissed,63);
 tick_chat(fake_now+1800);CHECK(!chat_visible&&tabs[f].unread&&tabs[f].state==ST_READY,64);
 CHECK(choose_animation(fake_now+1800)==ANIM_IDLE,65);
 chat_visible=1;selected=f;tabs[f].reply=0;CHECK(choose_animation(fake_now)==ANIM_TALK,66);
 tabs[f].reply=1;CHECK(choose_animation(fake_now)==ANIM_LISTEN,67);
 hide_chat();CHECK(choose_animation(fake_now)==ANIM_IDLE,68);CHECK(choose_animation(fake_now+120000)==ANIM_BORED,69);
 /* If another real session is working, closing conversation goes to work, not boredom. */
 mark_work(600);CHECK(choose_animation(fake_now+240000)==ANIM_WORK,70);clear_work(600);
 cmd.command=CMD_HIDE;CHECK(apply(&cmd)==1&&choose_animation(fake_now)==ANIM_HIDDEN,71);
 cmd.command=CMD_START;CHECK(apply(&cmd)==1&&choose_animation(fake_now)==ANIM_IDLE,72);
 CHECK(animation_bank(ANIM_BORED)==bored_frames&&animation_delay(ANIM_BORED)==200,73);
 return 0;
}
