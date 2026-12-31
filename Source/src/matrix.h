// Row-major affine and projection transforms, column vectors.
static V matrix4(S k,V*a,int n){
 V out=object(LIST);
 if(F("mat4")){
  if(n&&n!=16)fail("Expected 16 coefficients");
  for(int i=0;i<16;i++)append(out.o,0,real(n?dec(a[i]):i%5==0));return out;
 }
 NEED(2);if(a->t!=LIST||a->o->n!=16)fail("Expected mat4");
 double m[16];for(int i=0;i<16;i++)m[i]=dec(a->o->v[i]);
 if(F("transform4")){
  double x=prop(a[1],"x"),y=prop(a[1],"y"),z=prop(a[1],"z"),w=n>2?dec(a[2]):1,t[4];
  for(int i=0;i<4;i++)t[i]=m[4*i]*x+m[4*i+1]*y+m[4*i+2]*z+m[4*i+3]*w;
  V v=vec3(t[0],t[1],t[2]);put(v,"w",real(t[3]));return v;
 }
 if(a[1].t!=LIST||a[1].o->n!=16)fail("Expected mat4");
 for(int i=0;i<4;i++)for(int j=0;j<4;j++){
  double x=0;for(int h=0;h<4;h++)x+=m[i*4+h]*dec(a[1].o->v[h*4+j]);
  append(out.o,0,real(x));
 }return out;
}
