#include "app/ui_render_internal.h"

#include <stdio.h>
#include <string.h>

#include "app/ui_grid.h"

void ui_render_status_page(SDL_Renderer *r, const st3_engine_state_t *st, const st3_doc_t *doc) {
    char line[128];
    st3_doc_mem_stats_t ms;
    memset(&ms, 0, sizeof(ms));
    if (doc) st3_doc_memory_stats(doc, &ms);

    ui_draw_text(r, 4, 16, PAL.panel_fg, PAL.panel, "Memory taken by:          KB      Bytes   Details");
    snprintf(line, sizeof(line), "Patterns             %5zuK  %9zu   %d pattern(s)",
             (ms.pattern_bytes + 512u) / 1024u, ms.pattern_bytes, doc ? (int)doc->pat_num : 0);
    ui_draw_text_n(r, 4, 18, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Samples              %5zuK  %9zu   %d PCM, %d AdLib",
             (ms.sample_bytes + 512u) / 1024u, ms.sample_bytes, ms.used_samples, ms.used_adlib);
    ui_draw_text_n(r, 4, 19, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Instruments          %5zuK  %9zu   %d slot(s)",
             (ms.instrument_bytes + 512u) / 1024u, ms.instrument_bytes, doc ? (int)doc->ins_num : 0);
    ui_draw_text_n(r, 4, 20, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "Song (Pat+Smp)       %5zuK  %9zu   %d active order(s)",
             (ms.song_bytes + 512u) / 1024u, ms.song_bytes, ms.active_orders);
    ui_draw_text_n(r, 4, 21, 72, PAL.panel_fg, PAL.panel, line);
    snprintf(line, sizeof(line), "S3M File             %5zuK  %9zu   header %zu B",
             (ms.total_file_bytes + 512u) / 1024u, ms.total_file_bytes, ms.header_bytes);
    ui_draw_text_n(r, 4, 22, 72, PAL.panel_fg, PAL.panel, line);

    ui_draw_text(r, 4, 24, PAL.panel_fg, PAL.panel, "Engine & Audio Status");
    ui_draw_well(r, 4, 26, 72, 20, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "Audio       : %s", st3_engine_last_error());
    ui_draw_text_n(r, 6, 27, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Device      : %.54s", st3_audio_device_name());
    ui_draw_text_n(r, 6, 28, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Mix rate    : %d Hz   Buffer: %d frames", st->mix_rate, st->mix_buffer_frames);
    ui_draw_text_n(r, 6, 29, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Voices      : PCM %d   OPL %d", st->pcm_voices, st->opl_voices);
    ui_draw_text_n(r, 6, 30, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Soundcard   : %s (pref: %s)",
             st3_config_soundcard_name(st->soundcard),
             st3_config_soundcard_name(st->soundcard_pref));
    ui_draw_text_n(r, 6, 31, 68, PAL.well_fg, PAL.well_bg, line);
    snprintf(line, sizeof(line), "Playback    : %s%s  Order:%03d Pat:%03d Row:%02d",
             st->playing ? (st->pattern_loop ? "PLAY/PAT" : "PLAY")
                         : (st->auditioning ? "AUD" : "STOP"),
             st->paused ? "/PAUSE" : "", st->order, st->pattern, st->row);
    ui_draw_text_n(r, 6, 32, 68, PAL.well_hi, PAL.well_bg, line);

    ui_draw_text_n(r, 6, 34, 68, PAL.well_white, PAL.well_bg, "Output Devices (1-8 select):");
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 8; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.64s", i + 1, dn ? dn : "?");
        ui_draw_text_n(r, 6, 35 + i, 68, PAL.well_fg, PAL.well_bg, line);
    }
    if (ndev <= 0) {
        ui_draw_text_n(r, 6, 35, 68, PAL.well_fg, PAL.well_bg, " (none reported / dummy driver)");
    }
    ui_draw_text_n(r, 6, 44, 68, PAL.well_fg, PAL.well_bg,
                   "Shift+F9 for colors, dirs, chords, and audio settings.");
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "1-8 select audio device   Shift+F9 configuration   Ctrl+P approx length");
}

static void draw_setup_row(SDL_Renderer *r, int x, int row_y, int w, bool selected, const char *text) {
    char pad[80];
    snprintf(pad, sizeof(pad), "%-*.*s", w, w, text);
    ui_draw_text_n(r, x, row_y, w, selected ? PAL.field_fg : PAL.well_fg,
                   selected ? PAL.field_bg : PAL.well_bg, pad);
}

void ui_render_setup_page(SDL_Renderer *r, const st3_engine_state_t *st, const ui_t *ui) {
    char line[128];

    /* Left: 13-color VGA RGB (0..63) editor */
    ui_draw_text(r, 3, 16, ui->setup_zone == SETUP_ZONE_COLORS ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Screen colors");
    ui_draw_well(r, 8, 18, 8, 16, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < 16; i++) {
        int y = 18 + i;
        if (i < ST3_CUSTOM_COLORS) {
            SDL_Color sw = ui_render_vga6_color(ui->cfg.custom_rgb[i]);
            ui_fill_cells(r, 5, y, 2, 1, sw);
            if (ui->setup_zone == SETUP_ZONE_COLORS && i == ui->setup_color_row) {
                ui_draw_char(r, 3, y, (unsigned char)UI_GLYPH_ARROW_R, PAL.panel_fg, PAL.panel);
            }
            for (int c = 0; c < 3; c++) {
                char num[4];
                snprintf(num, sizeof(num), "%02u", (unsigned)ui->cfg.custom_rgb[i][c]);
                bool sel = (ui->setup_zone == SETUP_ZONE_COLORS &&
                            i == ui->setup_color_row && c == ui->setup_color_chan);
                ui_draw_text_n(r, 8 + c * 3, y, 2,
                               sel ? PAL.field_fg : PAL.well_fg,
                               sel ? PAL.field_bg : PAL.well_bg, num);
                if (c < 2) {
                    ui_draw_char(r, 10 + c * 3, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
                }
            }
        } else {
            SDL_Color lk = (i == 13) ? (SDL_Color){0, 178, 0, 255}
                         : (i == 14) ? (SDL_Color){0, 0, 0, 255}
                         : (SDL_Color){154, 150, 146, 255};
            ui_fill_cells(r, 5, y, 2, 1, lk);
            ui_draw_text_n(r, 8, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
            ui_draw_char(r, 10, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
            ui_draw_text_n(r, 11, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
            ui_draw_char(r, 13, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
            ui_draw_text_n(r, 14, y, 2, PAL.panel_dim, PAL.well_bg, "xx");
        }
    }

    /* Right: Audio & Display Settings */
    ui_draw_text(r, 21, 16, ui->setup_zone == SETUP_ZONE_SETTINGS ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Audio & Display Settings");
    ui_draw_bevel_frame(r, 21, 17, 56, 17, PAL.panel, PAL.bevel_hi, PAL.bevel_lo, false, 1);
    ui_draw_well(r, 23, 18, 52, 6, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    bool in_set = (ui->setup_zone == SETUP_ZONE_SETTINGS);

    snprintf(line, sizeof(line), " Soundcard : %-6s (active: %s)",
             st3_config_soundcard_name(ui->cfg.soundcard),
             st3_config_soundcard_name(st->soundcard));
    draw_setup_row(r, 23, 18, 52, in_set && ui->setup_row == 0, line);

    snprintf(line, sizeof(line), " Mix Rate  : %d Hz (active: %d Hz)",
             ui->cfg.mix_rate, st->mix_rate);
    draw_setup_row(r, 23, 19, 52, in_set && ui->setup_row == 1, line);

    snprintf(line, sizeof(line), " Buffer    : %d frames", ui->cfg.mix_buffer_frames);
    draw_setup_row(r, 23, 20, 52, in_set && ui->setup_row == 2, line);

    snprintf(line, sizeof(line), " Palette   : %s", st3_config_palette_name(ui->cfg.palette));
    draw_setup_row(r, 23, 21, 52, in_set && ui->setup_row == 3, line);

    snprintf(line, sizeof(line), " Font      : %s", ui->cfg.font_bold ? "8x8 Bold" : "8x8 Thin");
    draw_setup_row(r, 23, 22, 52, in_set && ui->setup_row == 4, line);

    snprintf(line, sizeof(line), " Win Scale : %dx (%dx%d)",
             ui->cfg.window_scale,
             UI_COLS * UI_CW * ui->cfg.window_scale,
             UI_ROWS * UI_CH * ui->cfg.window_scale);
    draw_setup_row(r, 23, 23, 52, in_set && ui->setup_row == 5, line);

    ui_draw_text_n(r, 23, 25, 52, PAL.panel_fg, PAL.panel, "Audio Device (0=default, 1-8 select)");
    ui_draw_well(r, 23, 26, 52, 7, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    snprintf(line, sizeof(line), "Active: %.44s", st3_audio_device_name());
    ui_draw_text_n(r, 23, 26, 52, PAL.well_hi, PAL.well_bg, line);
    int ndev = st3_audio_num_devices();
    for (int i = 0; i < ndev && i < 6; i++) {
        const char *dn = st3_audio_device_name_at(i);
        snprintf(line, sizeof(line), " %d. %.48s", i + 1, dn ? dn : "?");
        ui_draw_text_n(r, 23, 27 + i, 52, PAL.well_fg, PAL.well_bg, line);
    }
    if (ndev <= 0) {
        ui_draw_text_n(r, 23, 28, 52, PAL.well_fg, PAL.well_bg, " (none reported / dummy driver)");
    }

    /* Middle: Default directories */
    ui_inline_field_t inl = ui_inline_field(NULL, ui);
    bool in_dirs = (ui->setup_zone == SETUP_ZONE_DIRS);
    ui_draw_text(r, 3, 35, in_dirs && ui->setup_dir_row == 0 ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Instrument dir");
    ui_draw_text(r, 3, 36, in_dirs && ui->setup_dir_row == 1 ? PAL.bevel_hi : PAL.panel_fg,
                 PAL.panel, "Song directory");
    ui_draw_well(r, 19, 35, 58, 2, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    if (inl == UI_INLINE_SETUP_INS_DIR) {
        ui_draw_inline_text_field(r, 19, 35, 58, (int)(sizeof(ui->cfg.ins_dir) - 1u),
                                  ui->cfg.ins_dir, true, PAL.well_fg, PAL.well_bg);
    } else {
        draw_setup_row(r, 19, 35, 58, in_dirs && ui->setup_dir_row == 0,
                       ui->cfg.ins_dir[0] ? ui->cfg.ins_dir : "(module dir)");
    }
    if (inl == UI_INLINE_SETUP_SONG_DIR) {
        ui_draw_inline_text_field(r, 19, 36, 58, (int)(sizeof(ui->cfg.song_dir) - 1u),
                                  ui->cfg.song_dir, true, PAL.well_fg, PAL.well_bg);
    } else {
        draw_setup_row(r, 19, 36, 58, in_dirs && ui->setup_dir_row == 1,
                       ui->cfg.song_dir[0] ? ui->cfg.song_dir : "(current dir)");
    }

    /* Bottom: Editing Chords table + key legend */
    bool in_ch = (ui->setup_zone == SETUP_ZONE_CHORDS);
    ui_draw_text(r, 3, 39, in_ch ? PAL.bevel_hi : PAL.panel_fg, PAL.panel, "Editing Chords");
    ui_draw_well(r, 19, 39, 31, ST3_CHORD_COUNT, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    for (int i = 0; i < ST3_CHORD_COUNT; i++) {
        int y = 39 + i;
        char nm[16];
        bool sname = (in_ch && ui->setup_chord_row == i && ui->setup_chord_col == 0);
        if (inl == UI_INLINE_SETUP_CHORD_NAME && ui->setup_chord_row == i) {
            ui_draw_inline_text_field(r, 19, y, 10, 10, ui->cfg.chords[i].name,
                                      true, PAL.well_fg, PAL.well_bg);
        } else {
            snprintf(nm, sizeof(nm), "%-10.10s", ui->cfg.chords[i].name[0] ? ui->cfg.chords[i].name : "-");
            ui_draw_text_n(r, 19, y, 10, sname ? PAL.field_fg : PAL.well_fg,
                           sname ? PAL.field_bg : PAL.well_bg, nm);
        }
        ui_draw_char(r, 29, y, (unsigned char)UI_GLYPH_VLINE, PAL.panel_dim, PAL.well_bg);
        for (int j = 0; j < ST3_CHORD_NOTES; j++) {
            char nb[8];
            snprintf(nb, sizeof(nb), " %-3s ", st3_chord_note_name(ui->cfg.chords[i].notes[j]));
            bool snt = (in_ch && ui->setup_chord_row == i && ui->setup_chord_col == j + 1);
            ui_draw_text_n(r, 30 + j * 5, y, 5, snt ? PAL.field_fg : PAL.well_fg,
                           snt ? PAL.field_bg : PAL.well_bg, nb);
        }
    }

    ui_draw_text(r, 52, 39, PAL.panel_fg, PAL.panel, "Tab   : switch zone");
    ui_draw_text(r, 52, 40, PAL.panel_fg, PAL.panel, "D     : default colors");
    ui_draw_text(r, 52, 41, PAL.panel_fg, PAL.panel, "+/-   : bright / note");
    ui_draw_text(r, 52, 42, PAL.panel_fg, PAL.panel, "[/]   : adj RGB channel");
    ui_draw_text(r, 52, 43, PAL.panel_fg, PAL.panel, "Enter : edit field");
    ui_draw_text(r, 52, 44, PAL.panel_fg, PAL.panel, "S / R : save / reset all");
    ui_draw_text(r, 52, 45, PAL.panel_fg, PAL.panel, "0/1-8 : audio device");

    if (ui->setup_status[0]) {
        ui_draw_text_n(r, 3, 47, 74, PAL.bevel_hi, PAL.panel, ui->setup_status);
    } else {
        snprintf(line, sizeof(line), "Config: %.66s", ui->cfg_path[0] ? ui->cfg_path : "(default)");
        ui_draw_text_n(r, 3, 47, 74, PAL.panel_dim, PAL.panel, line);
    }
    ui_draw_text(r, 3, 48, PAL.panel_dim, PAL.panel,
                 "Tab zone  Arrows move  +/- bright/note  D colors  S save  R defaults");
}

void ui_render_help_page(SDL_Renderer *r, const ui_t *ui) {
    char footer[96];
    switch (ui->help_page) {
    case UI_HELP_F1:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; ORDER LIST / VARIABLES");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "TAB        Toggle subwindow (Orders/Channels/Globals/Song)");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "G / ENTER  Go to pattern under cursor");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "0..9       Enter decimal order / hex global value");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "+/-        Adjust value (Orders: ++/-- skip/end)");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "INS/DEL    Insert / delete order entry");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "S/s, T/t   Adjust initial speed / tempo");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "SPACE      Toggle channel / flag option");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-S      Toggle stereo (in Global Vars or Menu)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-A      Toggle Amiga limits (in Global Vars)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-M      Toggle MOD edit mode (in Global Vars)");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "SONG       Type inline + Bksp (Ctrl+Shift+N modal)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "NOTE: Default channel panning (0..F beside channel name)");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "      saves to S3M defaultpan252 extension.");
        break;
    case UI_HELP_F2_EFFECTS:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 1/3: EFFECTS (F10 next page)");
        ui_draw_text(r, 2, 17, PAL.panel_fg, PAL.panel, "Axx Set speed to xx (default 06)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "Bxx Jump to order xx");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "Cxx Break pattern to row xx");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "D0y Volume slide down by y");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "Dx0 Volume slide up by x");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "DFy Fine vol slide down by y(!=0,F)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "DxF Fine vol slide up by x(!=0,F)");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "Exx Slide down by xx (00..DF)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "EFx Fine slide down by x");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "EEx Extra fine slide down by x");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "Fxx Slide up by xx (00..DF)");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "FFx Fine slide up by x");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "FEx Extra fine slide up by x");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "Gxx Tone portamento, speed xx");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "Hxy Vibrato, speed x and depth y");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "Ixy Tremor ontime x, offtime y");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "Jxy Arpeggio; halfnotes x, y, 0");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "Kxy Dual: H00 & Dxy");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "Lxy Dual: G00 & Dxy");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "Oxx Set SampleOffset=xx00h");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "Qxy Retrig note (see right)");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "Rxy Tremolo speed x, depth y");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "Sxy Special commands (top-right)");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "Txx Tempo=xx (20..FF, def:7Dh)");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "Uxx Fine vibrato (see Hxx)");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "Vxx Set global volume (0..40h)");
        ui_draw_text(r, 2, 43, PAL.panel_dim, PAL.panel, "Xxx unused amiga command 8xx");

        ui_draw_text(r, 40, 17, PAL.panel_dim, PAL.panel, "S0x Set filter (1/0/F)");
        ui_draw_text(r, 40, 18, PAL.panel_fg, PAL.panel, "S1x Glissando control x=0/1");
        ui_draw_text(r, 40, 19, PAL.panel_fg, PAL.panel, "S2x Set finetune");
        ui_draw_text(r, 40, 20, PAL.panel_fg, PAL.panel, "S3x Set vibrato waveform x");
        ui_draw_text(r, 40, 21, PAL.panel_fg, PAL.panel, "S4x Set tremolo waveform x");
        ui_draw_text(r, 40, 22, PAL.panel_fg, PAL.panel, "S8x Set pan position (0..F)");
        ui_draw_text(r, 40, 23, PAL.panel_dim, PAL.panel, "SAx old stereo control");
        ui_draw_text(r, 40, 24, PAL.panel_fg, PAL.panel, "SBx Loop (x=cnt)/Start (x=0)");
        ui_draw_text(r, 40, 25, PAL.panel_fg, PAL.panel, "SCx NoteCut in x frames");
        ui_draw_text(r, 40, 26, PAL.panel_fg, PAL.panel, "SDx NoteDelay for x frames");
        ui_draw_text(r, 40, 27, PAL.panel_fg, PAL.panel, "SEx PatternDelay for x rows");
        ui_draw_text(r, 40, 28, PAL.panel_dim, PAL.panel, "SFx FunkRepeat, x=speed");

        ui_draw_text(r, 40, 30, PAL.panel_fg, PAL.panel, "Vibrato waveforms (S3x & S4x)");
        ui_draw_text(r, 41, 31, PAL.panel_fg, PAL.panel, "0:sinewave    1:ramp down");
        ui_draw_text(r, 41, 32, PAL.panel_fg, PAL.panel, "2:squarewave  3:random");
        ui_draw_text(r, 41, 33, PAL.panel_fg, PAL.panel, "+4:don't reset waveform");

        ui_draw_text(r, 40, 35, PAL.panel_fg, PAL.panel, "Retrig note infobyte (Qxy)");
        ui_draw_text(r, 41, 36, PAL.panel_fg, PAL.panel, "y=frames between retrigs");
        ui_draw_text(r, 41, 37, PAL.panel_fg, PAL.panel, "x=volume change per retrig:");
        ui_draw_text(r, 41, 38, PAL.panel_fg, PAL.panel, "0:0   4:-8   8:?    C:8");
        ui_draw_text(r, 41, 39, PAL.panel_fg, PAL.panel, "1:-1  5:-16  9:1    D:16");
        ui_draw_text(r, 41, 40, PAL.panel_fg, PAL.panel, "2:-2  6:*2/3 A:2    E:*3/2");
        ui_draw_text(r, 41, 41, PAL.panel_fg, PAL.panel, "3:-4  7:*1/2 B:4    F:*2");
        ui_draw_text(r, 40, 43, PAL.panel_dim, PAL.panel, "(dimmed entries are disabled)");
        break;
    case UI_HELP_F2_KEYS1:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 2/3: KEYS 1 (F10 next page)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, ",          Toggle edit mask for current column");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "< >        Change current instrument");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "/ *        Change baseoctave (also F11/F12)");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "+ -        Change pattern (Shift: +/-4; also [/])");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "{ }        Change global speed");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, ".          Clear field respecting edit mask");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "1          Note cut / AdLib note-off (^^.)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "4 / 8      Audition note / row under cursor");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-0..8   Set cursor skip (affects Up/Dn)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "CTRL-1..9  Beat bar spacing (0 off, Ctrl+B prompt)");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-N      Toggle polymode for channel (M)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "CT-HM/END  Move 1 row up/down ignoring skip");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "HOME/END   3-stage: field -> row -> first/last ch");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "BKSP       Step back by skip (and polychannel)");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "INS/DEL    Insert/delete row (Sh: all ch, Ct: pat)");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "ENTER      Pick up defaults from current cell");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "CT-ENT/BKS Store / restore pattern undo snapshot");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "ALT-T/R    Pin stationary channel (max 4) / reset");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "SH-Q..L    Enter default note with ins 1..19");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "SH-Z..M / : Select chord mode / disable chord mode");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "CTRL-D     Clone pattern (QoL)");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "CTRL-Z/Y   Multi-step Undo / Redo (QoL)");
        break;
    case UI_HELP_F2_KEYS2:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; PATTERN 3/3: KEYS 2 (BLOCK COMMANDS)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "ALT-D      Quick 16/32/64 (beat*4) area select");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "ALT-B/E    Mark begin / end of area");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "ALT-L      Mark channel (2x: whole pattern)");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "ALT-U      Unmark area (2x: empty clipboard)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "ALT-C      Copy area to clipboard");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "ALT-P      Paste non-empty fields (full pat: 0,0)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-O      Overwrite verbatim (ch/pat aligned)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-M      Mix clipboard (empty fields, echoes)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-H      Overwrite notes/ins, keep vol/cmd");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-Y      Swap area with area at cursor");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "2*ALT-Z    Erase (Zap) area");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "2*ALT-X    Erase command/infobyte from area");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "ALT-Q/A    Transpose area notes +1 / -1 semitone");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "ALT-V/W    Set area vol to default (W: notes only)");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "ALT-S      Set area instrument to default");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "ALT-I/J    Multiply area vols by 3/2 / 2/3");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "ALT-F/G    Double / halve area length");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "ALT-K      Slide volume linearly across area");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "Global Channel Mute / Solo:");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "ALT-F1..F8   Toggle channel 1..8 mute");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "ALT-F9/F10   Mute / Solo current channel");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "CTRL-SH-M    Unmute all channels");
        break;
    case UI_HELP_F3_F4:
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; INSTRUMENTS & LIBRARY (F3/F4)");
        ui_draw_text(r, 2, 16, PAL.panel_fg, PAL.panel, "(see Infopage help (F5+F10) for global keys)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "TAB        Toggle right subwindow (PCM / OPL2 FM)");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "ENTER      Open F4 library (or edit number field)");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "TYPE/BKSP  Edit Name / Filename inline (Sh+Ent modal)");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "INS        Add empty instrument slot");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "DEL/ALT-D  Clear instrument (Ctrl+Del deletes slot)");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "A / CTRL-A Initialize AdLib melody instrument");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "ALT-O      Save current instrument (with header)");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "ALT-W      Save raw PCM sample (without header)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "ALT-M      Maximize volume (PCM samples only)");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "ALT-A      Sample Flip: Amiga <-> PC signed/unsigned");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "ALT-L      Cut sample to loop end");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "ALT-X      Exchange two instruments (list only)");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "ALT-S      Swap two instruments (remaps patterns)");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "ALT-V      View PCM sample text/ASCII dump");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "+/-        C4Spd mul/div 2 (Sh +/-50); Vol adjust");
        ui_draw_text(r, 2, 33, PAL.panel_fg, PAL.panel, "*  /       C4Spd reset 8363 / tune from note");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "T / SH-T   Audition C-4 / looped (. stops)");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "TM / T col Play QWERTY piano (rotating / ch 0)");
        ui_draw_text(r, 2, 37, PAL.panel_fg, PAL.panel, "F4 Library: Enter load .smp/.s3i/.wav  Alt+G cd");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "            Bksp parent  Lt/Rt target slot  R ref");
        break;
    default: /* UI_HELP_GLOBAL */
        ui_draw_text(r, 2, 15, PAL.panel_fg, PAL.panel, "Quickhelp; GLOBAL KEYS");
        ui_draw_text(r, 2, 17, PAL.panel_fg, PAL.panel, "ESC        Main Menu (File / Play / Misc / Views)");
        ui_draw_text(r, 2, 18, PAL.panel_fg, PAL.panel, "F1..F4     Orders / Patterns / Instruments / Library");
        ui_draw_text(r, 2, 19, PAL.panel_fg, PAL.panel, "F5 / SF5   Info screen & play / Play song");
        ui_draw_text(r, 2, 20, PAL.panel_fg, PAL.panel, "F6 / SF6   Play pattern loop / Play from order");
        ui_draw_text(r, 2, 21, PAL.panel_fg, PAL.panel, "F7 / SF7   Play from mark or cursor / Set mark");
        ui_draw_text(r, 2, 22, PAL.panel_fg, PAL.panel, "F8 / SF8   Stop playback / Reload sounds");
        ui_draw_text(r, 2, 23, PAL.panel_fg, PAL.panel, "F9 / SF9   Status (memory) / Configuration");
        ui_draw_text(r, 2, 24, PAL.panel_fg, PAL.panel, "F10        Context-sensitive Quickhelp");
        ui_draw_text(r, 2, 25, PAL.panel_fg, PAL.panel, "SPACE      Pause / resume (or stop audition)");
        ui_draw_text(r, 2, 26, PAL.panel_fg, PAL.panel, "CTRL-R/N   Load module / New song");
        ui_draw_text(r, 2, 27, PAL.panel_fg, PAL.panel, "CTRL-S/W   Save current / Save As");
        ui_draw_text(r, 2, 28, PAL.panel_fg, PAL.panel, "CTRL-E/P   Export WAV / Approx length (stops play)");
        ui_draw_text(r, 2, 29, PAL.panel_fg, PAL.panel, "CTRL-SH-N  Rename song");
        ui_draw_text(r, 2, 30, PAL.panel_fg, PAL.panel, "ALT-F1..8  Toggle ch 1..8 mute (Alt-F9/F10 cur)");
        ui_draw_text(r, 2, 31, PAL.panel_fg, PAL.panel, "CT-SH-M    Unmute all   CTRL-Z/Y Undo/Redo");
        ui_draw_text(r, 2, 32, PAL.panel_fg, PAL.panel, "CTRL-Q     Quit (confirms if dirty)");
        ui_draw_text(r, 2, 34, PAL.panel_fg, PAL.panel, "Quickhelp; INFO SCREEN (F5)");
        ui_draw_text(r, 2, 35, PAL.panel_fg, PAL.panel, "4/8/6 Up/Dn  Top VU channels   PgUp/Dn Bottom mode");
        ui_draw_text(r, 2, 36, PAL.panel_fg, PAL.panel, "CTRL-T Track 5/8/18  Lt/Rt Ch  +/- Ord  ALT-S St.");
        ui_draw_text(r, 2, 38, PAL.panel_fg, PAL.panel, "Quickhelp; CONFIG SCREEN (SF9)");
        ui_draw_text(r, 2, 39, PAL.panel_fg, PAL.panel, "TAB        Cycle Settings / Colors / Dirs / Chords");
        ui_draw_text(r, 2, 40, PAL.panel_fg, PAL.panel, "D          Restore default 13-color palette");
        ui_draw_text(r, 2, 41, PAL.panel_fg, PAL.panel, "+/-        Change color brightness or chord note");
        ui_draw_text(r, 2, 42, PAL.panel_fg, PAL.panel, "S / R      Save config INI / Restore all defaults");
        break;
    }

    snprintf(footer, sizeof(footer),
             "F10 next/close   PgUp/PgDn/Lt/Rt browse pages (%d/%d)   Esc return",
             ui->help_page + 1, UI_HELP_COUNT);
    ui_draw_text_n(r, 3, 48, 74, PAL.panel_dim, PAL.panel, footer);
}

