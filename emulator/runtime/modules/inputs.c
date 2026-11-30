/*
 * Flipverse - emulator/runtime/modules/inputs.c
 *
 * TextInput (the on-screen keyboard, same layout as the firmware: letters, digits,
 * backspace and save; a long Ok types a capital) and ByteInput (hexadecimal bytes).
 *
 * SPDX-FileCopyrightText: 2026 dafreshtouch
 * SPDX-License-Identifier: MIT
 */

#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include <gui/elements.h>
#include <gui/modules/byte_input.h>
#include <gui/modules/text_input.h>

#include "../runtime.h"

#define ENTER_KEY     '\r'
#define BACKSPACE_KEY '\b'

typedef struct {
    char text;
    uint8_t x;
    uint8_t y;
} Key;

static const Key row_1[] = {
    {'q', 1, 8}, {'w', 10, 8}, {'e', 19, 8}, {'r', 28, 8}, {'t', 37, 8}, {'y', 46, 8}, {'u', 55, 8},
    {'i', 64, 8}, {'o', 73, 8}, {'p', 82, 8}, {'0', 91, 8}, {'1', 100, 8}, {'2', 110, 8}, {'3', 120, 8},
};
static const Key row_2[] = {
    {'a', 1, 20}, {'s', 10, 20}, {'d', 19, 20}, {'f', 28, 20}, {'g', 37, 20}, {'h', 46, 20}, {'j', 55, 20},
    {'k', 64, 20}, {'l', 73, 20}, {BACKSPACE_KEY, 82, 12}, {'4', 100, 20}, {'5', 110, 20}, {'6', 120, 20},
};
static const Key row_3[] = {
    {'z', 1, 32}, {'x', 10, 32}, {'c', 19, 32}, {'v', 28, 32}, {'b', 37, 32}, {'n', 46, 32}, {'m', 55, 32},
    {'_', 64, 32}, {ENTER_KEY, 74, 23}, {'7', 100, 32}, {'8', 110, 32}, {'9', 120, 32},
};
static const Key* const rows[] = {row_1, row_2, row_3};
static const uint8_t row_sizes[] = {COUNT_OF(row_1), COUNT_OF(row_2), COUNT_OF(row_3)};
#define KEYBOARD_X 1
#define KEYBOARD_Y 29

typedef struct {
    char* text_buffer;
    size_t text_buffer_size;
    size_t minimum_length;
    const char* header;
    bool clear_default_text;
    uint8_t row;
    uint8_t column;
    TextInputCallback callback;
    void* callback_context;
    TextInputValidatorCallback validator;
    void* validator_context;
    FuriString* error;
    uint32_t error_until;
} TextInputModel;

struct TextInput {
    View* view;
};

static void draw_backspace(Canvas* canvas, int32_t x, int32_t y, bool selected) {
    if(selected) canvas_draw_rbox(canvas, x, y, 16, 9, 1);
    else canvas_draw_rframe(canvas, x, y, 16, 9, 1);
    canvas_set_color(canvas, selected ? ColorWhite : ColorBlack);
    canvas_draw_line(canvas, x + 3, y + 4, x + 12, y + 4);
    canvas_draw_line(canvas, x + 3, y + 4, x + 6, y + 1);
    canvas_draw_line(canvas, x + 3, y + 4, x + 6, y + 7);
    canvas_set_color(canvas, ColorBlack);
}

static void draw_save(Canvas* canvas, int32_t x, int32_t y, bool selected) {
    if(selected) canvas_draw_rbox(canvas, x, y, 24, 11, 1);
    else canvas_draw_rframe(canvas, x, y, 24, 11, 1);
    canvas_set_color(canvas, selected ? ColorWhite : ColorBlack);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str_aligned(canvas, x + 12, y + 9, AlignCenter, AlignBottom, "save");
    canvas_set_color(canvas, ColorBlack);
    canvas_set_font(canvas, FontKeyboard);
}

