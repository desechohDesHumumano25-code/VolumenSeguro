#include <assert.h>
#include "gain.h"
int main(void){
 char x[128];
 for(int d=0;d<=VS_CAP;d++){
  int n=vs_config(x,d);assert(n>0 && vs_decode(x,(size_t)n)==d);
  assert(vs_decode(x,(size_t)n-1)==-1);
  x[n]='\n'; assert(vs_decode(x,(size_t)n+1)==-1);
 }
 assert(vs_config(x,-1)==-1 && vs_config(x,601)==-1);
 const char *other="Preamp: 0 dB\r\nInclude: otro.txt\r\n";
 assert(vs_decode(other,strlen(other))==-1);
 const char *prior="# VolumenSeguro v1: managed gain only\r\nPreamp: 3 dB\r\n";
 assert(vs_decode(prior,strlen(prior))==300);
 puts("601 fine gain levels, range and exact private-file format: OK");
}
