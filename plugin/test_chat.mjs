import {readFileSync,mkdtempSync,writeFileSync,existsSync,rmSync} from 'node:fs';
import {tmpdir} from 'node:os';
import {join} from 'node:path';
import assert from 'node:assert/strict';
const source=readFileSync(new URL('./common.mjs',import.meta.url),'utf8')+'\nexport {extractLastReply,makeChatBridge};';
const {extractLastReply,makeChatBridge}=await import('data:text/javascript;base64,'+Buffer.from(source).toString('base64'));
const v1={data:[{info:{role:'user',id:'u1',model:{providerID:'test',modelID:'m'},agent:'build'},parts:[{type:'text',text:'Hola'}]},{info:{role:'assistant',id:'a1'},parts:[{type:'reasoning',text:'No mostrar'},{type:'text',text:'Respuesta final'},{type:'tool',text:'No mostrar'}]}]};
const v2=[{type:'user',id:'u2',text:'Hola'},{type:'assistant',id:'a2',content:[{type:'reasoning',text:'No mostrar'},{type:'text',text:'Texto V2'}]},{type:'idle',outcome:'succeeded'}];
assert.equal(extractLastReply(v1).text,'Respuesta final');assert.equal(extractLastReply(v2).text,'Texto V2');
assert.equal(extractLastReply([...v2,{type:'user',id:'u3',text:'Nueva orden'}]),null);
const dir=mkdtempSync(join(tmpdir(),'buddy-chat-test-')),exe=join(dir,'Gelthan.exe');let messages=v1,allowed=true;
const commands=[],prompts=[];const bridge=makeChatBridge({executable:exe,send:async(...a)=>{commands.push(a);return true;},readMessages:async()=>messages,submitPrompt:async(...a)=>prompts.push(a),mayReply:()=>allowed});
const sleep=ms=>new Promise(r=>setTimeout(r,ms));
try{
 await bridge.publish('session-1');assert.equal(commands[0][0],'--response');assert.equal(commands[0][2],'session-1');const token=commands[0][1];assert.match(token,/^[a-f0-9]{32}$/);
 const inPath=join(dir,'.gelthan-bridge',`in-${token}.txt`),outPath=join(dir,'.gelthan-bridge',`out-${token}.txt`);
 assert.equal(readFileSync(inPath).toString('utf16le'),'Respuesta final');assert.equal(prompts.length,0);
 writeFileSync(outPath,Buffer.from('Continúa con la prueba','utf16le'));await bridge.poll();await sleep(25);
 assert.equal(prompts.length,1);assert.equal(prompts[0][0],'session-1');assert.equal(prompts[0][1],'Continúa con la prueba');assert.deepEqual(prompts[0][2].model,{providerID:'test',modelID:'m'});assert.deepEqual(commands.at(-1),['--reply-sent',token]);assert.equal(existsSync(outPath),false);
 await bridge.publish('session-1');const old=commands.at(-1)[1];messages={data:[...v1.data,{info:{role:'user',id:'new'},parts:[{type:'text',text:'Otra petición'}]}]};writeFileSync(join(dir,'.gelthan-bridge',`out-${old}.txt`),Buffer.from('No debe enviarse','utf16le'));await bridge.poll();assert.equal(prompts.length,1);assert.deepEqual(commands.at(-1),['--reply-error',old]);
 messages=v1;await bridge.publish('session-2');const stale=commands.at(-1)[1];bridge.invalidate('session-2');assert.equal(existsSync(join(dir,'.gelthan-bridge',`in-${stale}.txt`)),false);
 allowed=false;const count=commands.length;await bridge.publish('session-3');assert.equal(commands.length,count);
 console.log('PASS: V1/V2 text extraction, reasoning excluded, explicit reply only, same session and model, stale reply blocked, cleanup and invalidation');
}finally{bridge.dispose();rmSync(dir,{recursive:true,force:true});}