static void text_input_draw(Canvas* canvas, void* _model) {
    TextInputModel* model = _model;
    size_t len = model->text_buffer ? strlen(model->text_buffer) : 0;
    canvas_clear(canvas);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_str(canvas, 2, 8, model->header ? model->header : "");
    elements_slightly_rounded_frame(canvas, 1, 12, 126, 15);

    // Champ de texte : la fin si le texte deborde
    const char* text = model->text_buffer ? model->text_buffer : "";
    while(*text && canvas_string_width(canvas, text) > 118) text++;
    if(model->clear_default_text && len) {
        int32_t w = canvas_string_width(canvas, text);
        elements_slightly_rounded_box(canvas, 3, 14, w + 2, 10);
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_str(canvas, 4, 22, text);
        canvas_set_color(canvas, ColorBlack);
    } else {
        canvas_draw_str(canvas, 4, 22, text);
        int32_t cursor = 4 + canvas_string_width(canvas, text) + 1;
        canvas_draw_line(canvas, cursor, 15, cursor, 23);
    }

    canvas_set_font(canvas, FontKeyboard);
    for(uint8_t r = 0; r < 3; r++) {
        for(uint8_t c = 0; c < row_sizes[r]; c++) {
            const Key* key = &rows[r][c];
            bool selected = model->row == r && model->column == c;
            int32_t x = KEYBOARD_X + key->x, y = KEYBOARD_Y + key->y;
            if(key->text == ENTER_KEY) {
                draw_save(canvas, x, y, selected); // y = coin haut gauche, comme le firmware
            } else if(key->text == BACKSPACE_KEY) {
                draw_backspace(canvas, x, y, selected);
            } else {
                if(selected) {
                    canvas_draw_box(canvas, x - 1, y - 8, 7, 10);
                    canvas_set_color(canvas, ColorWhite);
                }
                char ch = key->text;
                if((model->clear_default_text || len == 0) && islower((unsigned char)ch)) ch = (char)toupper((unsigned char)ch);
                canvas_draw_glyph(canvas, x, y, (uint16_t)ch);
                canvas_set_color(canvas, ColorBlack);
            }
        }
    }
    canvas_set_font(canvas, FontSecondary);
    if(model->error_until && (int32_t)(model->error_until - furi_get_tick()) > 0) {
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_box(canvas, 8, 10, 112, 44);
        canvas_set_color(canvas, ColorBlack);
        canvas_draw_rframe(canvas, 8, 10, 112, 44, 3);
        elements_multiline_text_aligned(canvas, 64, 32, AlignCenter, AlignCenter, furi_string_get_cstr(model->error));
    }
}

static void keyboard_move_row(TextInputModel* model, int delta) {
    uint8_t old_size = row_sizes[model->row];
    model->row = (uint8_t)((model->row + 3 + delta) % 3);
    uint8_t size = row_sizes[model->row];
    // Garde la position horizontale approximative
    model->column = (uint8_t)(model->column * size / old_size);
    if(model->column >= size) model->column = size - 1;
}

static bool text_input_input(InputEvent* event, void* context) {
    TextInput* input = context;
    bool consumed = false;
    bool done = false;
    TextInputCallback callback = NULL;
    void* callback_context = NULL;
    if(event->type != InputTypeShort && event->type != InputTypeLong && event->type != InputTypeRepeat) return false;
    with_view_model(input->view, TextInputModel * model, {
        if(model->error_until && (int32_t)(model->error_until - furi_get_tick()) > 0) {
            model->error_until = 0; // une touche ferme le message
            consumed = event->key != InputKeyBack;
        } else if(event->key == InputKeyUp) {
            keyboard_move_row(model, -1);
            consumed = true;
        } else if(event->key == InputKeyDown) {
            keyboard_move_row(model, 1);
            consumed = true;
        } else if(event->key == InputKeyLeft) {
            model->column = model->column ? model->column - 1 : row_sizes[model->row] - 1;
            consumed = true;
        } else if(event->key == InputKeyRight) {
            model->column = (uint8_t)((model->column + 1) % row_sizes[model->row]);
            consumed = true;
        } else if(event->key == InputKeyOk && event->type != InputTypeRepeat && model->text_buffer) {
            consumed = true;
            char key = rows[model->row][model->column].text;
            size_t len = strlen(model->text_buffer);
            if(key == ENTER_KEY) {
                bool ok = len >= model->minimum_length;
                if(ok && model->validator) {
                    furi_string_reset(model->error);
                    ok = model->validator(model->text_buffer, model->error, model->validator_context);
                } else if(!ok) {
                    furi_string_printf(model->error, "Enter at least %u\ncharacters", (unsigned)model->minimum_length);
                }
                if(ok) {
                    done = true;
                    callback = model->callback;
                    callback_context = model->callback_context;
                } else {
                    model->error_until = furi_get_tick() + 4000;
                }
            } else if(key == BACKSPACE_KEY) {
                if(model->clear_default_text) model->text_buffer[0] = '\0';
                else if(len) model->text_buffer[len - 1] = '\0';
                model->clear_default_text = false;
            } else {
                if(model->clear_default_text) {
                    model->text_buffer[0] = '\0';
                    len = 0;
                    model->clear_default_text = false;
                }
                bool upper = (event->type == InputTypeLong) != (len == 0);
                if(upper && islower((unsigned char)key)) key = (char)toupper((unsigned char)key);
                if(len + 1 < model->text_buffer_size) {
                    model->text_buffer[len] = key;
                    model->text_buffer[len + 1] = '\0';
                }
            }
        } else if(event->key == InputKeyBack && event->type == InputTypeLong && model->text_buffer) {
            model->text_buffer[0] = '\0'; // Retour long : efface tout
            consumed = true;
        }
    }, true);
    if(done && callback) callback(callback_context);
    return consumed;
}

