// OpenCode 2.x adapter.
import {Plugin} from '@opencode/plugin';
export default Plugin.define({id:'gelthan',setup(ctx){
  const abort=new AbortController(),executable=configuredExe(),send=windowsSender(executable);
  void send('--start'); // starts the idle mascot as soon as the plugin initializes
  const notifier=makeNotifier(send,id=>ctx.session.get({sessionID:id}),{
    executable,readMessages:id=>ctx.session.context({sessionID:id}),
    submitPrompt:(id,text)=>ctx.session.prompt({sessionID:id,text})
  });
  void(async()=>{try{for await(const event of ctx.event.subscribe({signal:abort.signal}))void notifier.enqueue(event);}catch(e){if(!abort.signal.aborted)console.warn('[Gelthan] Suscripción cerrada:',e?.message||'error');}})();
  return()=>{abort.abort();void notifier.dispose();};
}});
