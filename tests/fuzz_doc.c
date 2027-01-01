#include "engine/st3_doc.h"
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : NULL;
    if (!path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f,0,SEEK_END)!=0){fclose(f); return 0;}
    long sz = ftell(f);
    if (sz <= 0 || sz > 4*1024*1024) { fclose(f); return 0; }
    fseek(f,0,SEEK_SET);
    uint8_t *buf = (uint8_t*)malloc((size_t)sz);
    if (!buf) { fclose(f); return 0; }
    if (fread(buf,1,(size_t)sz,f)!=(size_t)sz){ free(buf); fclose(f); return 0; }
    fclose(f);
#ifdef _WIN32
    char dir[MAX_PATH], tmp[MAX_PATH];
    DWORD n = GetTempPathA((DWORD)sizeof(dir), dir);
    if (n == 0 || n >= (DWORD)sizeof(dir) || GetTempFileNameA(dir, "sfz", 0, tmp) == 0) {
        free(buf);
        return 0;
    }
    FILE *tf = fopen(tmp, "wb");
    if (!tf) { remove(tmp); free(buf); return 0; }
#else
    char tmp[] = "/tmp/st3-fuzz-XXXXXX";
    int fd = mkstemp(tmp);
    if (fd < 0) { free(buf); return 0; }
    FILE *tf = fdopen(fd,"wb");
    if(!tf){ close(fd); free(buf); return 0; }
#endif
    fwrite(buf,1,(size_t)sz,tf);
    fclose(tf);
    st3_doc_t doc={0};
    if (st3_doc_load_file(&doc, tmp)==0) {
        st3_doc_write_back(&doc);
        st3_doc_free(&doc);
    }
    remove(tmp);
    free(buf);
    return 0;
}
