const fs=require('node:fs'),os=require('node:os'),cp=require('node:child_process'),assert=require('node:assert/strict'),p=require('node:path');
const exe=p.resolve('out/klyx'),tmp=fs.mkdtempSync(p.join(os.tmpdir(),'kx4 test '));
const opts=(cwd,env={})=>({cwd,encoding:'utf8',timeout:15000,env:{...process.env,HOME:tmp,KLYX_FRAMES:'16',KLYX_HEADLESS:'1',...env}});
const cli=(args,cwd='.',env={})=>cp.execFileSync(exe,args,opts(cwd,env)).trim();
try{
 assert.equal(cli(['run','tests/native4.kx']),'3');
 assert.equal(cli(['run','--self','tests/native4.kx']),'3');
 assert.equal(cli(['run','--no-jit','tests/native4.kx']),'0');
 console.log('x64 int + double JIT, interpreter OK');
 cli(['run','tests/game.kx']);
 cli(['run','--self','tests/game.kx']);
 fs.writeFileSync(p.join(tmp,'file.kx'), 'let a=memory.alloc(32) a.fill(0) a.u32(2,4294967295) a.u8(9,3) assert(binary.write("test.dat",a)) let b=binary.read("test.dat") b.copy(12,a,2,4) assert(b.u32(12)==4294967295 && b.u8(9)==3) b.free() assert((b.u8(0) or 10)==10)');
 cli(['run','file.kx','--self'],tmp);
 console.log('typed binary roundtrip and bounds OK');
 const tiny=Buffer.alloc(58);
 tiny.write('BM');tiny.writeUInt32LE(58,2);tiny.writeUInt32LE(54,10);tiny.writeUInt32LE(40,14);
 tiny.writeInt32LE(1,18);tiny.writeInt32LE(1,22);tiny.writeUInt32LE(0x180001,26);tiny[56]=255;
 const wav=Buffer.alloc(80);
 wav.write('RIFF');wav.writeUInt32LE(72,4);wav.write('WAVEfmt ',8);wav.writeUInt32LE(16,16);
 wav.writeUInt16LE(1,20);wav.writeUInt16LE(1,22);wav.writeUInt32LE(48000,24);wav.writeUInt32LE(96000,28);
 wav.writeUInt16LE(2,32);wav.writeUInt16LE(16,34);wav.write('data',36);wav.writeUInt32LE(36,40);
 fs.writeFileSync(p.join(tmp,'asset.kx'),'let t=graphics.bmp(assetBytes("a.bmp")) graphics.target(t) assert(graphics.sample(0,0)==16711680) let fx=audio.wav(assetBytes("s.wav")) assert(audio.emit(fx)) print("assets OK")');
 for(const opts4 of [[],['--self']]){
  fs.writeFileSync(p.join(tmp,'a.bmp'),tiny);fs.writeFileSync(p.join(tmp,'s.wav'),wav);
  cli(['compile',...opts4,'asset.kx','-o','only.kxb'],tmp);
  fs.unlinkSync(p.join(tmp,'a.bmp'));fs.unlinkSync(p.join(tmp,'s.wav'));
  assert.equal(cli(['run','only.kxb'],tmp),'assets OK');
 }
 console.log('Embedded BMP and WAV without original files OK');
 cli(['new','Example','--game'],tmp);
 const folder=p.join(tmp,'Example');
 assert.equal(fs.readFileSync(p.join(folder,'src/main.kx'),'utf8'),fs.readFileSync('tests/starter.kx','utf8'));
 cli(['run','--self'],folder);
 cli(['build','--release','--self'],folder);
 console.log(cp.execFileSync('./build/Example',[],opts(folder,{KLYX_HEADLESS:'0',SDL_AUDIODRIVER:'dummy',SDL_VIDEODRIVER:'dummy'})));
 const project=p.join(tmp,'Relay');
 fs.cpSync('examples/Relay',project,{recursive:true});
 for(const [i,args] of [['run'],['run','--release','--self'],['run','--no-jit']].entries()){
  const frame=p.join(tmp,i+'.bmp');
  console.log(cli(args,project,{KLYX_FRAME_BMP:frame,KLYX_FRAMES:'120'}));
  const b=fs.readFileSync(frame);assert.equal(b.length,640*360*4+54);
  assert.equal(b.readUInt32LE(18),640);assert.equal(b.readInt32LE(22),-360);
  if(i)assert.deepEqual(b,fs.readFileSync(p.join(tmp,'0.bmp')));
 }
 // Queue a replacement update callback before entering the frame loop.
 fs.appendFileSync(p.join(project,'src/main.kx'),[
 'fn walkTest(dt){',
 ' if app.frame()==0 {',
 '    assert(physics.tile(12,5)==4)',
 '    hero.angle=math.atan2(-0.5,2.9) shoot() assert(hits==1)',
 '    hero.angle=math.atan2(0.77,5.3) shoot() assert(hits==2)',
 '    hero.angle=0.0 hero.forward(7.9) assert(hero.x>10.3)',
 '    hero.angle=-math.pi()/2 shoot() assert(hits==3)',
 '    assert(physics.tile(12,5)==0)',
 '    hero.angle=0.0 hero.forward(3.0) update(dt) assert(done)',
 '    print("Exit OK")',
 ' }',
 ' if app.frame()==1 { reset() assert(!done && hits==0 && physics.tile(12,6)==4) }',
 ' if app.frame()==3 { showMap=true }',
 ' if app.frame()>3 { let garbage=memory.alloc(262144) garbage.fill(42) }',
 '}', 'app.onUpdate(walkTest)',''].join('\n'));
 for(const args of [['run'],['run','--self','--release']])assert.match(cli(args,project),/Exit OK/);
 console.log('Pixel parity, gate and exit, reset, map, GC during play OK');
}finally{fs.rmSync(tmp,{recursive:true,force:true})}
