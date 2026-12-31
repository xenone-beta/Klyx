static int numeric(V v){return v->kind==1||v->kind==7;}
static double decimal(V v){
 if(v->kind==7)return v->real;
 return (double)integer(v);
}
static V real130(double x){
 if(!__builtin_isfinite(x))die("Klyx: non-finite float");
 V out=value(7,x!=0,64);out->real=x;
 // Preserve round-trips without the extra trailing digits of %.17g.
 for(int digits=1;digits<=17;digits++){
 snprintf(out->text,64,"%.*g",digits,x);
 if(strtod(out->text,0)==x&& !(strchr(out->text,101)&& __builtin_fabs(x)>=1 && __builtin_fabs(x)<1e15))break;
 }
 return out;
}
FN(asFloat){
 if(numeric(a))return real130(decimal(a));
 S end=0;double x=strtod(a->text,&end);
 if(a->kind!=0||end==a->text||*end)die("Klyx: invalid decimal");
 return real130(x);
}
FN(squareRoot){double x=decimal(a);if(x<0)die("Klyx: negative square root");return real130(sqrt(x));}
FN(realBits){U bits=(U)a;double x;memcpy(&x,&bits,8);return real130(x);}