TextInput* text_input_alloc(void) {
    TextInput* input = calloc(1, sizeof(TextInput));
    input->view = view_alloc();
    view_set_context(input->view, input);
    view_allocate_model(input->view, ViewModelTypeLocking, sizeof(TextInputModel));
    view_set_draw_callback(input->view, text_input_draw);
    view_set_input_callback(input->view, text_input_input);
    with_view_model(input->view, TextInputModel * model, { model->error = furi_string_alloc(); }, false);
    text_input_reset(input);
    return input;
}

void text_input_free(TextInput* input) {
    with_view_model(input->view, TextInputModel * model, { furi_string_free(model->error); }, false);
    view_free(input->view);
    free(input);
}

void text_input_reset(TextInput* input) {
    with_view_model(input->view, TextInputModel * model, {
        model->text_buffer = NULL;
        model->text_buffer_size = 0;
        model->minimum_length = 1;
        model->header = "";
        model->clear_default_text = false;
        model->row = 0;
        model->column = 0;
        model->callback = NULL;
        model->callback_context = NULL;
        model->validator = NULL;
        model->validator_context = NULL;
        model->error_until = 0;
    }, true);
}

View* text_input_get_view(TextInput* input) {
    return input->view;
}

void text_input_set_result_callback(TextInput* input, TextInputCallback callback, void* callback_context, char* text_buffer, size_t text_buffer_size, bool clear_default_text) {
    with_view_model(input->view, TextInputModel * model, {
        model->callback = callback;
        model->callback_context = callback_context;
        model->text_buffer = text_buffer;
        model->text_buffer_size = text_buffer_size;
        model->clear_default_text = clear_default_text;
        if(text_buffer && text_buffer[0] != '\0') {
            // Curseur sur la touche save, comme le firmware
            model->row = 2;
            model->column = 8;
        }
    }, true);
}

void text_input_set_validator(TextInput* input, TextInputValidatorCallback callback, void* callback_context) {
    with_view_model(input->view, TextInputModel * model, {
        model->validator = callback;
        model->validator_context = callback_context;
    }, true);
}

TextInputValidatorCallback text_input_get_validator_callback(TextInput* input) {
    TextInputValidatorCallback callback = NULL;
    with_view_model(input->view, TextInputModel * model, { callback = model->validator; }, false);
    return callback;
}

void* text_input_get_validator_callback_context(TextInput* input) {
    void* context = NULL;
    with_view_model(input->view, TextInputModel * model, { context = model->validator_context; }, false);
    return context;
}

void text_input_set_header_text(TextInput* input, const char* text) {
    with_view_model(input->view, TextInputModel * model, { model->header = text; }, true);
}

void text_input_set_minimum_length(TextInput* input, size_t minimum_length) {
    with_view_model(input->view, TextInputModel * model, { model->minimum_length = minimum_length; }, true);
}

/* ---------- ByteInput (simplified: Left/Right pick a digit, Up/Down change it, Ok saves) ---------- */

typedef struct {
    const char* header;
    uint8_t* bytes;
    uint8_t count;
    uint8_t digit; // position du chiffre hexa
    ByteInputCallback input_callback;
    ByteChangedCallback changed_callback;
    void* context;
} ByteInputModel;

