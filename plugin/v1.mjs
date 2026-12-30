// OpenCode 1.x adapter (event callback + V1 SDK).
export const Gelthan=async({client})=>{
  const executable=configuredExe(),send=windowsSender(executable);
  void send('--start'); // starts the idle mascot as soon as the plugin initializes
  const notifier=makeNotifier(send,async id=>client?.session?.get?.({path:{id}}),{
    executable,
    readMessages:id=>client.session.messages({path:{id}}),
    async submitPrompt(id,text,last){
      const body={parts:[{type:'text',text}]};
      if(last.model?.providerID&&last.model?.modelID)body.model={providerID:last.model.providerID,modelID:last.model.modelID};
      if(typeof last.agent==='string')body.agent=last.agent;
      const req={path:{id},body};
      const result=typeof client.session.promptAsync==='function'?await client.session.promptAsync(req):await client.session.prompt(req);
      if(result?.error)throw Error('OpenCode rechazó la petición');
    }
  });
  return {event:async({event})=>{void notifier.enqueue(event);}};
};
