#include "engine/st3_doc.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int test_encode_decode_empty(void) {
    st3_doc_t doc;
    memset(&doc,0,sizeof(doc));
    doc.pat_num=1; doc.ord_num=1; doc.ins_num=0;
    doc.orders[0]=0;
    doc.data = (uint8_t*)calloc(1, 0x60);
    doc.len = 0x60;
    if (st3_doc_decode_patterns(&doc)!=0) { fprintf(stderr,"decode failed\n"); return 1; }
    st3_cell_t *c = st3_doc_cell(&doc,0,0,0);
    if (!c) { fprintf(stderr,"no cell\n"); st3_doc_free(&doc); return 1; }
    c->note=0x34; c->ins=1; c->vol=2; c->cmd=3; c->info=4;
    uint8_t *out=NULL; size_t len=0;
    if (st3_doc_encode_pattern(&doc,0,&out,&len)!=0) { fprintf(stderr,"encode failed\n"); st3_doc_free(&doc); return 1; }
    /* decode back by placing into doc */
    st3_doc_t d2; memset(&d2,0,sizeof(d2));
    d2.pat_num=1; d2.ord_num=1; d2.ins_num=0; d2.orders[0]=0;
    size_t plen = 2+len;
    d2.data = (uint8_t*)calloc(1, 0x60 + 2 + plen);
    d2.len = 0x60 + 2 + plen;
    d2.pat_ptr[0]=4; /* para 4 => offset 64 */
    d2.data[64]= (uint8_t)(len & 0xFF); d2.data[65]=(uint8_t)(len>>8);
    memcpy(d2.data+66,out,len);
    if (st3_doc_decode_patterns(&d2)!=0) { fprintf(stderr,"decode2 failed\n"); free(out); st3_doc_free(&doc); st3_doc_free(&d2); return 1; }
    st3_cell_t *c2 = st3_doc_cell(&d2,0,0,0);
    if (!c2 || c2->note!=0x34 || c2->ins!=1 || c2->vol!=2 || c2->cmd!=3 || c2->info!=4) {
        fprintf(stderr,"mismatch %02X %02X %02X %02X %02X\n", c2?c2->note:0,c2?c2->ins:0,c2?c2->vol:0,c2?c2->cmd:0,c2?c2->info:0);
        free(out); st3_doc_free(&doc); st3_doc_free(&d2); return 1;
    }
    free(out); st3_doc_free(&doc); st3_doc_free(&d2);
    return 0;
}

int main(void) {
    if (test_encode_decode_empty()!=0) return 1;
    printf("ok\n");
    return 0;
}