struct ByteInput {
    View* view;
};

static void byte_input_draw(Canvas* canvas, void* _model) {
    ByteInputModel* model = _model;
    canvas_clear(canvas);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 9, model->header ? model->header : "");
    canvas_set_font(canvas, FontKeyboard);
    const uint8_t per_screen = 7;
    uint8_t first = (uint8_t)((model->digit / 2) / per_screen * per_screen);
    for(uint8_t i = 0; i < per_screen && first + i < model->count; i++) {
        uint8_t b = model->bytes[first + i];
        int32_t x = 4 + i * 18;
        for(uint8_t n = 0; n < 2; n++) {
            uint8_t value = n == 0 ? b >> 4 : b & 0x0F;
            char ch = (char)(value < 10 ? '0' + value : 'A' + value - 10);
            bool selected = model->digit == (first + i) * 2 + n;
            if(selected) {
                canvas_draw_box(canvas, x + n * 7 - 1, 22, 7, 11);
                canvas_set_color(canvas, ColorWhite);
            }
            canvas_draw_glyph(canvas, x + n * 7, 31, (uint16_t)ch);
            canvas_set_color(canvas, ColorBlack);
        }
    }
    canvas_set_font(canvas, FontSecondary);
    elements_button_center(canvas, "Save");
    canvas_draw_str(canvas, 2, 46, "Up/Down: change digit");
}

static bool byte_input_input(InputEvent* event, void* context) {
    ByteInput* input = context;
    bool consumed = false, save = false, changed = false;
    ByteInputCallback callback = NULL;
    ByteChangedCallback changed_callback = NULL;
    void* callback_context = NULL;
    if(event->type != InputTypeShort && event->type != InputTypeRepeat) return false;
    with_view_model(input->view, ByteInputModel * model, {
        if(!model->bytes || !model->count) {
        } else if(event->key == InputKeyLeft) {
            model->digit = model->digit ? model->digit - 1 : (uint8_t)(model->count * 2 - 1);
            consumed = true;
        } else if(event->key == InputKeyRight) {
            model->digit = (uint8_t)((model->digit + 1) % (model->count * 2));
            consumed = true;
        } else if(event->key == InputKeyUp || event->key == InputKeyDown) {
            uint8_t* b = &model->bytes[model->digit / 2];
            uint8_t shift = model->digit % 2 ? 0 : 4;
            uint8_t value = (*b >> shift) & 0x0F;
            value = (uint8_t)((value + (event->key == InputKeyUp ? 1 : 15)) & 0x0F);
            *b = (uint8_t)((*b & ~(0x0F << shift)) | (value << shift));
            changed = true;
            consumed = true;
        } else if(event->key == InputKeyOk && event->type == InputTypeShort) {
            save = true;
            consumed = true;
        }
        callback = model->input_callback;
        changed_callback = model->changed_callback;
        callback_context = model->context;
    }, true);
    if(changed && changed_callback) changed_callback(callback_context);
    if(save && callback) callback(callback_context);
    return consumed;
}

ByteInput* byte_input_alloc(void) {
    ByteInput* input = calloc(1, sizeof(ByteInput));
    input->view = view_alloc();
    view_set_context(input->view, input);
    view_allocate_model(input->view, ViewModelTypeLocking, sizeof(ByteInputModel));
    view_set_draw_callback(input->view, byte_input_draw);
    view_set_input_callback(input->view, byte_input_input);
    return input;
}

void byte_input_free(ByteInput* input) {
    view_free(input->view);
    free(input);
}

View* byte_input_get_view(ByteInput* input) {
    return input->view;
}

void byte_input_set_result_callback(ByteInput* input, ByteInputCallback input_callback, ByteChangedCallback changed_callback, void* callback_context, uint8_t* bytes, uint8_t bytes_count) {
    emu_stub("byte_input (simplified keyboard in the emulator)");
    with_view_model(input->view, ByteInputModel * model, {
        model->input_callback = input_callback;
        model->changed_callback = changed_callback;
        model->context = callback_context;
        model->bytes = bytes;
        model->count = bytes_count;
        model->digit = 0;
    }, true);
}

void byte_input_set_header_text(ByteInput* input, const char* text) {
    with_view_model(input->view, ByteInputModel * model, { model->header = text; }, true);
}
