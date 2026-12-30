// Gelthan — managed by install.sh. Local session bridge, no external service.
import { spawn } from 'node:child_process';
import { readFileSync, existsSync, mkdirSync, writeFileSync, renameSync, unlinkSync, statSync } from 'node:fs';
import { homedir } from 'node:os';
import { join, dirname } from 'node:path';
import { randomBytes } from 'node:crypto';
const configHome = process.env.XDG_CONFIG_HOME || join(homedir(), '.config');
const configPath = join(configHome, 'gelthan', 'exe-path');
function configuredExe() { try { const p=readFileSync(configPath,'utf8').trim(); return p&&existsSync(p)?p:null; } catch { return null; } }
function windowsSender(executable=configuredExe()) {
  if (!executable) return async () => false;
  let lastWarn = 0;
  return (command, ...args) => new Promise(resolve => {
    let child, timer, settled=false;
    function finish(ok,detail) {
      if(settled)return; settled=true;clearTimeout(timer);
      if(!ok&&Date.now()-lastWarn>60000){lastWarn=Date.now();console.warn('[Gelthan] No se pudo enviar aviso:',detail);}
      resolve(ok);
    }
    try {
      child=spawn(executable,[command,...args.map(String)],{stdio:'ignore',shell:false});
      child.once('error',e=>finish(false,e.code||'spawn'));
      child.once('close',code=>finish(code===0,`código ${code}`));
      timer=setTimeout(()=>{child.kill();finish(false,'timeout');},12000);
    } catch { finish(false,'spawn'); }
  });
}
function infoFrom(result){return result?.data?.info??result?.data??result?.info??result;}
function parentOf(info){return info?.parentID??info?.parentId??info?.parent?.id??info?.parent?.sessionID??(typeof info?.parent==='string'?info.parent:undefined);}
function evtPayload(event){return event?.properties??event?.data??{};}
function evtID(event,p){const v=p.sessionID??p.sessionId??(typeof p.session==='string'?p.session:undefined)??p.session?.id??p.session?.sessionID??p.info?.id??p.info?.sessionID??(['session.created','session.updated','session.deleted','session.metadata.updated'].includes(event.type)?p.id:undefined)??event?.durable?.aggregateID??event?.durable?.aggregateId;return typeof v==='string'&&v.length<=256?v:null;}
function unwrapMessages(result){const value=result?.data??result;return Array.isArray(value)?value:Array.isArray(value?.messages)?value.messages:[];}
function roleOf(m){return m?.info?.role??m?.role??m?.type;}
function textOf(m){
  const content=m?.parts??m?.content??m?.info?.content;
  const parts=Array.isArray(content)?content:content?[content]:[];
  return parts.filter(p=>p?.type==='text'&&typeof p.text==='string'&&!p.synthetic&&!p.ignored).map(p=>p.text).join('\n\n').trim();
}
function extractLastReply(result){
  const rows=[...unwrapMessages(result)];const stamp=m=>Number(m?.info?.time?.created??m?.time?.created??m?.created);if(rows.length>1&&Number.isFinite(stamp(rows[0]))&&Number.isFinite(stamp(rows.at(-1)))&&stamp(rows[0])>stamp(rows.at(-1)))rows.reverse();let user=null, assistant=null, text='';
  for(const row of rows){const role=roleOf(row);if(role==='user'){user=row;assistant=null;text='';}else if(role==='assistant'){const t=textOf(row);if(t){assistant=row;text=t;}}}
  if(!user||!assistant||!text)return null;
  const info=user.info??user;
  return {text, userID:info.id??null, model:info.model, agent:info.agent};
}
const safeDelete=p=>{try{unlinkSync(p);}catch{}};
const CRLF=s=>s.replace(/\r?\n/g,'\r\n').replace(/\0/g,'');
const wait=ms=>new Promise(r=>setTimeout(r,ms));
function sessionTitle(info,id){const t=typeof info?.title==='string'?info.title.replace(/[\x00-\x1f\x7f]/g,' ').trim().slice(0,96):'';return t||('Sesión '+id.slice(-10));}
async function bounded(fn,ms=5000){let timer;try{return await Promise.race([Promise.resolve().then(fn),new Promise((_,reject)=>{timer=setTimeout(()=>reject(Error('timeout')),ms);})]);}finally{clearTimeout(timer);}}
// One in-memory nonce per displayed response. Never scan/execute unknown files, never auto-retry a prompt.
function makeChatBridge({executable,send,readMessages,submitPrompt,describeSession=null,mayReply=()=>true,expiry=30*60*1000}){
  const dir=executable?join(dirname(executable),'.gelthan-bridge'):null;
  const pending=new Map(),epochs=new Map();let closed=false,polling=false;
  const path=(kind,token)=>join(dir,`${kind}-${token}.txt`);
  function cleanup(token){if(!dir)return;for(const kind of ['in','out','tmp'])safeDelete(path(kind,token));pending.delete(token);}
  function invalidate(id){epochs.set(id,(epochs.get(id)||0)+1);for(const [token,p] of pending)if(p.id===id&&!p.submitting)cleanup(token);}
  async function publish(id){
    if(!dir||closed||!mayReply(id))return;
    invalidate(id);const epoch=epochs.get(id);
    const valid=()=>!closed&&mayReply(id)&&epochs.get(id)===epoch;
    const failure=async()=>{if(valid()){console.warn('[Gelthan] No se pudo recuperar o entregar una respuesta.');await send('--response-error',id);}};
    let reply=null;
    for(let i=0;i<5&&!reply&&valid();i++){
      try{reply=extractLastReply(await bounded(()=>readMessages(id)));}catch{}
      if(!reply&&i<4)await wait(300*(i+1));
    }
    if(!valid())return;
    if(!reply){await failure();return;}
    const token=randomBytes(16).toString('hex');
    let body=CRLF(reply.text),title=sessionTitle(null,id);
    if(describeSession){try{title=sessionTitle(infoFrom(await bounded(()=>describeSession(id),1800)),id);}catch{}}
    if(body.length>60000)body=body.slice(0,59920)+'\r\n\r\n[Respuesta recortada; consulta OpenCode para ver el resto.]';
    if(!valid())return;
    try{
      mkdirSync(dir,{recursive:true,mode:0o700});
      writeFileSync(path('tmp',token),Buffer.from(body,'utf16le'),{flag:'wx',mode:0o600});renameSync(path('tmp',token),path('in',token));
      pending.set(token,{id,reply,created:Date.now(),submitting:false});
      if(!await send('--response',token,id,title)){cleanup(token);await failure();}
    }catch{cleanup(token);await failure();}
  }
  async function poll(){
    if(closed||polling||!dir)return;polling=true;
    try{for(const [token,p] of [...pending]){
      if(p.submitting)continue;
      if(Date.now()-p.created>expiry){cleanup(token);await send('--expired',token);continue;}
      const out=path('out',token);if(!existsSync(out))continue;
      let text='';try{const st=statSync(out);if(st.size>16384||st.size%2!==0)throw Error('tamaño');text=readFileSync(out).toString('utf16le').replace(/\0/g,'').trim();}catch{}safeDelete(out);
      if(!text||!mayReply(p.id)){cleanup(token);await send('--reply-error',token);continue;}
      p.submitting=true;
      // Refuse stale conversations if a new user turn has already been added in the terminal.
      try{const current=extractLastReply(await bounded(()=>readMessages(p.id)));if(!current||typeof p.reply.userID!=='string'||current.userID!==p.reply.userID||!mayReply(p.id))throw Error('stale');}
      catch{cleanup(token);await send('--reply-error',token);continue;}
      // Submission is explicitly initiated by Windows' Send button; never retry automatically.
      void (async()=>{try{await submitPrompt(p.id,text,p.reply);await send('--reply-sent',token);}catch{await send('--reply-error',token);}finally{cleanup(token);}})();
    }}finally{polling=false;}
  }
  const timer=dir?setInterval(()=>void poll(),350):null;timer?.unref?.();
  return {publish,invalidate,poll,dispose(){closed=true;if(timer)clearInterval(timer);for(const token of [...pending.keys()])cleanup(token);},pending};
}
function makeNotifier(send, lookup=async()=>undefined, chatOptions=null){
  const active=new Set(),children=new Map(),failed=new Set(),titles=new Map();let queue=Promise.resolve(),disposed=false;
  const chat=chatOptions?makeChatBridge({...chatOptions,send,describeSession:lookup,mayReply:id=>!disposed&&!active.has(id)&&!failed.has(id)}):null;
  async function root(id,p){if(p.parentID||p.parentId){children.set(id,true);return false;}if(children.has(id))return !children.get(id);let timer;try{const info=infoFrom(await Promise.race([lookup(id),new Promise(resolve=>{timer=setTimeout(()=>resolve(undefined),1800);})]));if(info&&typeof info==='object'){if(typeof info.title==='string')titles.set(id,sessionTitle(info,id));const child=Boolean(parentOf(info));children.set(id,child);return !child;}}catch{}finally{clearTimeout(timer);}return true;}
  async function handle(event){
    if(!event||typeof event.type!=='string')return;const p=evtPayload(event),id=evtID(event,p),type=event.type;if(!id)return;
    if(['session.created','session.updated','session.metadata.updated'].includes(type)){const info=p.info??p.session??p;if(typeof info.title==='string')titles.set(id,sessionTitle(info,id));if(type==='session.created'||parentOf(info)||Object.hasOwn(info,'parentID')||Object.hasOwn(info,'parentId'))children.set(id,Boolean(parentOf(info)));return;}
    const status=typeof p.status==='string'?p.status:p.status?.type??p.status?.tag??p.type;
    const work=type==='session.execution.started'||(type==='session.status'&&['busy','retry','running'].includes(status));
    const done=type==='session.idle'||type==='session.execution.succeeded'||(type==='session.status'&&status==='idle');
    const fail=['session.error','session.execution.failed','session.execution.interrupted','session.deleted'].includes(type);
    if(!work&&!done&&!fail)return;if(!await root(id,p))return;
    if(work){failed.delete(id);chat?.invalidate(id);if(!active.has(id)){if(await send('--work',id,titles.get(id)||sessionTitle(null,id))!==false)active.add(id);}}
    else if(fail){failed.add(id);chat?.invalidate(id);if(active.delete(id))await send('--clear',id);}
    else if(done&&active.delete(id)&&!failed.has(id)){await send('--done',id);if(chat)void chat.publish(id);}
  }
  function enqueue(event){if(disposed)return queue;if(!['session.created','session.updated','session.metadata.updated','session.deleted','session.status','session.idle','session.error','session.execution.started','session.execution.succeeded','session.execution.failed','session.execution.interrupted'].includes(event?.type))return queue;queue=queue.then(()=>handle(event)).catch(e=>console.warn('[Gelthan] Evento ignorado:',e?.message||'error'));return queue;}
  async function dispose(){disposed=true;chat?.dispose();await queue;for(const id of active)await send('--clear',id);active.clear();}
  return{enqueue,dispose,chat};
}
