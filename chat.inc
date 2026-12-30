/* Gelthan chat: one independent tab per session, bounded local state and
   native UTF-16LE controls. No browser, HTML, external services or rich-text execution. */
#define WM_COMMAND 0x0111
#define WM_SIZE 0x0005
#define WM_SETFONT 0x0030
#define WM_DRAWITEM 0x002B
#define WM_CTLCOLORSTATIC 0x0138
#define WM_CTLCOLOREDIT 0x0133
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_VSCROLL 0x00200000u
#define WS_TABSTOP 0x00010000u
#define WS_OVERLAPPEDWINDOW 0x00CF0000u
#define ES_MULTILINE 0x0004u
#define ES_AUTOVSCROLL 0x0040u
#define ES_READONLY 0x0800u
#define ES_WANTRETURN 0x1000u
#define BS_OWNERDRAW 0x000Bu
#define ID_REPLY 101
#define ID_SEND 102
#define ID_CLOSE_CHAT 103
#define ID_THEME 104
#define ID_PREV 105
#define ID_NEXT 106
#define ID_TAB 110
#define TAB_PAGE 3
#define RESPONSE_CHARS 65536
#define INPUT_CHARS 8192
#define TITLE_CHARS 97
#define ST_WORK 1
#define ST_FETCH 2
#define ST_READY 3
#define ST_SENT 4
#define ST_ERROR 5
#define ST_EXPIRED 6
#define ST_DEMO 7
#define RGB(r,g,b) ((DWORD)((r)|((g)<<8)|((b)<<16)))
typedef struct {UINT CtlType,CtlID,itemID,itemAction,itemState;HANDLE hwndItem,hDC;RECT rcItem;U64 itemData;} DRAWITEM;
_Static_assert(sizeof(DRAWITEM)==64,"DRAWITEMSTRUCT ABI");
typedef struct {U64 id,due,fetch_until;int state,pending,unread,reply,waiting,send_error,dismissed;WCHAR token[33],name[TITLE_CHARS],body[RESPONSE_CHARS],draft[INPUT_CHARS+1];} ChatTab;
static ChatTab tabs[MAX_SESSIONS];
static int selected=-1,tab_page,chat_visible,chat_registered;
static const WCHAR chat_class[]=L"Gelthan.Conversation.1";
static HANDLE chat_win,chat_header,chat_body,chat_input,chat_reply_button,chat_send_button,chat_close_button,chat_status,chat_theme,chat_prev,chat_next,chat_tabs[TAB_PAGE],chat_font,small_font,header_font;
static HANDLE bg_brush,field_brush,button_brush,active_brush,accent_brush;
typedef struct {DWORD bg,field,text,muted,accent,button,active;const WCHAR*name;} Palette;
static const Palette palettes[]={
 {RGB(24,22,32),RGB(37,34,46),RGB(238,226,197),RGB(183,167,137),RGB(226,181,96),RGB(54,47,63),RGB(92,66,34),L"Forja"},
 {RGB(17,26,34),RGB(26,39,48),RGB(221,237,240),RGB(165,190,197),RGB(110,206,214),RGB(34,54,64),RGB(39,82,92),L"Espectral"},
 {RGB(225,210,177),RGB(249,238,211),RGB(49,39,29),RGB(92,74,51),RGB(133,79,31),RGB(211,191,149),RGB(193,154,92),L"Pergamino"}
};
static int theme;
static WCHAR bridge_dir[1100],bridge_file[1200],bridge_temp[1200],theme_path[1100];
static LRESULT chat_proc(HANDLE h,UINT m,U64 wp,I64 lp);
static void render(void);
static int token_valid(const WCHAR*s){for(int i=0;i<32;i++){WCHAR ch=s[i];if(!((ch>=L'0'&&ch<=L'9')||(ch>=L'a'&&ch<=L'f')))return 0;}return s[32]==0;}
static void copy_w(WCHAR*d,const WCHAR*s,int cap){int i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static void copy_token(WCHAR*d,const WCHAR*s){copy_w(d,s,33);}
static ChatTab* current_tab(void){return selected>=0&&selected<MAX_SESSIONS&&tabs[selected].id?&tabs[selected]:NULL;}
static int find_tab(U64 id){if(id)for(int i=0;i<MAX_SESSIONS;i++)if(tabs[i].id==id)return i;return -1;}
static int find_token(const WCHAR*token){if(!token_valid(token))return -1;for(int i=0;i<MAX_SESSIONS;i++)if(tabs[i].id&&eq(tabs[i].token,token))return i;return -1;}
static int tab_count(void){int n=0;for(int i=0;i<MAX_SESSIONS;i++)if(tabs[i].id)n++;return n;}
static int nth_tab(int n){for(int i=0;i<MAX_SESSIONS;i++)if(tabs[i].id&&n--==0)return i;return -1;}
static int ordinal(int idx){int n=0;for(int i=0;i<idx;i++)if(tabs[i].id)n++;return n;}
static void default_name(ChatTab*t){const WCHAR hex[]=L"0123456789abcdef";copy_w(t->name,L"Sesión ",TITLE_CHARS);for(int i=0;i<6;i++)t->name[7+i]=hex[(t->id>>(4*(5-i)))&15];t->name[13]=0;}
static int ensure_tab(U64 id,const WCHAR*name){int i=find_tab(id);if(i<0){for(i=0;i<MAX_SESSIONS&&tabs[i].id;i++);if(i==MAX_SESSIONS)return -1;zero(&tabs[i],sizeof(tabs[i]));tabs[i].id=id;default_name(&tabs[i]);if(selected<0)selected=i;}if(name&&name[0])copy_w(tabs[i].name,name,TITLE_CHARS);return i;}
static void init_bridge(void){
 DWORD n=GetModuleFileNameW(NULL,bridge_dir,1100);if(!n||n>=1100){bridge_dir[0]=0;return;}
 while(n&&bridge_dir[n-1]!=L'\\'&&bridge_dir[n-1]!=L'/')n--;
 bridge_dir[n]=0;
 if(!append_w(bridge_dir,1100,L".gelthan-bridge"))bridge_dir[0]=0;
 if(position_path[0]){copy_w(theme_path,position_path,1100);n=0;while(theme_path[n])n++;while(n&&theme_path[n-1]!=L'\\')n--;theme_path[n]=0;if(!append_w(theme_path,1100,L"gelthan-theme.dat"))theme_path[0]=0;}
}
static int make_bridge_path(WCHAR*dst,const WCHAR*prefix,const WCHAR*token){if(!bridge_dir[0]||!token_valid(token))return 0;dst[0]=0;return append_w(dst,1200,bridge_dir)&&append_w(dst,1200,L"\\")&&append_w(dst,1200,prefix)&&append_w(dst,1200,token)&&append_w(dst,1200,L".txt");}
static int read_response(const WCHAR*token,WCHAR*body){
 if(!make_bridge_path(bridge_file,L"in-",token))return 0;
 HANDLE f=CreateFileW(bridge_file,0x80000000u,1,NULL,3,0x80,NULL);if(f==INVALID_HANDLE)return 0;
 DWORD n=0;BOOL ok=ReadFile(f,body,(RESPONSE_CHARS-1)*2,&n,NULL);CloseHandle(f);DeleteFileW(bridge_file);
 if(!ok||!n||(n&1)){body[0]=0;return 0;}body[n/2]=0;return 1;
}
static void save_theme(void){if(!theme_path[0])return;HANDLE f=CreateFileW(theme_path,0x40000000u,1,NULL,2,0x80,NULL);if(f==INVALID_HANDLE)return;DWORD n;DWORD t=theme;WriteFile(f,&t,4,&n,NULL);CloseHandle(f);}
static void load_theme(void){if(!theme_path[0])return;HANDLE f=CreateFileW(theme_path,0x80000000u,1,NULL,3,0x80,NULL);if(f==INVALID_HANDLE)return;DWORD n=0,t=0;if(ReadFile(f,&t,4,&n,NULL)&&n==4&&t<3)theme=t;CloseHandle(f);}
static void refresh_theme(void){
 HANDLE old[]={bg_brush,field_brush,button_brush,active_brush,accent_brush};const Palette*p=&palettes[theme];
 bg_brush=CreateSolidBrush(p->bg);field_brush=CreateSolidBrush(p->field);button_brush=CreateSolidBrush(p->button);active_brush=CreateSolidBrush(p->active);accent_brush=CreateSolidBrush(p->accent);
 if(chat_win){BOOL dark=theme!=2;DwmSetWindowAttribute(chat_win,20,&dark,sizeof(dark));InvalidateRect(chat_win,NULL,1);HANDLE controls[]={chat_header,chat_body,chat_input,chat_status,chat_theme,chat_reply_button,chat_send_button,chat_close_button,chat_prev,chat_next,chat_tabs[0],chat_tabs[1],chat_tabs[2]};for(int i=0;i<13;i++)if(controls[i])InvalidateRect(controls[i],NULL,1);}
 for(int i=0;i<5;i++)if(old[i])DeleteObject(old[i]);
}
static const WCHAR* status_text(ChatTab*t){if(!t)return L"No hay sesiones abiertas.";if(t->waiting)return L"Enviando a esta sesión…";if(t->send_error)return L"No se confirmó el envío. Revisa OpenCode antes de reenviar.";switch(t->state){case ST_WORK:return L"Gelthan está trabajando en esta sesión.";case ST_FETCH:return L"Recuperando la respuesta…";case ST_READY:return t->reply?L"Escribe tu siguiente instrucción.":L"La Luz me guía. Tarea completada.";case ST_SENT:return L"Instrucción enviada. Esperando a OpenCode.";case ST_ERROR:return L"No se pudo completar o recuperar esta tarea. Revisa la terminal.";case ST_EXPIRED:return L"Esta respuesta ya no permite enviar; continúa en la terminal.";case ST_DEMO:return t->send_error?L"Demostración: no se ha enviado nada.":L"Demostración local · sin consumo de tokens.";}return L"";}
static const WCHAR* tab_prefix(ChatTab*t){if(t->unread)return L"* ";if(t->state==ST_WORK||t->state==ST_FETCH||t->state==ST_SENT||t->waiting)return L"… ";if(t->state==ST_ERROR||t->state==ST_EXPIRED||t->send_error)return L"! ";return L"✓ ";}
static int can_reply(ChatTab*t){return t&&(t->state==ST_READY||t->state==ST_DEMO)&&!t->waiting&&!t->send_error;}
static void save_draft(void){ChatTab*t=current_tab();if(t&&chat_input&&t->reply)GetWindowTextW(chat_input,t->draft,INPUT_CHARS+1);}
static void normalize_page(void){int n=tab_count();if(tab_page<0)tab_page=0;if(tab_page>=n)tab_page=n?((n-1)/TAB_PAGE)*TAB_PAGE:0;}
static void refresh_tabs(void){
 if(!chat_win)return;
 normalize_page();int n=tab_count();
 for(int j=0;j<TAB_PAGE;j++){int i=nth_tab(tab_page+j);if(i<0){ShowWindow(chat_tabs[j],0);continue;}WCHAR label[110]={0};append_w(label,110,tab_prefix(&tabs[i]));append_w(label,110,tabs[i].name);SetWindowTextW(chat_tabs[j],label);ShowWindow(chat_tabs[j],5);InvalidateRect(chat_tabs[j],NULL,1);}
 EnableWindow(chat_prev,tab_page>0);EnableWindow(chat_next,tab_page+TAB_PAGE<n);InvalidateRect(chat_prev,NULL,1);InvalidateRect(chat_next,NULL,1);
}
static void layout_chat(void){
 if(!chat_win||!chat_body)return;
 RECT r={0};GetClientRect(chat_win,&r);int w=r.right,h=r.bottom;if(w<340)w=340;if(h<270)h=270;
 ChatTab*t=current_tab();int reply=t&&t->reply;int bar=h-42,bodybottom=reply?bar-120:bar-30,tabw=(w-84)/TAB_PAGE;
 MoveWindow(chat_header,14,8,w-150,26,1);MoveWindow(chat_theme,w-128,8,114,25,1);
 MoveWindow(chat_prev,14,38,25,27,1);for(int j=0;j<TAB_PAGE;j++)MoveWindow(chat_tabs[j],42+j*tabw,38,tabw-4,27,1);MoveWindow(chat_next,w-38,38,24,27,1);
 MoveWindow(chat_body,14,73,w-28,bodybottom-73,1);MoveWindow(chat_input,14,bodybottom+6,w-28,66,1);
 MoveWindow(chat_status,14,bar-26,w-28,23,1);MoveWindow(chat_reply_button,14,bar,130,28,1);
 MoveWindow(chat_send_button,w-244,bar,90,28,1);MoveWindow(chat_close_button,w-148,bar,134,28,1);
 ShowWindow(chat_input,reply?5:0);ShowWindow(chat_reply_button,reply?0:5);ShowWindow(chat_send_button,reply?5:0);
}
static void theme_label(void){WCHAR label[40]={0};copy_w(label,L"Tema: ",40);append_w(label,40,palettes[theme].name);SetWindowTextW(chat_theme,label);}
static void refresh_current(void){
 if(!chat_win)return;
 ChatTab*t=current_tab();WCHAR heading[140]={0};copy_w(heading,L"Gelthan  ·  ",140);if(t)append_w(heading,140,t->name);else append_w(heading,140,L"Conversaciones");SetWindowTextW(chat_header,heading);
 SetWindowTextW(chat_body,t&&t->body[0]?t->body:L"Cuando termine esta sesión, aquí aparecerá su respuesta.");
 SetWindowTextW(chat_input,t?t->draft:L"");SetWindowTextW(chat_status,status_text(t));
 EnableWindow(chat_reply_button,can_reply(t));EnableWindow(chat_send_button,can_reply(t));EnableWindow(chat_input,t&&!t->waiting);
 EnableWindow(chat_close_button,t!=NULL);theme_label();layout_chat();refresh_tabs();
}
static HANDLE child_control(const WCHAR*cl,const WCHAR*label,DWORD ex,DWORD style,int id){
 HANDLE h=CreateWindowExW(ex,cl,label,WS_CHILD|WS_VISIBLE|style,0,0,10,10,chat_win,(HANDLE)(I64)id,GetModuleHandleW(NULL),NULL);
 if(h)SendMessageW(h,WM_SETFONT,(U64)(id?small_font:chat_font),1);
 return h;
}
static int ensure_chat(void){
 if(chat_win)return 1;
 if(!chat_registered){WNDCLASSEX wc;zero(&wc,sizeof(wc));wc.cbSize=sizeof(wc);wc.lpfnWndProc=chat_proc;wc.hInstance=GetModuleHandleW(NULL);wc.hCursor=LoadCursorW(NULL,(const WCHAR*)32512);wc.hbrBackground=NULL;wc.lpszClassName=chat_class;if(!RegisterClassExW(&wc))return 0;chat_registered=1;}
 if(!bg_brush)refresh_theme();
 chat_font=CreateFontW(-17,0,0,0,400,0,0,0,1,0,0,5,0,L"Segoe UI");
 small_font=CreateFontW(-15,0,0,0,600,0,0,0,1,0,0,5,0,L"Segoe UI");
 if(!chat_font)chat_font=GetStockObject(17);
 if(!small_font)small_font=GetStockObject(17);
 header_font=CreateFontW(-19,0,0,0,700,0,0,0,1,0,0,5,0,L"Georgia");if(!header_font)header_font=chat_font;
 chat_win=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_TOPMOST,chat_class,L"Gelthan — Conversaciones",WS_OVERLAPPEDWINDOW,0,0,550,472,win,NULL,GetModuleHandleW(NULL),NULL);if(!chat_win)return 0;
 chat_header=child_control(L"STATIC",L"Gelthan",0,0x4000u,0);if(chat_header)SendMessageW(chat_header,WM_SETFONT,(U64)header_font,1);
 chat_body=child_control(L"EDIT",L"",0,WS_VSCROLL|WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|ES_READONLY,0);
 chat_input=child_control(L"EDIT",L"",0,WS_VSCROLL|WS_TABSTOP|ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN,0);
 chat_status=child_control(L"STATIC",L"",0,0x4000u,0);
 #define BUTTON(label,id) child_control(L"BUTTON",label,0,WS_TABSTOP|BS_OWNERDRAW,id)
 chat_reply_button=BUTTON(L"Responder",ID_REPLY);chat_send_button=BUTTON(L"Enviar",ID_SEND);chat_close_button=BUTTON(L"Cerrar pestaña",ID_CLOSE_CHAT);
 chat_theme=BUTTON(palettes[theme].name,ID_THEME);chat_prev=BUTTON(L"‹",ID_PREV);chat_next=BUTTON(L"›",ID_NEXT);
 for(int j=0;j<TAB_PAGE;j++)chat_tabs[j]=BUTTON(L"",ID_TAB+j);
 #undef BUTTON
 if(!chat_header||!chat_body||!chat_input||!chat_status||!chat_reply_button||!chat_send_button||!chat_close_button||!chat_theme||!chat_prev||!chat_next||!chat_tabs[0]||!chat_tabs[1]||!chat_tabs[2]){DestroyWindow(chat_win);chat_win=NULL;return 0;}
 SendMessageW(chat_body,0x00C5,RESPONSE_CHARS-1,0);SendMessageW(chat_input,0x00C5,INPUT_CHARS,0);
 SendMessageW(chat_body,0x00D3,3,(I64)(8|(8<<16)));SendMessageW(chat_input,0x00D3,3,(I64)(8|(8<<16)));refresh_theme();layout_chat();return 1;
}
static void place_chat(void){
 if(!chat_win)return;
 RECT sprite={position_x,position_y,position_x+SPRITE_SIZE,position_y+SPRITE_SIZE},r={0};HANDLE mon=MonitorFromRect(&sprite,2);MONITORINFO mi;zero(&mi,sizeof(mi));mi.cbSize=sizeof(mi);
 GetWindowRect(chat_win,&r);int w=r.right-r.left,h=r.bottom-r.top;if(w<340)w=550;if(h<270)h=472;
 int x=position_x-w-12,y=position_y+SPRITE_SIZE-h;if(mon&&GetMonitorInfoW(mon,&mi)){if(x<mi.rcWork.left)x=position_x+SPRITE_SIZE+12;if(x+w>mi.rcWork.right)x=position_x;y=clamp_value(y,mi.rcWork.top,mi.rcWork.bottom-h);x=clamp_value(x,mi.rcWork.left,mi.rcWork.right-w);}
 SetWindowPos(chat_win,(HANDLE)(I64)-1,x,y,w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
}
static void select_tab(int i){if(i<0||i>=MAX_SESSIONS||!tabs[i].id)return;save_draft();selected=i;tabs[i].unread=0;tab_page=(ordinal(i)/TAB_PAGE)*TAB_PAGE;refresh_current();last_state=0;}
static void show_chat(void){if(!tab_count()||!ensure_chat())return;note_interaction(GetTickCount64());if(!current_tab())selected=nth_tab(0);if(current_tab())current_tab()->unread=0;chat_visible=1;hidden=0;tab_page=(ordinal(selected)/TAB_PAGE)*TAB_PAGE;refresh_current();if(!position_ready)default_position();place_chat();ShowWindow(chat_win,4);}
static void hide_chat(void){
 save_draft();chat_visible=0;
 /* A late response to the turn the user just dismissed must not reopen the window.
    A subsequent work/done event resets the flag for that session. */
 for(int i=0;i<MAX_SESSIONS;i++)if(tabs[i].id&&tabs[i].state!=ST_WORK&&tabs[i].state!=ST_SENT)tabs[i].dismissed=1;
 if(chat_win)ShowWindow(chat_win,0);
 rest_pet(GetTickCount64());
}
static void clear_chat(void){hide_chat();zero(tabs,sizeof(tabs));selected=-1;tab_page=0;}
static void begin_reply(void){note_interaction(GetTickCount64());ChatTab*t=current_tab();if(!chat_visible||!can_reply(t))return;t->reply=1;layout_chat();SetWindowTextW(chat_status,status_text(t));SetForegroundWindow(chat_win);SetFocus(chat_input);last_state=0;}
static void close_tab(void){ChatTab*t=current_tab();if(!t)return;if(t->state==ST_WORK||t->state==ST_FETCH||t->waiting){hide_chat();return;}zero(t,sizeof(*t));selected=nth_tab(0);if(selected<0){hide_chat();done_until=0;}else{tab_page=(ordinal(selected)/TAB_PAGE)*TAB_PAGE;refresh_current();}last_state=0;}
static void mark_reply_error(int i){if(i<0)return;ChatTab*t=&tabs[i];if(!t->waiting)return;t->waiting=0;t->send_error=1;t->reply=1;if(i==selected){save_draft();refresh_current();}else refresh_tabs();}
static void send_reply(void){
 ChatTab*t=current_tab();if(!chat_visible||!t||!t->reply||!can_reply(t))return;save_draft();int len=0,nonempty=0;while(t->draft[len]){if(t->draft[len]>32)nonempty=1;len++;}if(!nonempty)return;
 if(t->state==ST_DEMO){SetWindowTextW(chat_status,L"Demostración: no se ha enviado ninguna instrucción.");return;}
 t->waiting=1;
 if(!make_bridge_path(bridge_temp,L"tmp-",t->token)||!make_bridge_path(bridge_file,L"out-",t->token)){mark_reply_error(selected);return;}
 HANDLE f=CreateFileW(bridge_temp,0x40000000u,0,NULL,2,0x80,NULL);if(f==INVALID_HANDLE){mark_reply_error(selected);return;}
 DWORD n=0;BOOL ok=WriteFile(f,t->draft,(DWORD)len*2,&n,NULL);CloseHandle(f);
 if(!ok||n!=(DWORD)len*2||!MoveFileExW(bridge_temp,bridge_file,1)){DeleteFileW(bridge_temp);mark_reply_error(selected);return;}
 t->due=GetTickCount64()+30000;refresh_current();
}
static void notify_tab(int i){if(i<0)return;if(i!=selected)tabs[i].unread=1;if(i==selected){save_draft();refresh_current();}else refresh_tabs();}
static void session_work(U64 id,const WCHAR*name){
 int i=ensure_tab(id,name);if(i<0)return;ChatTab*t=&tabs[i];if(i==selected)save_draft();
 /* A work event invalidates only this tab's old response token, not other tabs. */
 if(t->state!=ST_WORK){if(t->waiting||t->state==ST_SENT)t->draft[0]=0;t->state=ST_WORK;t->dismissed=0;t->waiting=t->send_error=t->pending=t->reply=0;t->token[0]=0;t->due=0;t->body[0]=0;}
 if(i==selected)refresh_current();else refresh_tabs();
}
static void session_done(U64 id,U64 now){
 int i=ensure_tab(id,NULL);if(i<0)return;ChatTab*t=&tabs[i];if(i==selected)save_draft();t->state=ST_FETCH;t->dismissed=0;t->reply=t->waiting=t->send_error=0;t->token[0]=0;t->body[0]=0;t->pending=1;t->due=now+1800;t->fetch_until=now+45000;if(i==selected)refresh_current();else refresh_tabs();
}
static void session_error(U64 id,const WCHAR*message){int i=find_tab(id);if(i<0)return;ChatTab*t=&tabs[i];if(i==selected)save_draft();t->state=ST_ERROR;t->fetch_until=0;t->waiting=t->reply=t->send_error=0;t->token[0]=0;copy_w(t->body,message,RESPONSE_CHARS);if(!chat_visible&&!t->dismissed){t->pending=1;t->due=GetTickCount64();}notify_tab(i);}
static int accept_response(const Command*c,U64 now){
 int i=ensure_tab(c->session,c->name);if(i<0||!token_valid(c->token))return 0;ChatTab*t=&tabs[i];if(t->state==ST_WORK)return 0;
 if(i==selected)save_draft();
 if(!read_response(c->token,t->body)){session_error(c->session,L"No se pudo leer el archivo de respuesta. Comprueba el puente local de Gelthan.");return 0;}
 copy_token(t->token,c->token);t->state=ST_READY;t->fetch_until=0;t->waiting=t->send_error=0;t->reply=t->draft[0]!=0;t->pending=1;if(t->due<now||t->due>now+1800)t->due=now;notify_tab(i);hidden=0;return 1;
}
static void notice_reply(const WCHAR*token,int sent){int i=find_token(token);if(i<0)return;ChatTab*t=&tabs[i];if(!t->waiting)return;if(!sent){mark_reply_error(i);return;}t->waiting=t->reply=0;t->state=ST_SENT;t->draft[0]=0;t->token[0]=0;t->due=0;if(i==selected)refresh_current();else refresh_tabs();}
static void expire_reply(const WCHAR*token){int i=find_token(token);if(i<0)return;ChatTab*t=&tabs[i];if(t->waiting){mark_reply_error(i);return;}if(i==selected)save_draft();t->state=ST_EXPIRED;t->token[0]=0;notify_tab(i);}
static void show_demo_response(U64 now){
 const WCHAR*names[]={L"Proyecto RAG",L"Automatización",L"API · pruebas"};const WCHAR*msgs[]={L"La Luz me guía. He completado la revisión del RAG.\r\n\r\nEsta pestaña tiene su propio borrador. Puedes escribir una instrucción, cambiar de sesión y volver.",L"He revisado la lógica de automatización.\r\n\r\nPuedes alternar entre las sesiones sin perder tu texto.",L"Las pruebas de la API han terminado.\r\n\r\nTodos estos datos son ficticios: la demo no contacta con OpenCode."};
 clear_chat();for(int j=0;j<3;j++){int i=ensure_tab((U64)(j+1),names[j]);ChatTab*t=&tabs[i];t->state=ST_DEMO;copy_w(t->body,msgs[j],RESPONSE_CHARS);t->pending=1;t->due=now+1800;}selected=0;
}
static void tick_chat(U64 now){int open=-1;for(int i=0;i<MAX_SESSIONS;i++){ChatTab*t=&tabs[i];if(!t->id)continue;if(t->pending&&now>=t->due&&!drag_active){t->pending=0;if(!chat_visible&&!t->dismissed)open=i;else if(i!=selected||!chat_visible){t->unread=1;refresh_tabs();}}if(t->waiting&&now>=t->due)mark_reply_error(i);if(t->state==ST_FETCH&&t->fetch_until&&now>=t->fetch_until){t->fetch_until=0;session_error(t->id,L"No llegó la respuesta de OpenCode. Comprueba que el plugin Gelthan está instalado y que OpenCode sigue abierto.");}}if(open>=0){/* choose earliest completed tab, avoid stealing active draft */if(current_tab()&&current_tab()->state==ST_DEMO)open=selected;selected=open;show_chat();}}
static LRESULT chat_proc(HANDLE h,UINT m,U64 wp,I64 lp){switch(m){
 case 0x0024:{POINT*mm=(POINT*)lp;if(mm){mm[3].x=420;mm[3].y=360;}return 0;}
 case WM_SIZE:if(chat_win)layout_chat();return 0;
 case 0x0014:{RECT r={0};GetClientRect(h,&r);FillRect((HANDLE)wp,&r,bg_brush);RECT line={14,69,r.right-14,70};FillRect((HANDLE)wp,&line,accent_brush);return 1;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLOREDIT:{const Palette*p=&palettes[theme];int field=(HANDLE)lp==chat_body||(HANDLE)lp==chat_input;SetTextColor((HANDLE)wp,field?p->text:((HANDLE)lp==chat_status?p->muted:p->accent));SetBkColor((HANDLE)wp,field?p->field:p->bg);return (LRESULT)(field?field_brush:bg_brush);}
 case WM_DRAWITEM:{DRAWITEM*d=(DRAWITEM*)lp;if(!d)return 0;const Palette*p=&palettes[theme];int id=d->CtlID;int active=id>=ID_TAB&&id<ID_TAB+TAB_PAGE&&nth_tab(tab_page+id-ID_TAB)==selected;RECT r=d->rcItem;FillRect(d->hDC,&r,active?active_brush:button_brush);if(active||id==ID_SEND||id==ID_REPLY)FrameRect(d->hDC,&r,accent_brush);WCHAR label[160]={0};GetWindowTextW(d->hwndItem,label,160);SetTextColor(d->hDC,(d->itemState&4)?p->muted:p->text);SetBkMode(d->hDC,1);SelectObject(d->hDC,small_font);r.left+=5;r.right-=5;DrawTextW(d->hDC,label,-1,&r,0x0001|0x0004|0x0020|0x8000|0x0800);if(d->itemState&0x10){r.left++;r.right--;r.top+=3;r.bottom-=3;DrawFocusRect(d->hDC,&r);}return 1;}
 case WM_COMMAND:{UINT id=(UINT)(wp&0xffff);if(id>=ID_REPLY&&id<ID_TAB+TAB_PAGE)note_interaction(GetTickCount64());if(id==ID_REPLY){begin_reply();return 0;}if(id==ID_SEND){send_reply();return 0;}if(id==ID_CLOSE_CHAT){close_tab();return 0;}if(id==ID_THEME){theme=(theme+1)%3;save_theme();refresh_theme();theme_label();return 0;}if(id==ID_PREV){tab_page-=TAB_PAGE;refresh_tabs();return 0;}if(id==ID_NEXT){tab_page+=TAB_PAGE;refresh_tabs();return 0;}if(id>=ID_TAB&&id<ID_TAB+TAB_PAGE){select_tab(nth_tab(tab_page+id-ID_TAB));return 0;}break;}
 case WM_CLOSE:hide_chat();return 0;
 default:break;}return DefWindowProcW(h,m,wp,lp);}
