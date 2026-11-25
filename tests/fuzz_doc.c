#include "engine/st3_doc.h"
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

int main(int argc, char **argv) {
    const char *path = argc > 1 ? argv[1] : NULL;
    if (!path) return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f,0,SEEK_END)!=0){fclose(f); return 0;}
    long sz = ftell(f);
    if (sz <= 0 || sz > 1024*1024) { fclose(f); return 0; }
    fseek(f,0,SEEK_SET);
    uint8_t *buf = (uint8_t*)malloc((size_t)sz);
    if (!buf) { fclose(f); return 0; }
    if (fread(buf,1,(size_t)sz,f)!=(size_t)sz){ free(buf); fclose(f); return 0; }
    fclose(f);
    st3_doc_t d={0};
    d.data = buf; d.len = (size_t)sz;
    /* parse header/patterns conservatively; st3_doc_load_file normally allocates/copies */
    /* emulate minimal load */
    /* write temp? easier: use load_file path by writing to temp file */
    char tmp[] = "/tmp/st3-fuzz-XXXXXX";
    int fd = mkstemp(tmp);
    if (fd < 0) { free(buf); return 0; }
    FILE *tf = fdopen(fd,"wb");
    if(!tf){ close(fd); free(buf); return 0; }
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
