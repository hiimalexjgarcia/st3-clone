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
    {"Status Screen", "F9"},
    {"Quick Help", "F10"},
    {"Setup Screen", "Shift+F9"},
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

typedef enum { U_CELL=0, U_ORDER=1, U_GLOB=2 } undo_kind_t;
typedef struct { undo_kind_t kind; int a,b,c,d; int before,after; } undo_t;
#define UNDO_MAX 2048

typedef struct {
    int page;
    int cur_pat, cur_row, cur_ch, cur_field; /* F2: field 0=note 1=ins 2=vol 3=cmd 4=info */
    int top_row;
    int ord_row; /* F1 order list cursor */
    int ins_row; /* F3 instrument list cursor */
    int base_oct;
    int edit_step;
    undo_t undo[UNDO_MAX];
    int undo_len, undo_pos;
    /* input prompt */
    bool input_active;
    bool input_skip_text;
    char input_buf[256];
    char input_prompt[64];
    int input_kind; /* 1=saveas,2=songname,3=insname,4=load */
    int input_ins;
    bool mark_set;
    int mark_pat;
    int mark_row;
    bool menu_open;
    int menu_sel;
} ui_t;

static void prompt_open(ui_t *ui, int kind, int ins, const char *prompt, const char *initial) {
    ui->input_active = true;
    ui->input_skip_text = true;
    ui->input_kind = kind;
    ui->input_ins = ins;
    snprintf(ui->input_prompt, sizeof(ui->input_prompt), "%s", prompt ? prompt : "");
    snprintf(ui->input_buf, sizeof(ui->input_buf), "%s", initial ? initial : "");
    SDL_StartTextInput();
}

static void prompt_close(ui_t *ui) {
    ui->input_active = false;
    ui->input_skip_text = false;
    ui->input_buf[0] = '\0';
    SDL_StopTextInput();
}

static void undo_push(ui_t *ui, undo_t u){
    if(u.before==u.after) return;
    if(ui->undo_pos < ui->undo_len) ui->undo_len = ui->undo_pos;
    if(ui->undo_len < UNDO_MAX) { ui->undo[ui->undo_len++] = u; ui->undo_pos=ui->undo_len; }
    else { memmove(ui->undo, ui->undo+1, sizeof(undo_t)*(UNDO_MAX-1)); ui->undo[UNDO_MAX-1]=u; ui->undo_pos=ui->undo_len=UNDO_MAX; }
}
static void undo_push_cell(ui_t *ui, int pat,int row,int ch,int field,uint8_t before,uint8_t after){
    undo_t u={.kind=U_CELL,.a=pat,.b=row,.c=ch,.d=field,.before=before,.after=after}; undo_push(ui,u);
}
static uint8_t *cell_field(st3_cell_t *c,int field){
    switch(field){case 0:return &c->note;case 1:return &c->ins;case 2:return &c->vol;case 3:return &c->cmd;case 4:return &c->info;default:return &c->note;}
}
static void apply_undo(st3_doc_t *doc, ui_t *ui, bool redo){
    if(!redo && ui->undo_pos<=0) return;
    if(redo && ui->undo_pos>=ui->undo_len) return;
    undo_t *u = redo ? &ui->undo[ui->undo_pos++] : &ui->undo[--ui->undo_pos];
    int val = redo ? u->after : u->before;
    if (u->kind==U_CELL) {
        st3_cell_t *c = st3_doc_cell(doc,u->a,u->b,u->c);
        if(!c) return;
        *cell_field(c,u->d) = (uint8_t)val;
        ui->cur_pat=u->a; ui->cur_row=u->b; ui->cur_ch=u->c; ui->cur_field=u->d;
    } else if (u->kind==U_ORDER) {
        if (u->a>=0 && u->a < doc->ord_num) { doc->orders[u->a] = (uint8_t)val; ui->ord_row=u->a; ui->page=0; }
    } else if (u->kind==U_GLOB) {
        /* a: 0=speed 1=tempo 2=gvol 3=songname handled separately not here */
        if (u->a==0) doc->init_speed=(uint8_t)val;
        else if (u->a==1) doc->init_tempo=(uint8_t)val;
        else if (u->a==2) doc->global_vol=(uint8_t)val;
        st3_doc_set_header(doc);
    }
    doc->dirty=true;
}

