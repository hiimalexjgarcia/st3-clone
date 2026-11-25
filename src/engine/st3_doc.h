#ifndef ST3_DOC_H
#define ST3_DOC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct st3_doc {
    char path[1024];
    uint8_t *data;
    size_t len;
    bool dirty;
} st3_doc_t;

int st3_doc_load_file(st3_doc_t *doc, const char *path);
int st3_doc_save_file(st3_doc_t *doc, const char *path);
void st3_doc_free(st3_doc_t *doc);

#endif
