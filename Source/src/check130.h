// Closed signatures for the native standard library. The task prefix is
// compiler-internal; async fn annotations specify the eventual result.
static S standard130(int x,S name,S*a,int n){
 static struct{S name,ret,args[3];}const list[]={
 {"delay","task:bool",{"int"}},{"httpGet","str",{"str"}},{"httpPost","str",{"str","str"}},
 {"httpGetAsync","task:str",{"str"}},{"httpPostAsync","task:str",{"str","str"}},
 {"ready","bool",{"task"}},{"status","int",{"task:str"}},{"poll","bool",{0}},
 {"contains","bool",{"str","str"}},{"find","int",{"str","str"}},{"replace","str",{"str","str","str"}},
 {"chars","int",{"str"}},{"trim","str",{"str"}},{"upper","str",{"str"}},{"lower","str",{"str"}},
 {"substr","str",{"str","int","int"}},{"repeatText","str",{"str","int"}},{"split","[str]",{"str","str"}},
 {"read","str",{"str"}},{"exists","bool",{"str"}},{"writeText","bool",{"str","str"}},{"appendText","bool",{"str","str"}},
 {"alert","bool",{"str","str"}},{"confirm","bool",{"str","str"}},{"prompt","str",{"str","str","str"}},
 {"input","str",{"str"}},{"int","int",{"any"}},{"float","float",{"any"}},{"sqrt","float",{"any"}},{"heapBytes","int",{0}},{"sum","int",{"[int]"}},
 {"environment","str",{"str"}},{"urlEncode","str",{"str"}},{"clockMs","int",{0}},{"unixTime","int",{0}},{"checkedAdd","int",{"int","int"}},{"checkedSub","int",{"int","int"}},{"checkedMul","int",{"int","int"}},{"startsWith","bool",{"str","str"}},{"endsWith","bool",{"str","str"}},{"sin","float",{"any"}},{"cos","float",{"any"}},{"floor","float",{"any"}},{"pow","float",{"any","any"}},
 {"join","str",{"list","str"}},{0,0,{0}}};
 for(int i=0;list[i].name;i++)if(eq(name,list[i].name)){
 active=x;int count=0;while(count<3&&list[i].args[count])count++;
 if(n!=count)fail(cat("Bad argument count for ",name));
 for(int j=0;j<n;j++){
 S want=list[i].args[j];if(!a[j])continue;
 if(eq(want,"task")){if(strncmp(a[j],"task:",5))fail("Expected task");}
 else compatible(x,want,a[j]);}
 return list[i].ret;
 }
 return 0;
}
