#include "engine/st3_doc.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int main(int argc,char**argv){
    if(argc<3){ fprintf(stderr,"usage: test_doc_roundtrip in.s3m out.s3m\n"); return 2; }
    st3_doc_t d={0};
    if(st3_doc_load_file(&d,argv[1])!=0){ fprintf(stderr,"load failed\n"); return 1; }
    /* mutate a cell safely */
    st3_cell_t *c=st3_doc_cell(&d,0,0,0);
    if(!c){ fprintf(stderr,"no cell before save\n"); st3_doc_free(&d); return 1; }
    c->vol = (c->vol==0x20)?0x21:0x20;
    uint8_t expected_vol = c->vol;
    uint8_t expected_note = c->note;
    uint8_t expected_ins = c->ins;
    d.dirty=true;
    if(st3_doc_save_file(&d,argv[2])!=0){ fprintf(stderr,"save failed\n"); st3_doc_free(&d); return 1; }
    st3_doc_free(&d);
    st3_doc_t e={0};
    if(st3_doc_load_file(&e,argv[2])!=0){ fprintf(stderr,"reload failed\n"); return 1; }
    st3_cell_t *c2=st3_doc_cell(&e,0,0,0);
    if(!c2){ fprintf(stderr,"no cell\n"); st3_doc_free(&e); return 1; }
    if(c2->vol!=expected_vol || c2->note!=expected_note || c2->ins!=expected_ins){
        fprintf(stderr,"roundtrip mismatch: got (%02X %02X %02X) expected (%02X %02X %02X)\n",
                c2->note, c2->ins, c2->vol, expected_note, expected_ins, expected_vol);
        st3_doc_free(&e);
        return 1;
    }
    printf("%02X\n", c2->vol);
    st3_doc_free(&e);
    return 0;
}
