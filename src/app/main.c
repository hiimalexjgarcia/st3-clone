#include <SDL2/SDL.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "engine/st3_engine.h"
#include "engine/st3_doc.h"

#define COLS 80
#define ROWS 25
#define CW 8
#define CH 16

typedef struct { const char *name; const char *key; } Page;
static const Page PAGES[] = {
    {"Order List / Global Vars", "F1"},
    {"Pattern Editor", "F2"},
    {"Instrument List", "F3"},
    {"Instrument Library", "F4"},
    {"Info Screen", "F5"},
    {"Status / Setup", "F9"},
    {"Quick Help", "F10"},
};

/* 5x7 font for ASCII 32..126, each row in low 5 bits, bit 4 = left */
static const uint8_t FONT5X7[95][7] = {
    {0,0,0,0,0,0,0}, /* space */
    {0x04,0x04,0x04,0x04,0x04,0x00,0x04}, /* ! */
    {0x0A,0x0A,0x0A,0x00,0x00,0x00,0x00}, /* " */
    {0x0A,0x1F,0x0A,0x0A,0x1F,0x0A,0x00}, /* # */
    {0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}, /* $ */
    {0x18,0x19,0x02,0x04,0x08,0x13,0x03}, /* % */
    {0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}, /* & */
    {0x0C,0x04,0x08,0x00,0x00,0x00,0x00}, /* ' */
    {0x02,0x04,0x08,0x08,0x08,0x04,0x02}, /* ( */
    {0x08,0x04,0x02,0x02,0x02,0x04,0x08}, /* ) */
    {0x00,0x04,0x15,0x0E,0x15,0x04,0x00}, /* * */
    {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}, /* + */
    {0x00,0x00,0x00,0x00,0x0C,0x04,0x08}, /* , */
    {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}, /* - */
    {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}, /* . */
    {0x00,0x01,0x02,0x04,0x08,0x10,0x00}, /* / */
    {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}, /* 0 */
    {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}, /* 1 */
    {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}, /* 2 */
    {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}, /* 3 */
    {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}, /* 4 */
    {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}, /* 5 */
    {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}, /* 6 */
    {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}, /* 7 */
    {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}, /* 8 */
    {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}, /* 9 */
    {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}, /* : */
    {0x00,0x0C,0x0C,0x00,0x0C,0x04,0x08}, /* ; */
    {0x02,0x04,0x08,0x10,0x08,0x04,0x02}, /* < */
    {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}, /* = */
    {0x08,0x04,0x02,0x01,0x02,0x04,0x08}, /* > */
    {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}, /* ? */
    {0x0E,0x11,0x01,0x0D,0x15,0x15,0x0E}, /* @ */
    {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}, /* A */
    {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}, /* B */
    {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}, /* C */
    {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}, /* D */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}, /* E */
    {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}, /* F */
    {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}, /* G */
    {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}, /* H */
    {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}, /* I */
    {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}, /* J */
    {0x11,0x12,0x14,0x18,0x14,0x12,0x11}, /* K */
    {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}, /* L */
    {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}, /* M */
    {0x11,0x11,0x19,0x15,0x13,0x11,0x11}, /* N */
    {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}, /* O */
    {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}, /* P */
    {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}, /* Q */
    {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}, /* R */
    {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}, /* S */
    {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}, /* T */
    {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}, /* U */
    {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}, /* V */
    {0x11,0x11,0x11,0x15,0x15,0x15,0x0A}, /* W */
    {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}, /* X */
    {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}, /* Y */
    {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}, /* Z */
    {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}, /* [ */
    {0x00,0x10,0x08,0x04,0x02,0x01,0x00}, /* \ */
    {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}, /* ] */
    {0x04,0x0A,0x11,0x00,0x00,0x00,0x00}, /* ^ */
    {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}, /* _ */
    {0x08,0x04,0x02,0x00,0x00,0x00,0x00}, /* ` */
    {0x00,0x00,0x0E,0x01,0x0F,0x11,0x0F}, /* a */
    {0x10,0x10,0x16,0x19,0x11,0x11,0x1E}, /* b */
    {0x00,0x00,0x0E,0x10,0x10,0x11,0x0E}, /* c */
    {0x01,0x01,0x0D,0x13,0x11,0x11,0x0F}, /* d */
    {0x00,0x00,0x0E,0x11,0x1F,0x10,0x0E}, /* e */
    {0x06,0x09,0x08,0x1C,0x08,0x08,0x08}, /* f */
    {0x00,0x0F,0x11,0x11,0x0F,0x01,0x0E}, /* g */
    {0x10,0x10,0x16,0x19,0x11,0x11,0x11}, /* h */
    {0x04,0x00,0x0C,0x04,0x04,0x04,0x0E}, /* i */
    {0x02,0x00,0x06,0x02,0x02,0x12,0x0C}, /* j */
    {0x10,0x10,0x12,0x14,0x18,0x14,0x12}, /* k */
    {0x0C,0x04,0x04,0x04,0x04,0x04,0x0E}, /* l */
    {0x00,0x00,0x1A,0x15,0x15,0x11,0x11}, /* m */
    {0x00,0x00,0x16,0x19,0x11,0x11,0x11}, /* n */
    {0x00,0x00,0x0E,0x11,0x11,0x11,0x0E}, /* o */
    {0x00,0x00,0x1E,0x11,0x1E,0x10,0x10}, /* p */
    {0x00,0x00,0x0D,0x13,0x0F,0x01,0x01}, /* q */
    {0x00,0x00,0x16,0x19,0x10,0x10,0x10}, /* r */
    {0x00,0x00,0x0E,0x10,0x0E,0x01,0x1E}, /* s */
    {0x08,0x08,0x1C,0x08,0x08,0x09,0x06}, /* t */
    {0x00,0x00,0x11,0x11,0x11,0x13,0x0D}, /* u */
    {0x00,0x00,0x11,0x11,0x11,0x0A,0x04}, /* v */
    {0x00,0x00,0x11,0x11,0x15,0x15,0x0A}, /* w */
    {0x00,0x00,0x11,0x0A,0x04,0x0A,0x11}, /* x */
    {0x00,0x00,0x11,0x11,0x0F,0x01,0x0E}, /* y */
    {0x00,0x00,0x1F,0x02,0x04,0x08,0x1F}, /* z */
    {0x02,0x04,0x04,0x08,0x04,0x04,0x02}, /* { */
    {0x04,0x04,0x04,0x04,0x04,0x04,0x04}, /* | */
    {0x08,0x04,0x04,0x02,0x04,0x04,0x08}, /* } */
    {0x00,0x08,0x15,0x02,0x00,0x00,0x00}, /* ~ */
};

