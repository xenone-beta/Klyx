// JSON POST to a fixed HTTPS endpoint. No redirect forwarding.
static V botPost(int discord,S token,S recipient,S payload){
 if(!*token||!*recipient||!*payload)fail("Missing token, destination or text");
 for(S p=token;*p;p++)if(!alpha(*p)&&!digit(*p)&&*p!=':'&&*p!='.'&&*p!='-')fail("Invalid bot token format");
 if(discord)for(S p=recipient;*p;p++)if(!digit(*p))fail("Channel ID expected");
#ifdef KWIN
 extern int WinHttpSetOption(H,unsigned,void*,unsigned);
 S host=discord?"discord.com":"api.telegram.org";
 S path=discord?cat(cat("/api/v10/channels/",recipient),"/messages"):cat(cat("/bot",token),"/sendMessage");
 S header="Content-Type: application/json; charset=utf-8\r\n";
 if(discord)header=cat(header,cat("Authorization: Bot ",cat(token,"\r\n")));
 V message=object(OBJ);
 if(discord){
  put(message,"content",text(payload));V policy=object(OBJ);put(policy,"parse",object(LIST));put(message,"allowed_mentions",policy);
 }else{put(message,"chat_id",text(recipient));put(message,"text",text(payload));}
 S body=json(message);int len=strlen(body);
 H session=WinHttpOpen(L"Klyx/1.4.0",0,0,0,0),server=session?WinHttpConnect(session,wide(host),443,0):0;
 H req=server?WinHttpOpenRequest(server,L"POST",wide(path),0,0,0,8388608):0;
 int policy=0,status=0,size=4;
 int ok=req&&WinHttpSetOption(req,88,&policy,4)&&WinHttpSendRequest(req,wide(header),-1,body,len,len,0)&&WinHttpReceiveResponse(req,0)&&WinHttpQueryHeaders(req,19|0x20000000,0,&status,&size,0);
 if(req)WinHttpCloseHandle(req);if(server)WinHttpCloseHandle(server);if(session)WinHttpCloseHandle(session);
 if(!ok)fail("WinHTTP POST failed");return integer(status);
#else
 fail("Bot POST requires Windows");return nil;
#endif
}