static void cell_text(const st3_cell_t *c, char out[14]) {
    /* "C-4 01 20 A08" => 13 chars + NUL */
    static const char *notes[]={"C-","C#","D-","D#","E-","F-","F#","G-","G#","A-","A#","B-"};
    if(!c || c->note==ST3DOC_NOTE_NONE) { out[0]='.';out[1]='.';out[2]='.'; }
    else if(c->note==ST3DOC_NOTE_CUT) { out[0]='^';out[1]='^';out[2]='^'; }
    else { int sem=(c->note&0xF); int oct=(c->note>>4); if(sem>=0&&sem<=11&&oct<=9){out[0]=notes[sem][0];out[1]=notes[sem][1];out[2]=(char)('0'+oct);} else {out[0]='?';out[1]='?';out[2]='?';} }
    out[3]=' ';
    if(c && c->ins) snprintf(out+4,3,"%02X",c->ins); else {out[4]='.';out[5]='.';}
    out[6]=' ';
    if(c && c->vol!=ST3DOC_VOL_NONE) snprintf(out+7,3,"%02X",c->vol); else {out[7]='.';out[8]='.';}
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
        int start = ui->ord_row - 5; if (start < 0) start = 0;
        int ordn = doc?doc->ord_num:0;
        for (int i=0;i<16 && start+i < ordn; i++) {
            int o = start+i; uint8_t v = doc->orders[o];
            char b[40];
            const char *mark = (v==255)?"---":(v==254)?"+++":"   ";
            snprintf(b,sizeof(b)," %02X: %02X %s %s", o, v, mark, o==st->order?"<":" ");
            SDL_Color cbg = (o==ui->ord_row)?curbg:bg;
            draw_text(r, 2, 6+i, o==ui->ord_row?hi:(o==st->order?hi:fg), cbg, b);
        }
        if (doc) {
            snprintf(line,sizeof(line),"Song: %.28s", doc->name); draw_text(r, 28,6,fg,bg,line);
            snprintf(line,sizeof(line),"Orders:%3d  Patterns:%3d  Ins:%3d", doc->ord_num, doc->pat_num, doc->ins_num); draw_text(r,28,7,fg,bg,line);
            snprintf(line,sizeof(line),"Init Speed:%2d (S/s) Tempo:%3d (T/t) GVol:%02X (G/g)", doc->init_speed, doc->init_tempo, doc->global_vol); draw_text(r,28,8,fg,bg,line);
            snprintf(line,sizeof(line),"Edit order %02X (hex, Enter open pat, Ins/Del)", ui->ord_row); draw_text(r,28,10,dim,bg,line);
            draw_text(r,28,12,dim,bg,"Ctrl+Shift+N song name  Ctrl+W/Shift+S saveas");
        }
        draw_text(r,2,22,dim,bg,"Up/Dn Enter pat  Ins/Del hex  S/s spd T/t tmp G/g gvol (Shift=+)");
        break;
    }
    case 1: {
        SDL_Color fieldbg = {90, 90, 170, 255};
        int pat = ui->cur_pat;
        if (doc && pat >= doc->pat_num) pat = doc->pat_num?doc->pat_num-1:0;
        snprintf(line,sizeof(line),"Pat %02X Row %02X Ch %02X Field:%d Oct:%d Step:%d  (qwerty, A-Z cmd, [/] pat)", pat, ui->cur_row, ui->cur_ch, ui->cur_field, ui->base_oct, ui->edit_step);
        draw_text(r,1,5,hi,bg,line);
        int ch_start = 0;
        if (ui->cur_ch >= 4) ch_start = ui->cur_ch - 3;
        char hdr[96]; snprintf(hdr,sizeof(hdr),"Row  Ch%02d           Ch%02d           Ch%02d           Ch%02d", ch_start,ch_start+1,ch_start+2,ch_start+3);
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
                int cx = 5 + cidx*15;
                bool active_cell = (row==ui->cur_row && ch==ui->cur_ch);
                for (int k=0; k<13 && cx+k<COLS; k++) {
                    bool active_field = false;
                    if (active_cell) {
                        if (ui->cur_field==0) active_field = (k>=0 && k<=2);
                        else if (ui->cur_field==1) active_field = (k>=4 && k<=5);
                        else if (ui->cur_field==2) active_field = (k>=7 && k<=8);
                        else if (ui->cur_field==3) active_field = (k==10);
                        else if (ui->cur_field==4) active_field = (k>=11 && k<=12);
                    }
                    SDL_Color cfg = active_field ? hi : fg;
                    SDL_Color cbg = active_field ? fieldbg : (active_cell ? curbg : rbg);
                    draw_char(r, cx+k, 7+i, (unsigned char)ct[k], cfg, cbg);
                }
            }
        }
        draw_text(r,2,22,dim,bg,"Tab ch  [/] pat  F11/12 oct  +/- step  . cut  A-Z cmd  Ctrl+Z/Y/S");
        break;
    }
    case 2: {
        draw_text(r,2,5,hi,bg,"Instrument List  (Enter rename)");
        int top = ui->ins_row;
        int insn = doc?doc->ins_num:0;
        if (top > insn-10) top = insn-10;
        if (top < 0) top = 0;
        for (int i=0;i<14;i++) {
            int ins = top+i+1;
            if (!doc || ins>insn) break;
            const char *nm = st3_doc_instrument_name(doc, ins);
            int t = st3_doc_instrument_type(doc, ins);
            const char *ts = (t==1)?"SMP":(t==2)?"MEL":(t==3)?"BDR":(t==4)?"SNR":(t==5)?"TOM":(t==6)?"CYM":(t==7)?"HH ":"---";
            snprintf(line,sizeof(line)," %02d %-3s %.56s", ins, ts, nm?nm:"");
            SDL_Color cbg = (ins==ui->ins_row+1)?curbg:bg;
            draw_text(r,2,6+i, ins==ui->ins_row+1?hi:fg, cbg, line);
        }
        int sel = ui->ins_row+1;
        if (doc && sel>=1 && sel<=insn) {
            uint16_t pp = doc->ins_ptr[sel-1];
            size_t off = (size_t)pp*16u;
            if (pp != 0 && off + 80 <= doc->len) {
                const uint8_t *ib = doc->data + off;
                int t = ib[0];
                if (t==1) {
                    uint32_t len = ib[16]|((uint32_t)ib[17]<<8)|((uint32_t)ib[18]<<16)|((uint32_t)ib[19]<<24);
                    uint32_t lbeg = ib[20]|((uint32_t)ib[21]<<8)|((uint32_t)ib[22]<<16)|((uint32_t)ib[23]<<24);
                    uint32_t lend = ib[24]|((uint32_t)ib[25]<<8)|((uint32_t)ib[26]<<16)|((uint32_t)ib[27]<<24);
                    uint32_t c2 = ib[32]|((uint32_t)ib[33]<<8)|((uint32_t)ib[34]<<16)|((uint32_t)ib[35]<<24);
                    snprintf(line,sizeof(line),"Sample: Len:%u Loop:%u-%u C2:%u Vol:%u Flags:%02X", len,lbeg,lend,c2,ib[28],ib[31]);
                } else if (t>=2 && t<=7) {
                    snprintf(line,sizeof(line),"AdLib: type=%d vol=%u c2=%u", t, ib[28], ib[32]|((uint32_t)ib[33]<<8)|((uint32_t)ib[34]<<16)|((uint32_t)ib[35]<<24));
                } else {
                    snprintf(line,sizeof(line),"Type %d (unsupported/empty)", t);
                }
                draw_text(r,2,20,dim,bg,line);
            }
        }
        draw_text(r,2,22,dim,bg,"Up/Dn select  Enter rename  Ctrl+S save");
        break;
    }
    case 3:
        draw_text(r,2,5,hi,bg,"Instrument Library");
        draw_text(r,2,7,dim,bg,"Not implemented yet. Use F3 instrument list for S3M instruments.");
        break;
    case 4: {
        draw_text(r,2,5,hi,bg,"Info / Song");
        if (doc) {
            snprintf(line,sizeof(line),"Name: %.28s", doc->name); draw_text(r,2,7,fg,bg,line);
            snprintf(line,sizeof(line),"File: %.64s", loaded_path?loaded_path:"(none)"); draw_text(r,2,8,fg,bg,line);
            snprintf(line,sizeof(line),"Orders: %d   Patterns: %d   Instruments: %d", doc->ord_num, doc->pat_num, doc->ins_num); draw_text(r,2,9,fg,bg,line);
            snprintf(line,sizeof(line),"Init Speed: %d   Init Tempo: %d   Global Vol: %02X", doc->init_speed, doc->init_tempo, doc->global_vol); draw_text(r,2,10,fg,bg,line);
            draw_text(r,2,12,dim,bg,"S3M reference behavior: ST3.DOC/TECH.DOC; ARMANI.S3M loops infinitely.");
        } else {
            draw_text(r,2,7,dim,bg,"No module loaded.");
        }
        break;
    }
    case 5: {
        draw_text(r,2,5,hi,bg,"Status Screen (F9)");
        snprintf(line,sizeof(line),"Audio: %s  Device: %s", st3_engine_last_error(), st3_audio_device_name()); draw_text(r,2,7,fg,bg,line);
        snprintf(line,sizeof(line),"Mix rate: %d  Buffer: %d  PCM:%d  OPL:%d", st->mix_rate, st->mix_buffer_frames, st->pcm_voices, st->opl_voices); draw_text(r,2,8,fg,bg,line);
        snprintf(line,sizeof(line),"Playback: %s%s  Order:%03d Pat:%03d Row:%02d", st->playing?"PLAY":"STOP", st->paused?"/PAUSE":"", st->order, st->pattern, st->row); draw_text(r,2,9,fg,bg,line);
        draw_text(r,2,11,dim,bg,"Shift+F9 for Setup screen. 1-8 on Setup selects audio device.");
        break;
    }
    case 7: {
        draw_text(r,2,5,hi,bg,"Setup Screen (Shift+F9)");
        snprintf(line,sizeof(line),"Active device: %s", st3_audio_device_name()); draw_text(r,2,7,fg,bg,line);
        snprintf(line,sizeof(line),"Mix rate: %d  Buffer: %d", st->mix_rate, st->mix_buffer_frames); draw_text(r,2,8,fg,bg,line);
        draw_text(r,2,10,hi,bg,"Audio devices (press 1-8 to select/reopen):");
        int ndev = st3_audio_num_devices();
        for (int i=0;i<ndev && i<8;i++) {
            const char *dn = st3_audio_device_name_at(i);
            snprintf(line,sizeof(line)," %d. %.70s", i+1, dn?dn:"?");
            draw_text(r,2,11+i,fg,bg,line);
        }
        if (ndev<=0) draw_text(r,2,11,dim,bg," (none reported / dummy driver)");
        draw_text(r,2,20,dim,bg,"Palette/font/persistent config: planned.");
        break;
    }
    case 6:
        draw_text(r,2,5,hi,bg,"Quick Help");
        draw_text(r,2,7,fg,bg,"F1 Orders  F2 Pattern  F3 Instruments  F4 Library  F5 Info  F9 Status  Shift+F9 Setup");
        draw_text(r,2,8,fg,bg,"F5/Shift+F5 play song  F6 pattern  Shift+F6 play from order  F7 mark/cursor  Shift+F7 mark");
        draw_text(r,2,9,fg,bg,"F8 stop  Space pause  Esc menu  Ctrl+Q quit  Ctrl+S save  Ctrl+W saveas  Ctrl+R load");
        draw_text(r,2,10,fg,bg,"Pattern: qwerty note, . cut, A-Z cmd, [/] pat, Tab ch, F11/F12 oct, +/- step");
        draw_text(r,2,11,fg,bg,"Edit: Ctrl+Z undo  Ctrl+Y redo  Ctrl+N clear song  Ctrl+Shift+N name  Ctrl+P length");
        draw_text(r,2,12,fg,bg,"F1: Enter open pat, Ins/Del order, S/s spd T/t tmp G/g gvol  F3: Enter rename");
        break;
    default:
        draw_text(r,2,7,dim,bg,"Page not yet implemented."); break;
    }

    if (ui->input_active) {
        char p[400];
        snprintf(p,sizeof(p),"%s: %s_", ui->input_prompt, ui->input_buf);
        for(int x=0;x<COLS;x++) draw_char(r,x,ROWS-2,' ',hi,barbg);
        draw_text(r,0,ROWS-2,hi,barbg,p);
    } else if (ui->menu_open) {
        for(int x=0;x<COLS;x++) draw_char(r,x,ROWS-2,' ',hi,barbg);
        draw_text(r,0,ROWS-2,hi,barbg,"MENU: L Load  S Save  Q Quit  Esc close");
    } else {
        draw_text(r, 0, ROWS - 2, dim, bg, "F1-5/9/10 pages  F5-7 play F8 stop Space pause Esc menu Ctrl+S/W save Ctrl+Q quit");
    }

    if (ui->menu_open) {
        SDL_Color mbg = {20,20,60,255};
        for(int y=6;y<=13;y++) for(int x=22;x<=58;x++) draw_char(r,x,y,' ',hi,mbg);
        draw_text(r,24,6,hi,mbg," ST3 Clone Main Menu ");
        draw_text(r,24,8, ui->menu_sel==0?hi:fg, ui->menu_sel==0?curbg:mbg, " L  Load module...   ");
        draw_text(r,24,9, ui->menu_sel==1?hi:fg, ui->menu_sel==1?curbg:mbg, " S  Save module      ");
        draw_text(r,24,10,ui->menu_sel==2?hi:fg, ui->menu_sel==2?curbg:mbg, " Q  Quit             ");
        draw_text(r,24,12,dim,mbg,"Enter select  Esc close");
    }
}

