import {readFileSync,mkdtempSync,writeFileSync,rmSync,existsSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import assert from 'node:assert/strict';
const source=readFileSync(new URL('./common.mjs',import.meta.url),'utf8')+'\nexport {makeChatBridge,makeNotifier};';
const {makeChatBridge,makeNotifier}=await import('data:text/javascript;base64,'+Buffer.from(source).toString('base64'));
const root=mkdtempSync(join(tmpdir(),'gelthan-multi-'));
const executable=join(root,'Gelthan.exe'), events=[], prompts=[];
const send=async(...args)=>{events.push(args);return true;};
const makeMessages=id=>({data:[{info:{role:'user',id:'user-'+id},parts:[{type:'text',text:'Task'}]},{info:{role:'assistant',id:'a-'+id},parts:[{type:'text',text:'Response '+id}]}]});
const messages=new Map(['a','b','c'].map(id=>[id,makeMessages(id)]));
const bridge=makeChatBridge({executable,send,readMessages:async id=>messages.get(id),submitPrompt:async(id,text)=>prompts.push([id,text]),describeSession:async id=>({title:'Project '+id})});
const file=(kind,token)=>join(root,'.gelthan-bridge',kind+'-'+token+'.txt');
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
try{
  await Promise.all(['a','b','c'].map(id=>bridge.publish(id)));
  const map=new Map(events.filter(e=>e[0]==='--response').map(e=>[e[2],e[1]]));
  assert.equal(map.size,3); assert.equal(new Set(map.values()).size,3);
  for(const id of ['a','b','c']){
    assert.equal(readFileSync(file('in',map.get(id))).toString('utf16le'),'Response '+id);
    assert(events.some(e=>e[2]===id&&e[3]==='Project '+id));
  }
  writeFileSync(file('out',map.get('b')),Buffer.from('Reply B','utf16le'));
  writeFileSync(file('out',map.get('a')),Buffer.from('Reply A','utf16le'));
  await bridge.poll();await sleep(30);
  assert.deepEqual(new Map(prompts),new Map([['a','Reply A'],['b','Reply B']]));
  assert(bridge.pending.has(map.get('c')));
  await bridge.publish('a');const old=events.at(-1)[1];
  bridge.invalidate('a');assert(!existsSync(file('in',old)));
  assert(bridge.pending.has(map.get('c')));
  // Completing one session must not erase the other session's response.
  writeFileSync(file('out',map.get('c')),Buffer.from('Reply C','utf16le'));
  await bridge.poll();await sleep(30);assert(prompts.some(p=>p[0]==='c'&&p[1]==='Reply C'));
  // Old publisher cannot reopen a tab once the session changes.
  let release;let gate=new Promise(r=>release=r);
  const race=makeChatBridge({executable,send,readMessages:async()=>{await gate;return makeMessages('race');},submitPrompt:async()=>{}});
  const n=events.length, publishing=race.publish('race');race.invalidate('race');release();await publishing;assert.equal(events.length,n);race.dispose();
  const expired=makeChatBridge({executable,send,readMessages:async id=>makeMessages(id),submitPrompt:async()=>{},expiry:0});
  await expired.publish('expired');const exp=events.at(-1)[1];await sleep(5);await expired.poll();assert(events.some(e=>e[0]==='--expired'&&e[1]===exp));expired.dispose();
  // Fetch failure surfaces as session-scoped error instead of silent holy animation.
  const failed=makeChatBridge({executable,send,readMessages:async()=>[],submitPrompt:async()=>{}});
  await failed.publish('missing');assert.deepEqual(events.at(-1),['--response-error','missing']);failed.dispose();
  const notifier=makeNotifier(send,async id=>({id,title:'Named '+id}));
  await notifier.enqueue({type:'session.status',properties:{sessionID:'named',status:{type:'busy'}}});
  assert.deepEqual(events.at(-1),['--work','named','Named named']);await notifier.dispose();
  console.log('PASS: 3 parallel sessions, titles, independent replies, invalidation, stale-publish race, expiry, visible failure');
}finally{bridge.dispose();rmSync(root,{recursive:true,force:true});}