static void draw_char(SDL_Renderer *r, int col, int row, unsigned char c, SDL_Color fg, SDL_Color bg) {
    SDL_Rect cell = {col * CW, row * CH, CW, CH};
    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
    SDL_RenderFillRect(r, &cell);
    if (c < 32 || c > 126) c = '?';
    const uint8_t *glyph = FONT5X7[c - 32];
    SDL_SetRenderDrawColor(r, fg.r, fg.g, fg.b, 255);
    for (int gy = 0; gy < 7; gy++) {
        uint8_t bits = glyph[gy];
        for (int gx = 0; gx < 5; gx++) {
            if (bits & (0x10 >> gx)) {
                SDL_Rect px = {col * CW + 1 + gx, row * CH + 2 + gy * 2, 1, 2};
                SDL_RenderFillRect(r, &px);
            }
        }
    }
}

static void draw_text(SDL_Renderer *r, int col, int row, SDL_Color fg, SDL_Color bg, const char *text) {
    for (int i = 0; text[i] && col + i < COLS; i++) draw_char(r, col + i, row, (unsigned char)text[i], fg, bg);
}

static void draw_hline(SDL_Renderer *r, int row, SDL_Color fg, SDL_Color bg) {
    for (int c = 0; c < COLS; c++) draw_char(r, c, row, '-', fg, bg);
}

