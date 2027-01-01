import json,subprocess,pathlib
p=subprocess.Popen(['node','editor/server.js'],stdin=subprocess.PIPE,stdout=subprocess.PIPE)
def ask(method,params={},id=1):
 data=json.dumps(dict(jsonrpc='2.0',id=id,method=method,params=params)).encode()
 p.stdin.write(('Content-Length: %s\r\n\r\n'%len(data)).encode()+data);p.stdin.flush()
 n=int(p.stdout.readline().split()[1]);p.stdout.readline();return json.loads(p.stdout.read(n))
assert ask('initialize')['result']['capabilities']['hoverProvider']
doc=dict(uri=pathlib.Path('tests/example.kx').resolve().as_uri(),version=1,text='let баллы=5\nprint(баллы)')
assert not ask('textDocument/didOpen',dict(textDocument=doc),None)['params']['diagnostics']
args=dict(textDocument=doc,position=dict(line=1,character=8))
assert ask('textDocument/definition',args)['result']['range']['start']==dict(line=0,character=4)
assert ask('textDocument/documentSymbol',args)['result'][0]['name']=='баллы'
doc['text']='let a=[1]\ndeepFreeze(a)'
assert not ask('textDocument/didOpen',dict(textDocument=doc),None)['params']['diagnostics']
args['position']['character']=2
assert 'deepFreeze(value)' in ask('textDocument/hover',args)['result']['contents']['value']
doc['text']='let valid=1\nlet = bad'
assert ask('textDocument/didOpen',dict(textDocument=doc),None)['params']['diagnostics'][0]['range']['start']['line']==1
doc['text']='let broken='
assert ask('textDocument/didOpen',dict(textDocument=doc),None)['params']['diagnostics']
p.terminate()
print('LSP OK')