static int hex_nibble(SDL_Keycode k, SDL_Keymod mod){
    (void)mod;
    if(k>=SDLK_0&&k<=SDLK_9) return k-SDLK_0;
    if(k>=SDLK_a&&k<=SDLK_f) return 10+k-SDLK_a;
    return -1;
}

/* Basic ST3-like qwerty note entry: returns S3M note byte (hi=oct, lo=0..11), ST3DOC_NOTE_NONE=no */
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
        default: return ST3DOC_NOTE_NONE;
    }
    int n = base_oct*12 + sem;
    int oct = n/12;
    int s = n%12;
    if (oct < 0) oct = 0;
    if (oct > 7) oct = 7;
    return (uint8_t)((oct<<4) | s);
}

static void edit_cell(st3_doc_t *doc, ui_t *ui, int nibble, bool high){
    st3_cell_t *c = st3_doc_cell(doc, ui->cur_pat, ui->cur_row, ui->cur_ch);
    if(!c) return;
    uint8_t *f = cell_field(c, ui->cur_field);
    uint8_t before=*f;
    uint8_t base = (ui->cur_field==2 && before==ST3DOC_VOL_NONE) ? 0u : before;
    uint8_t after;
    if(high) after = (uint8_t)((base & 0x0F) | ((nibble&0xF)<<4));
    else     after = (uint8_t)((base & 0xF0) | (nibble&0xF));
    if(ui->cur_field==2 && after>64) after=64;
    if(before==after) return;
    undo_push_cell(ui, ui->cur_pat,ui->cur_row,ui->cur_ch,ui->cur_field,before,after);
    *f=after; doc->dirty=true;
}