typedef struct { int pat,row,ch,field; uint8_t before,after; } undo_t;
#define UNDO_MAX 1024

typedef struct {
    int page;
    int cur_pat, cur_row, cur_ch, cur_field; /* field 0=note 1=ins 2=vol 3=cmd 4=info */
    int top_row;
    int base_oct;
    int edit_step;
    undo_t undo[UNDO_MAX];
    int undo_len, undo_pos;
} ui_t;

static void undo_push(ui_t *ui, int pat,int row,int ch,int field,uint8_t before,uint8_t after){
    if(before==after) return;
    if(ui->undo_pos < ui->undo_len) ui->undo_len = ui->undo_pos;
    if(ui->undo_len < UNDO_MAX) { ui->undo[ui->undo_len++] = (undo_t){pat,row,ch,field,before,after}; ui->undo_pos=ui->undo_len; }
    else { memmove(ui->undo, ui->undo+1, sizeof(undo_t)*(UNDO_MAX-1)); ui->undo[UNDO_MAX-1]=(undo_t){pat,row,ch,field,before,after}; ui->undo_pos=ui->undo_len=UNDO_MAX; }
}
static uint8_t *cell_field(st3_cell_t *c,int field){
    switch(field){case 0:return &c->note;case 1:return &c->ins;case 2:return &c->vol;case 3:return &c->cmd;case 4:return &c->info;default:return &c->note;}
}
static void apply_undo(st3_doc_t *doc, ui_t *ui, bool redo){
    if(!redo && ui->undo_pos<=0) return;
    if(redo && ui->undo_pos>=ui->undo_len) return;
    undo_t *u = redo ? &ui->undo[ui->undo_pos++] : &ui->undo[--ui->undo_pos];
    st3_cell_t *c = st3_doc_cell(doc,u->pat,u->row,u->ch);
    if(!c) return;
    *cell_field(c,u->field) = redo ? u->after : u->before;
    ui->cur_pat=u->pat; ui->cur_row=u->row; ui->cur_ch=u->ch; ui->cur_field=u->field;
    doc->dirty=true;
}

