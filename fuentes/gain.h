#ifndef VS_GAIN_H
#define VS_GAIN_H
#include <stdio.h>
#include <string.h>
#define VS_CAP 600
static inline int vs_config(char out[128], int gain) {
    if (gain < 0 || gain > VS_CAP) return -1;
    return snprintf(out,128,"# VolumenSeguro v1: managed gain only\r\nPreamp: %d.%02d dB\r\n",gain/100,gain%100);
}
static inline int vs_decode(const char *data,size_t n) {
    char good[128]; 
    for(int d=0;d<=VS_CAP;d++){int k=vs_config(good,d); if((size_t)k==n && !memcmp(data,good,n)) return d;}
    for(int d=0;d<=VS_CAP/100;d++){int k=snprintf(good,128,"# VolumenSeguro v1: managed gain only\r\nPreamp: %d dB\r\n",d); if((size_t)k==n && !memcmp(data,good,n)) return d*100;}
    return -1;
}
#endif
