#ifndef ST3_UI_INPUT_INTERNAL_H
#define ST3_UI_INPUT_INTERNAL_H

#include "app/ui_input.h"

/* Shared helpers implemented in src/app/ui_input.c */
void ui_input_copy_str(char *dst, size_t cap, const char *src);
void ui_input_join_dir_file(const char *dir, const char *base, char *out, size_t cap);
void ui_input_default_ins_filename(const st3_doc_t *doc, int ins, bool with_header,
                                   uint8_t type, char *out, size_t cap);
void ui_input_default_wav_filename(const st3_doc_t *doc, char *out, size_t cap);
bool ui_input_file_exists(const char *path);

void ui_input_prompt_open(ui_t *ui, int kind, int ins, const char *prompt, const char *initial);
void ui_input_prompt_close(ui_t *ui);
void ui_input_sync_text_mode(const st3_doc_t *doc, ui_t *ui);
void ui_input_inline_backspace(st3_doc_t *doc, ui_t *ui);
void ui_input_open_confirm(ui_t *ui, int kind, const char *msg, const char *path);
void ui_input_open_file_dialog(ui_t *ui, int mode, const char *start_dir);
const char *ui_input_load_dialog_start_dir(const ui_t *ui, const st3_doc_t *doc);
void ui_input_ensure_lib_browser(ui_t *ui, const st3_doc_t *doc);
void ui_input_open_context_help(ui_t *ui);
void ui_input_open_approx_length(st3_doc_t *doc, ui_t *ui);

void ui_input_new_empty_song(st3_doc_t *doc, ui_t *ui,
                             char *module_path_buf, size_t module_path_cap,
                             const char **module_path);
void ui_input_reload_engine_preserve(st3_doc_t *doc, bool preserve_pos);
void ui_input_reload_engine(st3_doc_t *doc);
void ui_input_save_and_reload(st3_doc_t *doc, const char *path);
void ui_input_sync_pattern(st3_doc_t *doc, int pat);
void ui_input_sync_orders(st3_doc_t *doc);
void ui_input_sync_globals(st3_doc_t *doc);
void ui_input_sync_header_opts(st3_doc_t *doc);
void ui_input_sync_channels(st3_doc_t *doc);
void ui_input_sync_instrument(st3_doc_t *doc, int ins1);
void ui_input_reinit_audio_and_reload(st3_doc_t *doc, ui_t *ui);
void ui_input_export_wav_path(st3_doc_t *doc, ui_t *ui, const char *path);
void ui_input_load_module_path(const char *val, st3_doc_t *doc, ui_t *ui,
                               char *module_path_buf, size_t module_path_cap,
                               const char **module_path);

void ui_input_request_quit(const st3_doc_t *doc, ui_t *ui, bool *running);
void ui_input_request_new(st3_doc_t *doc, ui_t *ui,
                          char *module_path_buf, size_t module_path_cap,
                          const char **module_path);
void ui_input_request_load(const st3_doc_t *doc, ui_t *ui);
void ui_input_request_save_as(st3_doc_t *doc, ui_t *ui, const char *path,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path);
void ui_input_request_export_wav(st3_doc_t *doc, ui_t *ui, const char *path);

/* Modals, dialogs, and Esc menu (src/app/ui_input_modals.c) */
void ui_input_handle_text(const SDL_Event *e, st3_doc_t *doc, ui_t *ui);
void ui_input_handle_confirm_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                 char *module_path_buf, size_t module_path_cap,
                                 const char **module_path, bool *running);
void ui_input_handle_prompt_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                char *module_path_buf, size_t module_path_cap,
                                const char **module_path);
void ui_input_handle_file_dialog_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                                     char *module_path_buf, size_t module_path_cap,
                                     const char **module_path);
void ui_input_handle_menu_key(SDL_Keycode k, st3_doc_t *doc, ui_t *ui,
                              char *module_path_buf, size_t module_path_cap,
                              const char **module_path, bool *running);

/* Pattern editor F2 (src/app/ui_input_pattern.c) */
void ui_input_handle_pattern_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                 int nib, st3_doc_t *doc, ui_t *ui);

/* Orders F1 (src/app/ui_input_orders.c) and Instruments F3 / Library F4 (src/app/ui_input_instruments.c) */
void ui_input_handle_orders_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                int nib, st3_doc_t *doc, ui_t *ui);
void ui_input_handle_instruments_text_view_key(SDL_Keycode k, bool ctrl, bool alt,
                                               st3_doc_t *doc, ui_t *ui);
void ui_input_handle_instruments_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                     int nib, st3_doc_t *doc, ui_t *ui);
void ui_input_handle_library_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                 st3_doc_t *doc, ui_t *ui);

/* Info F5, Status F9, Setup Shift+F9, Help F10 (src/app/ui_input_views.c) */
void ui_input_handle_info_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                              st3_doc_t *doc, ui_t *ui);
void ui_input_handle_setup_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                               st3_doc_t *doc, ui_t *ui);
void ui_input_handle_status_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                                st3_doc_t *doc, ui_t *ui);
void ui_input_handle_help_key(SDL_Keycode k, bool ctrl, bool alt, bool shift,
                              st3_doc_t *doc, ui_t *ui);

#endif