static void cell_text(const st3_cell_t *c, char out[13]) {
    /* "C-4 01 20 A08" style compact: "C-4 01 20 A08" => 12 chars */
    static const char *notes[]={"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
    if(!c || c->note==0) { out[0]='.';out[1]='.';out[2]='.'; }
    else if(c->note==255) { out[0]='=';out[1]='=';out[2]='='; }
    else if(c->note==254) { out[0]='^';out[1]='^';out[2]='^'; }
    else { int sem=(c->note&0xF); int oct=(c->note>>4); if(sem>=1&&sem<=12){out[0]=notes[sem-1][0];out[1]=notes[sem-1][1];out[2]=(char)('0'+oct);} else {out[0]='?';out[1]='?';out[2]='?';} }
    out[3]=' ';
    if(c && c->ins) snprintf(out+4,3,"%02X",c->ins); else {out[4]='.';out[5]='.';}
    out[6]=' ';
    if(c && c->vol) snprintf(out+7,3,"%02X",c->vol); else {out[7]='.';out[8]='.';}
    out[9]=' ';
    if(c && (c->cmd||c->info)) { char cc = c->cmd?('@'+c->cmd):'.'; out[10]=cc; snprintf(out+11,3,"%02X",c->info); }
    else { out[10]='.';out[11]='.';out[12]='.'; }
    out[13]=0;
}

static void draw_page(SDL_Renderer *r, int page, const st3_engine_state_t *st, const st3_doc_t *doc, ui_t *ui, const char *loaded_path) {
    SDL_Color fg = {198, 198, 198, 255};
    SDL_Color hi = {120, 220, 255, 255};
    SDL_Color dim = {120, 120, 120, 255};
    SDL_Color bg = {0, 0, 32, 255};
    SDL_Color barbg = {20, 40, 80, 255};
    SDL_Color curbg = {60, 60, 120, 255};
    SDL_Color playbg = {30, 70, 40, 255};
    char line[128];

    SDL_SetRenderDrawColor(r, bg.r, bg.g, bg.b, 255);
    SDL_RenderClear(r);
    for (int y = 0; y < ROWS; y++) for (int x = 0; x < COLS; x++) draw_char(r, x, y, ' ', fg, bg);

    snprintf(line, sizeof(line), " Scream Tracker 3 Clone | %s (%s) | %s%s", PAGES[page].name, PAGES[page].key, doc&&doc->dirty?"*":"", doc?doc->name:"");
    for (int x = 0; x < COLS; x++) draw_char(r, x, 0, ' ', hi, barbg);
    draw_text(r, 0, 0, hi, barbg, line);

    snprintf(line, sizeof(line), "Ord:%03d Pat:%03d Row:%02d Spd:%02d Tmp:%03d Vol:%02X  %s%s  Err:%s",
             st->order, st->pattern, st->row, st->speed, st->tempo, st->global_volume,
             st->playing ? "PLAY" : "STOP", st->paused ? "/PAUSE" : "", st3_engine_last_error());
    draw_text(r, 0, 2, fg, bg, line);
    snprintf(line, sizeof(line), "Mix:%d/%d PCM:%d OPL:%d  File:%.40s", st->mix_rate, st->mix_buffer_frames, st->pcm_voices, st->opl_voices, loaded_path?loaded_path:"");
    draw_text(r, 0, 3, dim, bg, line);
    draw_hline(r, 4, dim, bg);

    switch (page) {
    case 0: {
        draw_text(r, 2, 5, hi, bg, "Orders                  Global");
        int start = ui->cur_row - 5; if (start < 0) start = 0;
        int ordn = doc?doc->ord_num:0;
        for (int i=0;i<16 && start+i < ordn; i++) {
            int o = start+i; uint8_t v = doc->orders[o];
            char b[40];
            const char *mark = (v==255)?"---":(v==254)?"+++":"   ";
            snprintf(b,sizeof(b)," %02X: %02X %s %s", o, v, mark, o==st->order?"<":" ");
            SDL_Color cbg = (o==ui->cur_row)?curbg:bg;
            draw_text(r, 2, 6+i, o==ui->cur_row?hi:(o==st->order?hi:fg), cbg, b);
        }
        if (doc) {
            snprintf(line,sizeof(line),"Song: %.28s", doc->name); draw_text(r, 28,6,fg,bg,line);
            snprintf(line,sizeof(line),"Orders:%3d  Patterns:%3d  Ins:%3d", doc->ord_num, doc->pat_num, doc->ins_num); draw_text(r,28,7,fg,bg,line);
            snprintf(line,sizeof(line),"Init Speed:%2d Tempo:%3d GVol:%02X", doc->init_speed, doc->init_tempo, doc->global_vol); draw_text(r,28,8,fg,bg,line);
            snprintf(line,sizeof(line),"Edit order %02X (hex, +/- , Del=255)", ui->cur_row); draw_text(r,28,10,dim,bg,line);
        }
        draw_text(r,2,22,dim,bg,"Up/Dn Ins/Del order  Hex edit  Ctrl+S save  Left/Right play order");
        break;
    }
    case 1: {
        int pat = ui->cur_pat;
        if (doc && pat >= doc->pat_num) pat = doc->pat_num?doc->pat_num-1:0;
        snprintf(line,sizeof(line),"Pat %02X Row %02X Ch %02X Field:%d Oct:%d Step:%d  (qwerty note, hex ins/vol/cmd)", pat, ui->cur_row, ui->cur_ch, ui->cur_field, ui->base_oct, ui->edit_step);
        draw_text(r,1,5,hi,bg,line);
        int ch_start = 0;
        if (ui->cur_ch >= 4) ch_start = ui->cur_ch - 3;
        char hdr[96]; snprintf(hdr,sizeof(hdr),"Row  Ch%02d         Ch%02d         Ch%02d         Ch%02d", ch_start,ch_start+1,ch_start+2,ch_start+3);
        draw_text(r,1,6,dim,bg,hdr);
        if (ui->cur_row < ui->top_row) ui->top_row = ui->cur_row;
        if (ui->cur_row >= ui->top_row + 15) ui->top_row = ui->cur_row - 14;
        for (int i=0;i<15;i++) {
            int row = ui->top_row + i; if (row>=64) break;
            char rb[4]; snprintf(rb,sizeof(rb),"%02X",row);
            SDL_Color rbg = (st->playing && row==st->row && pat==st->pattern) ? playbg : bg;
            draw_text(r,1,7+i, row==st->row?hi:fg, rbg, rb);
            for (int cidx=0; cidx<4; cidx++) {
                int ch = ch_start + cidx; if (ch>=32) break;
                st3_cell_t *c = doc ? st3_doc_cell((st3_doc_t*)doc, pat, row, ch) : NULL;
                char ct[16]; cell_text(c, ct);
                int cx = 5 + cidx*13;
                SDL_Color cbg = (row==ui->cur_row && ch==ui->cur_ch) ? curbg : rbg;
                for(int k=0;k<12 && cx+k<COLS;k++) draw_char(r,cx+k,7+i,(unsigned char)ct[k], fg, cbg);
            }
        }
        draw_text(r,2,22,dim,bg,"Tab next ch  PgUp/Dn row+-16  Ctrl+Z/Y undo/redo  Ctrl+S save+reload");
        break;
    }
    case 2: {
        draw_text(r,2,5,hi,bg,"Instrument List");
        int top = ui->cur_row;
        if (top > (doc?doc->ins_num:0)-10) top = (doc?doc->ins_num:0)-10;
        if (top < 0) top = 0;
        for (int i=0;i<16;i++) {
            int ins = top+i+1;
            if (!doc || ins>doc->ins_num) break;
            const char *nm = st3_doc_instrument_name(doc, ins);
            snprintf(line,sizeof(line)," %02d  %.60s", ins, nm?nm:"");
            draw_text(r,2,6+i, ins==ui->cur_row+1?hi:fg, bg, line);
        }
        break;
    }
    default:
        draw_text(r,2,7,dim,bg,"Page not yet implemented."); break;
    }

    draw_text(r, 0, ROWS - 2, dim, bg, "F1 orders F2 pattern F3 instruments F6 play F7 pause F8 stop Ctrl+S save Ctrl+Q quit");
}

static int hex_nibble(SDL_Keycode k, SDL_Keymod mod){
    (void)mod;
    if(k>=SDLK_0&&k<=SDLK_9) return k-SDLK_0;
    if(k>=SDLK_a&&k<=SDLK_f) return 10+k-SDLK_a;
    return -1;
}

/* Basic ST3-like qwerty note entry: returns S3M note byte (hi=oct, lo=sem+1), 0=no */
static uint8_t st3_note_key(SDL_Keycode k, int base_oct){
    int sem = -1;
    switch(k){
        case SDLK_z: sem=0; break; case SDLK_s: sem=1; break; case SDLK_x: sem=2; break; case SDLK_d: sem=3; break;
        case SDLK_c: sem=4; break; case SDLK_v: sem=5; break; case SDLK_g: sem=6; break; case SDLK_b: sem=7; break;
        case SDLK_h: sem=8; break; case SDLK_n: sem=9; break; case SDLK_j: sem=10; break; case SDLK_m: sem=11; break;
        case SDLK_q: sem=12; break; case SDLK_2: sem=13; break; case SDLK_w: sem=14; break; case SDLK_3: sem=15; break;
        case SDLK_e: sem=16; break; case SDLK_r: sem=17; break; case SDLK_5: sem=18; break; case SDLK_t: sem=19; break;
        case SDLK_6: sem=20; break; case SDLK_y: sem=21; break; case SDLK_7: sem=22; break; case SDLK_u: sem=23; break;
        case SDLK_i: sem=24; break; case SDLK_9: sem=25; break; case SDLK_o: sem=26; break; case SDLK_0: sem=27; break;
        case SDLK_p: sem=28; break;
        default: return 0;
    }
    int n = base_oct*12 + sem;
    int oct = n/12;
    int s = n%12 + 1;
    if (oct < 0) oct = 0;
    if (oct > 7) oct = 7;
    return (uint8_t)((oct<<4) | s);
}

static void edit_cell(st3_doc_t *doc, ui_t *ui, int nibble, bool high){
    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
    if(!c) return;
    uint8_t *f = cell_field(c, ui->cur_field);
    uint8_t before=*f, after;
    if(high) after = (uint8_t)((*f & 0x0F) | ((nibble&0xF)<<4));
    else     after = (uint8_t)((*f & 0xF0) | (nibble&0xF));
    if(before==after) return;
    undo_push(ui, ui->cur_pat,ui->cur_row,ui->cur_ch,ui->cur_field,before,after);
    *f=after; doc->dirty=true;
}

static void reload_engine_preserve(st3_doc_t *doc, bool preserve_pos){
    if(!doc) return;
    st3_engine_state_t st; st3_engine_get_state(&st);
    int ord = st.order, row = st.row; bool playing = st.playing;
    if(st3_doc_write_back(doc)!=0) return;
    st3_engine_load_s3m_mem(doc->data, doc->len);
    if (preserve_pos && doc->pat_num>0) {
        st3_engine_goto(ord, row);
        if (playing) st3_engine_play(ord);
    }
}

static void reload_engine(st3_doc_t *doc, const char *path){
    (void)path;
    reload_engine_preserve(doc, true);
}

int main(int argc, char **argv) {
    const char *module_path = NULL;
    const char *wav_out = NULL;
    const char *save_out = NULL;
    int wav_seconds = 30;
    int wav_rate = 44100;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--render-wav") == 0 && i + 1 < argc) { wav_out = argv[++i]; continue; }
        if (strcmp(argv[i], "--save-s3m") == 0 && i + 1 < argc) { save_out = argv[++i]; continue; }
        if (strcmp(argv[i], "--wav-seconds") == 0 && i + 1 < argc) { wav_seconds = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--wav-rate") == 0 && i + 1 < argc) { wav_rate = atoi(argv[++i]); continue; }
        if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: st3-clone [module.s3m] [--render-wav out.wav] [--wav-seconds N] [--wav-rate Hz] [--save-s3m out.s3m]\n");
            return 0;
        }
        if (!module_path) module_path = argv[i];
    }
    if (save_out) {
        if (!module_path) { fprintf(stderr, "--save-s3m requires module path\n"); return 1; }
        st3_doc_t d={0};
        if (st3_doc_load_file(&d,module_path)!=0) { fprintf(stderr,"load failed: %s\n",module_path); return 1; }
        int rc = st3_doc_save_file(&d, save_out);
        st3_doc_free(&d);
        if (rc!=0) { fprintf(stderr,"save failed: %s\n",save_out); return 1; }
        printf("saved: %s\n", save_out);
        if (!wav_out) { SDL_Quit(); return 0; }
    }
    if (wav_out) {
        if (!module_path) { fprintf(stderr, "--render-wav requires module path\n"); return 1; }
        extern bool renderToWavFlag;
        renderToWavFlag = true;
        if (SDL_Init(0) != 0) { fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        if (st3_engine_init(wav_rate, 1024, 0) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); SDL_Quit(); return 1; }
        if (st3_engine_load_s3m_file(module_path) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        st3_engine_play(0);
        if (st3_engine_render_wav(wav_out, wav_rate, wav_seconds) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
        st3_engine_shutdown();
        SDL_Quit();
        printf("rendered: %s\n", wav_out);
        return 0;
    }
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_TIMER) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    SDL_Window *win = SDL_CreateWindow("st3-clone", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                       COLS * CW, ROWS * CH, SDL_WINDOW_SHOWN);
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!win || !ren) {
        fprintf(stderr, "SDL window/renderer failed: %s\n", SDL_GetError());
        if (ren) SDL_DestroyRenderer(ren);
        if (win) SDL_DestroyWindow(win);
        SDL_Quit();
        return 1;
    }

    st3_doc_t doc = {0};
    ui_t ui; memset(&ui,0,sizeof(ui));
    ui.cur_pat = 0; ui.cur_row = 0; ui.cur_ch = 0; ui.cur_field = 0; ui.base_oct=4; ui.edit_step=1;
    if (st3_engine_init(44100, 1024, 0) != 0)
        fprintf(stderr, "st3_engine_init warning: %s\n", st3_engine_last_error());
    if (module_path) {
        if (st3_doc_load_file(&doc, module_path) != 0)
            fprintf(stderr, "doc load failed: %s\n", module_path);
        if (st3_engine_load_s3m_file(module_path) != 0)
            fprintf(stderr, "load failed: %s: %s\n", module_path, st3_engine_last_error());
    }

    bool running = true;
    bool hex_high = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN) {
                SDL_Keymod mod = e.key.keysym.mod;
                bool ctrl = (mod & KMOD_CTRL) != 0;
                bool shift = (mod & KMOD_SHIFT) != 0;
                SDL_Keycode k = e.key.keysym.sym;
                int nib = hex_nibble(k, mod);
                if (ctrl && k==SDLK_q) { running=false; continue; }
                if (ctrl && k==SDLK_s) {
                    if (doc.data) {
                        st3_engine_state_t st; st3_engine_get_state(&st);
                        int ord=st.order,row=st.row; bool playing=st.playing;
                        if (st3_doc_write_back(&doc)==0 && st3_doc_save_file(&doc, doc.path)==0) {
                            st3_engine_load_s3m_mem(doc.data, doc.len);
                            st3_engine_goto(ord,row);
                            if (playing) st3_engine_play(ord);
                        }
                    }
                    continue;
                }
                if (ctrl && k==SDLK_z) { apply_undo(&doc,&ui,false); reload_engine(&doc,module_path); continue; }
                if (ctrl && (k==SDLK_y || (shift && k==SDLK_z))) { apply_undo(&doc,&ui,true); reload_engine(&doc,module_path); continue; }
                switch (k) {
                case SDLK_F1: ui.page = 0; break;
                case SDLK_F2: ui.page = 1; break;
                case SDLK_F3: ui.page = 2; break;
                case SDLK_F4: ui.page = 3; break;
                case SDLK_F5: ui.page = 4; break;
                case SDLK_F6: { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_play(t.playing?t.order:0); } break;
                case SDLK_F7: st3_engine_toggle_pause(); break;
                case SDLK_F8: st3_engine_stop(); break;
                case SDLK_F9: ui.page = 5; break;
                case SDLK_F10: ui.page = 6; break;
                case SDLK_SPACE: st3_engine_toggle_pause(); break;
                case SDLK_LEFT:
                    if (ui.page==1) { if(ui.cur_field>0) ui.cur_field--; else if(ui.cur_ch>0){ui.cur_ch--; ui.cur_field=4;} hex_high=true; }
                    else { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order>0?t.order-1:0,0); }
                    break;
                case SDLK_RIGHT:
                    if (ui.page==1) { if(ui.cur_field<4) ui.cur_field++; else if(ui.cur_ch<31){ui.cur_ch++; ui.cur_field=0;} hex_high=true; }
                    else { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order+1,0); }
                    break;
                case SDLK_UP: if(ui.cur_row>0) ui.cur_row--; hex_high=true; break;
                case SDLK_DOWN: {
                    int maxr = (ui.page==1)?63:(ui.page==0 && doc.data? (doc.ord_num?doc.ord_num-1:0) :63);
                    if (ui.cur_row < maxr) ui.cur_row++;
                    hex_high = true;
                    break;
                }
                case SDLK_PAGEUP: ui.cur_row = ui.cur_row>=16?ui.cur_row-16:0; hex_high=true; break;
                case SDLK_PAGEDOWN: ui.cur_row = ui.cur_row+16<64?ui.cur_row+16:63; hex_high=true; break;
                case SDLK_HOME: if(ui.page==1) ui.cur_row=0; else st3_engine_goto(0,0); hex_high=true; break;
                case SDLK_END: if(ui.page==1) ui.cur_row=63; hex_high=true; break;
                case SDLK_TAB: ui.cur_ch = (ui.cur_ch + (shift?-1:1) + 32) % 32; hex_high=true; break;
                case SDLK_F11: if(ui.base_oct>0) ui.base_oct--; break;
                case SDLK_F12: if(ui.base_oct<7) ui.base_oct++; break;
                case SDLK_PLUS: case SDLK_KP_PLUS: if(ui.edit_step<16) ui.edit_step++; break;
                case SDLK_MINUS: case SDLK_KP_MINUS: if(ui.edit_step>0) ui.edit_step--; break;
                case SDLK_INSERT:
                    if (ui.page==0 && doc.data && doc.ord_num < ST3DOC_MAX_ORDERS) {
                        int at = ui.cur_row < 0 ? 0 : ui.cur_row;
                        if (at > doc.ord_num) at = doc.ord_num;
                        for (int i = doc.ord_num; i > at; i--) doc.orders[i] = doc.orders[i-1];
                        doc.orders[at] = 0;
                        doc.ord_num++;
                        doc.dirty=true; reload_engine(&doc,module_path);
                    }
                    break;
                case SDLK_DELETE:
                    if (ui.page==0 && doc.data && ui.cur_row < doc.ord_num && doc.ord_num > 1) {
                        for (int i = ui.cur_row; i + 1 < doc.ord_num; i++) doc.orders[i] = doc.orders[i+1];
                        doc.ord_num--;
                        if (ui.cur_row >= doc.ord_num) ui.cur_row = doc.ord_num-1;
                        doc.dirty=true; reload_engine(&doc,module_path);
                    } else if (ui.page==1 && doc.data) {
                        st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                        if(c){ uint8_t *f=cell_field(c,ui.cur_field); uint8_t b=*f; if(b){ undo_push(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,ui.cur_field,b,0); *f=0; doc.dirty=true; reload_engine(&doc,module_path);} }
                    }
                    break;
                default:
                    if (ui.page==0 && doc.data && nib>=0 && ui.cur_row < doc.ord_num) {
                        uint8_t *ov = &doc.orders[ui.cur_row];
                        uint8_t before=*ov, after = hex_high ? (uint8_t)((*ov&0x0F)|((nib&0xF)<<4)) : (uint8_t)((*ov&0xF0)|(nib&0xF));
                        if(before!=after){ *ov=after; doc.dirty=true; reload_engine(&doc,module_path); }
                        hex_high=!hex_high;
                        continue;
                    }
                    if (ui.page==1 && doc.data) {
                        uint8_t nk = st3_note_key(k, ui.base_oct);
                        if (nk && ui.cur_field==0 && !ctrl) {
                            st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                            if (c) { uint8_t before=c->note; if(before!=nk){ undo_push(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,0,before,nk); c->note=nk; doc.dirty=true; reload_engine(&doc,module_path);} }
                            ui.cur_row = (ui.cur_row + ui.edit_step) % 64;
                            continue;
                        }
                        if (k==SDLK_PERIOD && !ctrl) {
                            st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                            if (c) { uint8_t before=c->note; if(before!=0xFF){ undo_push(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,0,before,0xFF); c->note=0xFF; doc.dirty=true; reload_engine(&doc,module_path);} }
                            ui.cur_row = (ui.cur_row + ui.edit_step) % 64;
                            continue;
                        }
                        if (nib>=0) {
                            edit_cell(&doc,&ui,nib,hex_high);
                            hex_high = !hex_high;
                            if (hex_high) reload_engine(&doc,module_path);
                        }
                    }
                    break;
                }
            }
        }
        st3_engine_state_t st;
        st3_engine_get_state(&st);
        if (st.playing) { ui.cur_row = st.row; ui.cur_pat = st.pattern; if (ui.cur_pat < 0) ui.cur_pat = 0; if (ui.cur_row < 0) ui.cur_row = 0; if (ui.cur_row > 63) ui.cur_row = 63; }
        draw_page(ren, ui.page, &st, &doc, &ui, module_path);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    st3_doc_free(&doc);
    st3_engine_shutdown();
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