static void draw_file_dialog(SDL_Renderer *r, const ui_t *ui) {
    ui_draw_bevel_frame(r, 5, 14, 70, 31, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    const char *title = (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M)   ? "Save S3M As"
                      : (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) ? "Export WAV"
                      : (ui->file_dialog.mode == UI_BROWSE_SAMPLES)    ? "Load Sample (.wav/.smp)"
                      : "Load S3M Module";
    ui_draw_text(r, 7, 15, PAL.bevel_hi, PAL.menu_bg, title);

    ui_draw_well(r, 7, 17, 66, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    char line[128];
    snprintf(line, sizeof(line), "Dir: %.60s", ui->file_dialog.dir);
    ui_draw_text_n(r, 7, 17, 66, PAL.well_hi, PAL.well_bg, line);

    ui_draw_well(r, 7, 19, 66, UI_DIALOG_VISIBLE_ROWS, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
    ui_render_browser_entries(r, &ui->file_dialog, 7, 19, UI_DIALOG_VISIBLE_ROWS, 55,
                              PAL.well_bg, PAL.well_fg, PAL.well_hi, PAL.field_fg, PAL.field_bg);

    if (ui->file_dialog.mode == UI_BROWSE_SAVE_S3M) {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/save  N filename  T path  Bksp up  Esc cancel");
    } else if (ui->file_dialog.mode == UI_BROWSE_EXPORT_WAV) {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/export  N filename  T path  Bksp up  Esc cancel");
    } else {
        ui_draw_text(r, 7, 42, PAL.panel_fg, PAL.menu_bg, "Enter open/load  T path prompt  Bksp up  Esc cancel");
    }
    if (ui->file_dialog.status[0]) {
        ui_draw_text_n(r, 7, 43, 66, PAL.bevel_hi, PAL.menu_bg, ui->file_dialog.status);
    }
}

static void draw_menu_button(SDL_Renderer *r, int x, int y, int w, bool sel,
                             const char *label, const char *hotkey) {
    SDL_Color bg = sel ? PAL.menu_sel : PAL.menu_bg;
    SDL_Color fg = sel ? PAL.bevel_hi : PAL.panel_fg;
    SDL_Color hk_fg = sel ? PAL.bevel_hi : PAL.bevel_hi;
    ui_draw_well(r, x, y, w, 2, bg,
                 sel ? PAL.bevel_hi : PAL.bevel_lo,
                 sel ? PAL.bevel_lo : PAL.bevel_hi);
    if (hotkey && hotkey[0]) {
        int hlen = (int)strlen(hotkey);
        if (hlen < w) {
            ui_draw_text_n(r, x + w - hlen, y, hlen, hk_fg, bg, hotkey);
        }
    }
    ui_draw_text_n(r, x + 1, y + 1, w - 1, fg, bg, label);
}

static void draw_menu_overlay(SDL_Renderer *r, const ui_t *ui) {
    static const struct { const char *label; const char *hk; } MAIN_ITEMS[10] = {
        {"File...",                 ""},
        {"Play...",                 ""},
        {"Miscellaneous...",        ""},
        {"Status",                  "F9"},
        {"Settings",                "SF9"},
        {"View Order/Variables",    "F1"},
        {"View Patterns",           "F2"},
        {"View Instruments",        "F3"},
        {"View Instrument library", "F4"},
        {"Help",                    "F10"},
    };
    static const struct { const char *label; const char *hk; } FILE_ITEMS[6] = {
        {"Load...",       "C-R"},
        {"New...",        "C-N"},
        {"Save As...",    "C-W"},
        {"Save Current",  "C-S"},
        {"Export WAV...", "C-E"},
        {"Quit",          "C-Q"},
    };
    static const struct { const char *label; const char *hk; } PLAY_ITEMS[7] = {
        {"Show Infopage",         "F5"},
        {"Play Song",             "SF5"},
        {"Stop Song",             "F8"},
        {"Play Pattern",          "F6"},
        {"Play from Curr. Order", "SF6"},
        {"Play from Mark/Cursor", "F7"},
        {"Set/Clear Mark",        "SF7"},
    };
    static const struct { const char *label; const char *hk; } MISC_ITEMS[4] = {
        {"Reload Sounds",      "SF8"},
        {"Approximate Length", "C-P"},
        {"Song Name...",       "CS-N"},
        {"Toggle Stereo",      "A-S"},
    };

    ui_draw_bevel_frame(r, 14, 13, 30, 34, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text(r, 17, 14, PAL.bevel_hi, PAL.menu_bg, "Scream Tracker 3 Clone");
    for (int i = 0; i < 10; i++) {
        draw_menu_button(r, 16, 16 + i * 3, 26,
                         ui->menu_sub == UI_MENU_SUB_NONE && ui->menu_sel == i,
                         MAIN_ITEMS[i].label, MAIN_ITEMS[i].hk);
    }

    if (ui->menu_sub == UI_MENU_SUB_FILE) {
        ui_draw_bevel_frame(r, 18, 16, 30, 21, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 17, PAL.bevel_hi, PAL.menu_bg, "File");
        for (int i = 0; i < 6; i++) {
            draw_menu_button(r, 20, 19 + i * 3, 26, ui->menu_sub_sel == i,
                             FILE_ITEMS[i].label, FILE_ITEMS[i].hk);
        }
    } else if (ui->menu_sub == UI_MENU_SUB_PLAY) {
        ui_draw_bevel_frame(r, 18, 19, 32, 24, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 20, PAL.bevel_hi, PAL.menu_bg, "Play");
        for (int i = 0; i < 7; i++) {
            draw_menu_button(r, 20, 22 + i * 3, 28, ui->menu_sub_sel == i,
                             PLAY_ITEMS[i].label, PLAY_ITEMS[i].hk);
        }
    } else if (ui->menu_sub == UI_MENU_SUB_MISC) {
        ui_draw_bevel_frame(r, 18, 22, 32, 15, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text(r, 20, 23, PAL.bevel_hi, PAL.menu_bg, "Miscellaneous");
        for (int i = 0; i < 4; i++) {
            draw_menu_button(r, 20, 25 + i * 3, 28, ui->menu_sub_sel == i,
                             MISC_ITEMS[i].label, MISC_ITEMS[i].hk);
        }
    }
}

static void draw_length_modal(SDL_Renderer *r, const ui_t *ui) {
    char line[64];
    ui_draw_bevel_frame(r, 21, 23, 38, 9, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text(r, 23, 24, PAL.panel_fg, PAL.menu_bg, "Approximate song length:");
    snprintf(line, sizeof(line), "%d:%02d minutes.%s",
             ui->length_info.minutes, ui->length_info.seconds,
             ui->length_info.looped ? " (loop)" : "");
    ui_draw_text_n(r, 23, 25, 34, PAL.panel_fg, PAL.menu_bg, line);
    snprintf(line, sizeof(line), "(%d order%s, %d rows)",
             ui->length_info.orders_played,
             ui->length_info.orders_played == 1 ? "" : "s",
             ui->length_info.rows_played);
    ui_draw_text_n(r, 23, 26, 34, PAL.panel_dim, PAL.menu_bg, line);
    ui_draw_well(r, 35, 28, 10, 2, PAL.menu_sel, PAL.bevel_hi, PAL.bevel_lo);
    ui_draw_text(r, 43, 28, PAL.bevel_hi, PAL.menu_sel, "CR");
    ui_draw_text(r, 39, 29, PAL.bevel_hi, PAL.menu_sel, "OK");
}

static void draw_confirm_modal(SDL_Renderer *r, const ui_t *ui) {
    ui_draw_bevel_frame(r, 17, 23, 46, 9, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
    ui_draw_text_n(r, 19, 25, 42, PAL.panel_fg, PAL.menu_bg, ui->confirm_msg);

    bool yes_sel = (ui->confirm_sel == 0);
    ui_draw_well(r, 27, 28, 10, 2,
                 yes_sel ? PAL.menu_sel : PAL.menu_bg,
                 yes_sel ? PAL.bevel_hi : PAL.bevel_lo,
                 yes_sel ? PAL.bevel_lo : PAL.bevel_hi);
    ui_draw_text(r, 36, 28, PAL.bevel_hi, yes_sel ? PAL.menu_sel : PAL.menu_bg, "Y");
    ui_draw_text(r, 30, 29, yes_sel ? PAL.bevel_hi : PAL.panel_fg,
                 yes_sel ? PAL.menu_sel : PAL.menu_bg, "Yes");

    bool no_sel = (ui->confirm_sel != 0);
    ui_draw_well(r, 41, 28, 10, 2,
                 no_sel ? PAL.menu_sel : PAL.menu_bg,
                 no_sel ? PAL.bevel_hi : PAL.bevel_lo,
                 no_sel ? PAL.bevel_lo : PAL.bevel_hi);
    ui_draw_text(r, 50, 28, PAL.bevel_hi, no_sel ? PAL.menu_sel : PAL.menu_bg, "N");
    ui_draw_text(r, 45, 29, no_sel ? PAL.bevel_hi : PAL.panel_fg,
                 no_sel ? PAL.menu_sel : PAL.menu_bg, "No");
}

void ui_render_footer_and_overlays(SDL_Renderer *r, const ui_t *ui) {
    if (ui->input_active && ui->input_kind >= 6) {
        ui_draw_bevel_frame(r, 10, 27, 60, 8, PAL.menu_bg, PAL.bevel_hi, PAL.bevel_lo, false, 2);
        ui_draw_text_n(r, 12, 28, 56, PAL.panel_fg, PAL.menu_bg, ui->input_prompt);
        ui_draw_well(r, 12, 30, 56, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        char p[300];
        snprintf(p, sizeof(p), "%s_", ui->input_buf);
        size_t plen = strlen(p);
        const char *vis = (plen > 56u) ? (p + plen - 56u) : p;
        ui_draw_text_n(r, 12, 30, 56, PAL.well_white, PAL.well_bg, vis);
        ui_draw_well(r, 23, 32, 13, 1, PAL.menu_bg, PAL.bevel_lo, PAL.bevel_hi);
        ui_draw_text_n(r, 24, 32, 11, PAL.panel_fg, PAL.menu_bg, "[ OK (CR) ]");
        ui_draw_well(r, 42, 32, 14, 1, PAL.menu_bg, PAL.bevel_lo, PAL.bevel_hi);
        ui_draw_text_n(r, 43, 32, 12, PAL.panel_fg, PAL.menu_bg, "Cancel (ESC)");
    } else if (ui->input_active) {
        char p[400];
        snprintf(p, sizeof(p), "%s: %s_", ui->input_prompt, ui->input_buf);
        ui_draw_well(r, 2, 47, 76, 1, PAL.well_bg, PAL.bevel_hi, PAL.bevel_lo);
        ui_draw_text_n(r, 2, 47, 76, PAL.well_white, PAL.well_bg, p);
    }

    if (ui->file_dialog.open) {
        draw_file_dialog(r, ui);
    } else if (ui->menu_open) {
        draw_menu_overlay(r, ui);
    }
    if (ui->length_modal_open) {
        draw_length_modal(r, ui);
    }
    if (ui->confirm_kind != UI_CONFIRM_NONE) {
        draw_confirm_modal(r, ui);
    }
}