static void reload_engine_preserve(st3_doc_t *doc, bool preserve_pos){
    if(!doc) return;
    st3_engine_state_t st; st3_engine_get_state(&st);
    int ord = st.order, row = st.row; bool playing = st.playing;
    if(st3_doc_write_back(doc)!=0) return;
    if(st3_engine_load_s3m_mem(doc->data, doc->len)!=0) return;
    if (preserve_pos && doc->pat_num>0) {
        if (playing) st3_engine_play_at(ord, row);
        else st3_engine_goto(ord, row);
    }
}

static void save_and_reload(st3_doc_t *doc, const char *path){
    if(!doc || !doc->data || !path) return;
    st3_engine_state_t st; st3_engine_get_state(&st);
    int ord = st.order, row = st.row; bool playing = st.playing;
    if (st3_doc_save_file(doc, path)==0 && st3_engine_load_s3m_mem(doc->data, doc->len)==0) {
        if (playing) st3_engine_play_at(ord, row);
        else st3_engine_goto(ord, row);
    }
}

static void reload_engine(st3_doc_t *doc, const char *path){
    (void)path;
    reload_engine_preserve(doc, true);
}

int main(int argc, char **argv) {
    char module_path_buf[1024] = {0};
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
        if (!wav_out) { return 0; }
    }
    if (wav_out) {
        if (!module_path) { fprintf(stderr, "--render-wav requires module path\n"); return 1; }
        extern bool renderToWavFlag;
        renderToWavFlag = true;
        if (SDL_Init(0) != 0) { fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError()); return 1; }
        if (st3_engine_init(wav_rate, 1024, 0) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); SDL_Quit(); return 1; }
        if (st3_engine_load_s3m_file(module_path) != 0) { fprintf(stderr, "%s\n", st3_engine_last_error()); st3_engine_shutdown(); SDL_Quit(); return 1; }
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

    SDL_StopTextInput();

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
            if (e.type == SDL_TEXTINPUT && ui.input_active && !ui.input_skip_text) {
                size_t max_len = (ui.input_kind == 2 || ui.input_kind == 3) ? 28u : (sizeof(ui.input_buf) - 1u);
                size_t L = strlen(ui.input_buf);
                for (const char *p = e.text.text; *p && L < max_len; p++) {
                    unsigned char ch = (unsigned char)*p;
                    if (ch >= 0x20 && ch <= 0x7E) ui.input_buf[L++] = (char)ch;
                }
                ui.input_buf[L] = '\0';
            }
            if (e.type == SDL_KEYDOWN) {
                SDL_Keymod mod = e.key.keysym.mod;
                bool ctrl = (mod & KMOD_CTRL) != 0;
                bool shift = (mod & KMOD_SHIFT) != 0;
                SDL_Keycode k = e.key.keysym.sym;
                int nib = hex_nibble(k, mod);
                if (ctrl && k==SDLK_q) { running=false; continue; }
                if (ui.input_active) {
                    if (k==SDLK_ESCAPE) { prompt_close(&ui); continue; }
                    if (k==SDLK_RETURN || k==SDLK_KP_ENTER) {
                        int kind = ui.input_kind;
                        int ins = ui.input_ins;
                        char val[256];
                        snprintf(val, sizeof(val), "%s", ui.input_buf);
                        prompt_close(&ui);
                        if (kind==1 && doc.data) { /* saveas */
                            save_and_reload(&doc, val);
                        } else if (kind==2 && doc.data) {
                            memset(doc.name,0,sizeof(doc.name));
                            snprintf(doc.name,sizeof(doc.name),"%.28s",val);
                            st3_doc_set_header(&doc);
                        } else if (kind==3 && doc.data) {
                            st3_doc_set_instrument_name(&doc, ins, val);
                        } else if (kind==4) {
                            if (val[0]) {
                                st3_doc_t nd={0};
                                if (st3_doc_load_file(&nd, val)==0 && st3_engine_load_s3m_file(val)==0) {
                                    st3_doc_free(&doc); doc=nd;
                                    snprintf(module_path_buf,sizeof(module_path_buf),"%s",val); module_path=module_path_buf;
                                    ui.cur_pat=0; ui.cur_row=0; ui.cur_ch=0; ui.cur_field=0; ui.top_row=0;
                                    ui.ord_row=0; ui.ins_row=0;
                                    ui.undo_len=0; ui.undo_pos=0; ui.mark_set=false;
                                } else {
                                    st3_doc_free(&nd);
                                }
                            }
                        }
                        continue;
                    }
                    if (k==SDLK_BACKSPACE) { size_t L=strlen(ui.input_buf); if(L) ui.input_buf[L-1]=0; continue; }
                    continue;
                }
                if (ctrl && k==SDLK_w) {
                    if (doc.data) prompt_open(&ui, 1, 0, "Save module as", doc.path[0]?doc.path:"module.s3m");
                    continue;
                }
                if (ctrl && k==SDLK_r) {
                    prompt_open(&ui, 4, 0, "Load module", "");
                    continue;
                }
                if (ctrl && k==SDLK_n && !shift) {
                    st3_doc_t nd={0};
                    if (st3_doc_new_empty(&nd)==0) {
                        st3_doc_free(&doc);
                        doc=nd;
                        st3_engine_load_s3m_mem(doc.data, doc.len);
                        snprintf(module_path_buf,sizeof(module_path_buf),"%s","untitled.s3m");
                        module_path=module_path_buf;
                        ui.cur_pat=0; ui.cur_row=0; ui.cur_ch=0; ui.cur_field=0; ui.top_row=0;
                        ui.ord_row=0; ui.ins_row=0;
                        ui.undo_len=0; ui.undo_pos=0; ui.mark_set=false;
                    }
                    continue;
                }
                if (ctrl && k==SDLK_n && shift) {
                    if (doc.data) prompt_open(&ui, 2, 0, "Song name", doc.name);
                    continue;
                }
                if (ctrl && k==SDLK_p) {
                    if (doc.data) {
                        /* approximate length: count orders until 255, rough seconds from speed/tempo */
                        int ords=0; for(int i=0;i<doc.ord_num;i++){ if(doc.orders[i]==255) break; if(doc.orders[i]<254) ords++; }
                        int rows = ords*64;
                        int spd = doc.init_speed?doc.init_speed:6;
                        int tmp = doc.init_tempo?doc.init_tempo:125;
                        double sec = (tmp > 0) ? (rows * spd * 2.5 / tmp) : 0.0;
                        char msg[128]; snprintf(msg,sizeof(msg),"Approx length: %d orders, ~%02d:%02d", ords, (int)sec/60, (int)sec%60);
                        fprintf(stderr,"%s\n",msg);
                    }
                    continue;
                }
                if (ui.menu_open) {
                    if (k==SDLK_ESCAPE) { ui.menu_open=false; continue; }
                    if (k==SDLK_UP) { ui.menu_sel=(ui.menu_sel+2)%3; continue; }
                    if (k==SDLK_DOWN) { ui.menu_sel=(ui.menu_sel+1)%3; continue; }
                    if (k==SDLK_l || (k==SDLK_RETURN && ui.menu_sel==0)) { ui.menu_open=false; prompt_open(&ui, 4, 0, "Load module", ""); continue; }
                    if (k==SDLK_s || (k==SDLK_RETURN && ui.menu_sel==1)) {
                        ui.menu_open=false;
                        if (doc.data) { save_and_reload(&doc, doc.path); }
                        continue;
                    }
                    if (k==SDLK_q || (k==SDLK_RETURN && ui.menu_sel==2)) { running=false; continue; }
                    continue;
                }
                if (k==SDLK_ESCAPE) { ui.menu_open=true; ui.menu_sel=0; continue; }
                if (ctrl && shift && k==SDLK_s) {
                    if (doc.data) prompt_open(&ui, 1, 0, "Save as", doc.path[0]?doc.path:"module.s3m");
                    continue;
                }
                if (ctrl && k==SDLK_s) {
                    if (doc.data) {
                        save_and_reload(&doc, doc.path);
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
                case SDLK_F5:
                    ui.page = 4;
                    {
                        st3_engine_state_t t; st3_engine_get_state(&t);
                        if (shift || !t.playing) st3_engine_play(0);
                    }
                    break;
                case SDLK_F6: {
                    st3_engine_state_t t; st3_engine_get_state(&t);
                    if (shift) st3_engine_play(t.order);
                    else st3_engine_play(t.playing ? t.order : 0); /* MVP: plays from order; pattern-only play pending */
                    break;
                }
                case SDLK_F7:
                    if (shift) {
                        if (ui.mark_set && ui.mark_row == ui.cur_row && ui.mark_pat == ui.cur_pat) ui.mark_set = false;
                        else { ui.mark_row = ui.cur_row; ui.mark_pat = ui.cur_pat; ui.mark_set = true; }
                    } else {
                        st3_engine_state_t t; st3_engine_get_state(&t);
                        int row = ui.mark_set ? ui.mark_row : ui.cur_row;
                        st3_engine_play_at(t.order, row);
                    }
                    break;
                case SDLK_F8: st3_engine_stop(); break;
                case SDLK_F9:
                    ui.page = shift ? 7 : 5;
                    break;
                case SDLK_F10: ui.page = 6; break;
                case SDLK_SPACE: st3_engine_toggle_pause(); break;
                case SDLK_LEFT:
                    if (ui.page==1) {
                        if (ctrl) { if (doc.data && ui.cur_pat>0) ui.cur_pat--; }
                        else { if(ui.cur_field>0) ui.cur_field--; else if(ui.cur_ch>0){ui.cur_ch--; ui.cur_field=4;} }
                        hex_high=true;
                    } else { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order>0?t.order-1:0,0); }
                    break;
                case SDLK_RIGHT:
                    if (ui.page==1) {
                        if (ctrl) { if (doc.data && ui.cur_pat+1<doc.pat_num) ui.cur_pat++; }
                        else { if(ui.cur_field<4) ui.cur_field++; else if(ui.cur_ch<31){ui.cur_ch++; ui.cur_field=0;} }
                        hex_high=true;
                    } else { st3_engine_state_t t; st3_engine_get_state(&t); st3_engine_goto(t.order+1,0); }
                    break;
                case SDLK_LEFTBRACKET:
                    if (ui.page==1 && doc.data && ui.cur_pat>0) { ui.cur_pat--; hex_high=true; }
                    break;
                case SDLK_RIGHTBRACKET:
                    if (ui.page==1 && doc.data && ui.cur_pat+1<doc.pat_num) { ui.cur_pat++; hex_high=true; }
                    break;
                case SDLK_UP:
                    if (ui.page==0) { if(ui.ord_row>0) ui.ord_row--; }
                    else if (ui.page==2) { if(ui.ins_row>0) ui.ins_row--; }
                    else { if(ui.cur_row>0) ui.cur_row--; }
                    hex_high=true;
                    break;
                case SDLK_DOWN:
                    if (ui.page==0) {
                        int maxo = (doc.data && doc.ord_num>0) ? (doc.ord_num-1) : 0;
                        if (ui.ord_row < maxo) ui.ord_row++;
                    } else if (ui.page==2) {
                        int maxi = (doc.data && doc.ins_num>0) ? (doc.ins_num-1) : 0;
                        if (ui.ins_row < maxi) ui.ins_row++;
                    } else {
                        if (ui.cur_row < 63) ui.cur_row++;
                    }
                    hex_high = true;
                    break;
                case SDLK_PAGEUP:
                    if (ui.page==0) ui.ord_row = ui.ord_row>=16?ui.ord_row-16:0;
                    else if (ui.page==2) ui.ins_row = ui.ins_row>=14?ui.ins_row-14:0;
                    else ui.cur_row = ui.cur_row>=16?ui.cur_row-16:0;
                    hex_high=true;
                    break;
                case SDLK_PAGEDOWN:
                    if (ui.page==0) {
                        int maxo = (doc.data && doc.ord_num>0) ? (doc.ord_num-1) : 0;
                        ui.ord_row = ui.ord_row+16<=maxo?ui.ord_row+16:maxo;
                    } else if (ui.page==2) {
                        int maxi = (doc.data && doc.ins_num>0) ? (doc.ins_num-1) : 0;
                        ui.ins_row = ui.ins_row+14<=maxi?ui.ins_row+14:maxi;
                    } else {
                        ui.cur_row = ui.cur_row+16<64?ui.cur_row+16:63;
                    }
                    hex_high=true;
                    break;
                case SDLK_HOME:
                    if (ui.page==1) ui.cur_row=0;
                    else if (ui.page==0) ui.ord_row=0;
                    else if (ui.page==2) ui.ins_row=0;
                    else st3_engine_goto(0,0);
                    hex_high=true;
                    break;
                case SDLK_END:
                    if (ui.page==1) ui.cur_row=63;
                    else if (ui.page==0) ui.ord_row = (doc.data && doc.ord_num>0) ? (doc.ord_num-1) : 0;
                    else if (ui.page==2) ui.ins_row = (doc.data && doc.ins_num>0) ? (doc.ins_num-1) : 0;
                    hex_high=true;
                    break;
                case SDLK_TAB: ui.cur_ch = (ui.cur_ch + (shift?-1:1) + 32) % 32; hex_high=true; break;
                case SDLK_F11: if(ui.base_oct>0) ui.base_oct--; break;
                case SDLK_F12: if(ui.base_oct<7) ui.base_oct++; break;
                case SDLK_PLUS: case SDLK_KP_PLUS: case SDLK_EQUALS:
                    if(ui.edit_step<16) ui.edit_step++;
                    break;
                case SDLK_MINUS: case SDLK_KP_MINUS:
                    if(ui.edit_step>0) ui.edit_step--;
                    break;
                case SDLK_INSERT:
                    if (ui.page==0 && doc.data && doc.ord_num < ST3DOC_MAX_ORDERS) {
                        int at = ui.ord_row < 0 ? 0 : ui.ord_row;
                        if (at > doc.ord_num) at = doc.ord_num;
                        for (int i = doc.ord_num; i > at; i--) doc.orders[i] = doc.orders[i-1];
                        doc.orders[at] = 0;
                        doc.ord_num++;
                        doc.dirty=true; reload_engine(&doc,module_path);
                    }
                    break;
                case SDLK_DELETE:
                    if (ui.page==0 && doc.data && ui.ord_row < doc.ord_num && doc.ord_num > 1) {
                        for (int i = ui.ord_row; i + 1 < doc.ord_num; i++) doc.orders[i] = doc.orders[i+1];
                        doc.ord_num--;
                        if (ui.ord_row >= doc.ord_num) ui.ord_row = doc.ord_num-1;
                        doc.dirty=true; reload_engine(&doc,module_path);
                    } else if (ui.page==1 && doc.data) {
                        st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                        if(c){ uint8_t *f=cell_field(c,ui.cur_field); uint8_t b=*f; uint8_t empty=(ui.cur_field==0)?ST3DOC_NOTE_NONE:(ui.cur_field==2)?ST3DOC_VOL_NONE:0u; if(b!=empty){ undo_push_cell(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,ui.cur_field,b,empty); *f=empty; doc.dirty=true; reload_engine(&doc,module_path);} }
                    }
                    break;
                default:
                    if ((ui.page==5 || ui.page==7) && k>=SDLK_1 && k<=SDLK_8) {
                        int idx = (int)(k-SDLK_1);
                        const char *dn = st3_audio_device_name_at(idx);
                        if (dn) { st3_audio_set_device(dn); st3_audio_reopen(); }
                        continue;
                    }

                    if (ui.page==0 && doc.data && !ctrl) {
                        if ((k==SDLK_RETURN || k==SDLK_KP_ENTER) && ui.ord_row>=0 && ui.ord_row<doc.ord_num) {
                            uint8_t target = doc.orders[ui.ord_row];
                            if (target < doc.pat_num) {
                                ui.page=1; ui.cur_pat=target; ui.cur_row=0; ui.top_row=0; hex_high=true;
                            }
                            continue;
                        }
                        if (k==SDLK_s || k==SDLK_t || k==SDLK_g) {
                            int kind = (k==SDLK_s)?0:(k==SDLK_t)?1:2;
                            uint8_t before = (kind==0)?doc.init_speed:(kind==1)?doc.init_tempo:doc.global_vol;
                            int v = (int)before + (shift?1:-1);
                            if (kind==0) { if(v<1)v=1; if(v>255)v=255; }
                            else if (kind==1) { if(v<32)v=32; if(v>255)v=255; }
                            else { if(v<0)v=0; if(v>64)v=64; }
                            if ((uint8_t)v!=before){
                                undo_t u={.kind=U_GLOB,.a=kind,.b=0,.c=0,.d=0,.before=before,.after=(uint8_t)v};
                                undo_push(&ui,u);
                                if(kind==0) doc.init_speed=(uint8_t)v;
                                else if(kind==1) doc.init_tempo=(uint8_t)v;
                                else doc.global_vol=(uint8_t)v;
                                st3_doc_set_header(&doc); reload_engine(&doc,module_path);
                            }
                            continue;
                        }
                    }
                    if (ui.page==2 && doc.data && (k==SDLK_RETURN || k==SDLK_KP_ENTER)) {
                        int ins = ui.ins_row+1;
                        if (ins>=1 && ins<=doc.ins_num) {
                            char prompt[64];
                            snprintf(prompt,sizeof(prompt),"Ins %02d name",ins);
                            prompt_open(&ui, 3, ins, prompt, st3_doc_instrument_name(&doc,ins));
                        }
                        continue;
                    }
                    if (ui.page==0 && doc.data && !ctrl && nib>=0 && ui.ord_row < doc.ord_num) {
                        uint8_t *ov = &doc.orders[ui.ord_row];
                        uint8_t before=*ov, after = hex_high ? (uint8_t)((*ov&0x0F)|((nib&0xF)<<4)) : (uint8_t)((*ov&0xF0)|(nib&0xF));
                        if(before!=after){ undo_t u={.kind=U_ORDER,.a=ui.ord_row,.b=0,.c=0,.d=0,.before=before,.after=after}; undo_push(&ui,u); *ov=after; doc.dirty=true; reload_engine(&doc,module_path); }
                        hex_high=!hex_high;
                        continue;
                    }
                    if (ui.page==1 && doc.data) {
                        if (ui.cur_field==0) {
                            if (!ctrl) {
                                uint8_t nk = st3_note_key(k, ui.base_oct);
                                if (nk!=ST3DOC_NOTE_NONE) {
                                    st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                                    if (c) { uint8_t before=c->note; if(before!=nk){ undo_push_cell(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,0,before,nk); c->note=nk; doc.dirty=true; reload_engine(&doc,module_path);} }
                                    ui.cur_row = (ui.cur_row + ui.edit_step) % 64;
                                } else if (k==SDLK_PERIOD) {
                                    st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                                    if (c) { uint8_t before=c->note; if(before!=ST3DOC_NOTE_CUT){ undo_push_cell(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,0,before,ST3DOC_NOTE_CUT); c->note=ST3DOC_NOTE_CUT; doc.dirty=true; reload_engine(&doc,module_path);} }
                                    ui.cur_row = (ui.cur_row + ui.edit_step) % 64;
                                }
                            }
                        } else if (ui.cur_field==3) {
                            if (!ctrl && k>=SDLK_a && k<=SDLK_z) {
                                uint8_t cmd = (uint8_t)(k - SDLK_a + 1);
                                st3_cell_t *c = st3_doc_cell(&doc, ui.cur_pat, ui.cur_row, ui.cur_ch);
                                if (c) { uint8_t before=c->cmd; if(before!=cmd){ undo_push_cell(&ui,ui.cur_pat,ui.cur_row,ui.cur_ch,3,before,cmd); c->cmd=cmd; doc.dirty=true; reload_engine(&doc,module_path);} }
                                ui.cur_field = 4;
                                hex_high = true;
                            }
                        } else if (!ctrl && nib>=0) {
                            edit_cell(&doc,&ui,nib,hex_high);
                            hex_high = !hex_high;
                            if (hex_high) reload_engine(&doc,module_path);
                        }
                    }
                    break;
                }
            }
        }
        ui.input_skip_text = false;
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
