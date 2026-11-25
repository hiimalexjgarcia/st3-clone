#include "st3_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int st3_doc_load_file(st3_doc_t *doc, const char *path) {
    if (!doc || !path) return -1;
    memset(doc, 0, sizeof(*doc));
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return -1; }
    long sz = ftell(f);
    if (sz <= 0) { fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return -1; }
    doc->data = (uint8_t *)malloc((size_t)sz);
    if (!doc->data) { fclose(f); return -1; }
    if (fread(doc->data, 1, (size_t)sz, f) != (size_t)sz) { fclose(f); st3_doc_free(doc); return -1; }
    fclose(f);
    doc->len = (size_t)sz;
    snprintf(doc->path, sizeof(doc->path), "%s", path);
    doc->dirty = false;
    return 0;
}

int st3_doc_save_file(st3_doc_t *doc, const char *path) {
    if (!doc || !doc->data || !path) return -1;
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    if (fwrite(doc->data, 1, doc->len, f) != doc->len) { fclose(f); return -1; }
    fclose(f);
    snprintf(doc->path, sizeof(doc->path), "%s", path);
    doc->dirty = false;
    return 0;
}

void st3_doc_free(st3_doc_t *doc) {
    if (!doc) return;
    free(doc->data);
    memset(doc, 0, sizeof(*doc));
}
