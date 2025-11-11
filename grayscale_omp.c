// grayscale_omp.c — Parallel grayscale for P3(Text) PPM -> P3(Text) PPM
// Build:  gcc -O2 -fopenmp -std=c11 grayscale_omp.c -o grayscale_omp
// Run:    ./grayscale_omp [im.ppm] [im-gray.ppm]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _OPENMP
#include <omp.h>
#endif
#ifndef CHUNK_ROWS
#define CHUNK_ROWS 2048
#endif
typedef struct { unsigned int r,g,b; } RGB;
static void die(const char* m){ fprintf(stderr,"Error: %s\n", m); exit(1); }
static void* xmalloc(size_t n){ void* p=malloc(n); if(!p) die("malloc failed"); return p; }
static void skip_ws_and_comments(FILE* f){
    int c=fgetc(f);
    for(;;){
        while(isspace(c)) c=fgetc(f);
        if(c=='#'){ while(c!='\n' && c!=EOF) c=fgetc(f); c=fgetc(f); continue; }
        break;
    }
    if(c!=EOF) ungetc(c, f);
}
static int read_ppm_header(FILE* in, int* w, int* h, int* maxv){
    char magic[3]={0};
    if(fscanf(in,"%2s",magic)!=1) return 0;
    if(strcmp(magic,"P3")!=0) return 0;
    skip_ws_and_comments(in);
    if(fscanf(in,"%d %d", w, h)!=2) return 0;
    skip_ws_and_comments(in);
    if(fscanf(in,"%d", maxv)!=1) return 0;
    return (*w>0 && *h>0 && *maxv>0);
}
static int read_pixels_P3(FILE* in, RGB* buf, int count){
    for(int i=0;i<count;i++){
        skip_ws_and_comments(in);
        if(fscanf(in,"%u %u %u", &buf[i].r, &buf[i].g, &buf[i].b)!=3) return i;
    }
    return count;
}
static void write_gray_P3(FILE* out, const unsigned int* g, int pixels, int w){
    int col=0;
    for(int i=0;i<pixels;i++){
        fprintf(out, "%u %u %u", g[i], g[i], g[i]);
        if(++col==w){ fputc('\n',out); col=0; } else fputc(' ',out);
    }
}
int main(int argc, char** argv){
    const char* in_path  = (argc>1? argv[1] : "im.ppm");
    const char* out_path = (argc>2? argv[2] : "im-gray.ppm");
    FILE* in = fopen(in_path, "r");  if(!in){ perror("open input"); return 1; }
    int w=0,h=0,maxv=0;
    if(!read_ppm_header(in,&w,&h,&maxv)){ fclose(in); die("invalid/unsupported PPM (need P3)"); }
    if(maxv>65535){ fclose(in); die("maxv too large for text PPM"); }
    FILE* out = fopen(out_path, "w"); if(!out){ perror("open output"); fclose(in); return 1; }
    fprintf(out,"P3\n%d %d\n%d\n", w, h, maxv);
    const int rows_per_chunk = (CHUNK_ROWS>0? CHUNK_ROWS : h);
    const int pix_per_chunk  = rows_per_chunk * w;
    RGB* inbuf = (RGB*)xmalloc(sizeof(RGB) * (size_t)pix_per_chunk);
    unsigned int* gbuf = (unsigned int*)xmalloc(sizeof(unsigned int) * (size_t)pix_per_chunk);
    int rows_done=0;
    while(rows_done < h){
        int take_rows = rows_per_chunk;
        if(rows_done + take_rows > h) take_rows = h - rows_done;
        int need_pix = take_rows * w;
        int got = read_pixels_P3(in, inbuf, need_pix);
        if(got != need_pix){ free(gbuf); free(inbuf); fclose(in); fclose(out); die("unexpected EOF while reading pixels"); }
        #pragma omp parallel for schedule(static)
        for(int r=0; r<take_rows; ++r){
            int base=r*w;
            for(int x=0;x<w;++x){
                RGB p = inbuf[base+x];
                unsigned int g = (p.r + p.g + p.b)/3u;
                if(g>(unsigned)maxv) g=(unsigned)maxv;
                gbuf[base+x]=g;
            }
        }
        write_gray_P3(out, gbuf, need_pix, w);
        rows_done += take_rows;
    }
    free(gbuf); free(inbuf);
    fclose(in); fclose(out);
    return 0;
}
