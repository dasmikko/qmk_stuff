#include QMK_KEYBOARD_H
#include "keymap_danish.h"
#include "sendstring_danish.h"
#include "stdio.h"
#include <string.h>
#include "os_detection.h"


#ifdef BONGOCAT_ENABLE
    #include <bongo.h>
#endif

enum layers {
    _QWERTY = 0,
    _GAMING,
    _ALT,
    _NAV,
    _SYM,
    _FUNCTION,
    _ADJUST,
    _SYM_ALT
};


// Aliases for readability
#define QWERTY   DF(_QWERTY)
#define GAMING   DF(_GAMING)

#define SYM      MO(_SYM)
#define SYM_ALT  MO(_SYM_ALT)
#define NAV      MO(_NAV)
#define FKEYS    MO(_FUNCTION)
#define ADJUST   MO(_ADJUST)
#define TGAMING  TT(_GAMING)
#define TFKEYS   TT(_FUNCTION)

#define CTL_ESC  MT(MOD_LCTL, KC_ESC)
#define CTL_QUOT MT(MOD_RCTL, KC_QUOTE)
#define CTL_MINS MT(MOD_RCTL, KC_MINUS)
#define ALT_ENT  MT(MOD_LALT, KC_ENT)

#define HOME_NUHS RCTL_T(KC_NUHS)


// Note: LAlt/Enter (ALT_ENT) is not the same thing as the keyboard shortcut Alt+Enter.
// The notation `mod/tap` denotes a key that activates the modifier `mod` when held down, and
// produces the key `tap` when tapped (i.e. pressed and released).


enum custom_keycodes {
    SS_ARROW_FUNC = SAFE_RANGE,
};

enum combo_events {
  COMBO_NUMPAD,
  COMBO_MOUSE,
  COMBO_LENGTH
};
uint16_t COMBO_LEN = COMBO_LENGTH; // remove the COMBO_COUNT define and use this instead!

const uint16_t PROGMEM numpad_combo[] = {KC_LGUI, KC_LALT, COMBO_END};
const uint16_t PROGMEM mouse_combo[] = {KC_LALT, MO(_SYM_ALT), COMBO_END};

combo_t key_combos[] = {
  [COMBO_NUMPAD] = COMBO(numpad_combo, MO(_ALT)),
  [COMBO_MOUSE] = COMBO(mouse_combo, MO(_FUNCTION)),
};

// Tap dance stuff
typedef struct {
    uint16_t tap;
    uint16_t hold;
    uint16_t held;
} tap_dance_tap_hold_t;



void tap_dance_tap_hold_finished(tap_dance_state_t *state, void *user_data) {
    tap_dance_tap_hold_t *tap_hold = (tap_dance_tap_hold_t *)user_data;

    if (state->pressed) {
        if (state->count == 1
#ifndef PERMISSIVE_HOLD
            && !state->interrupted
#endif
        ) {
            register_code16(tap_hold->hold);
            tap_hold->held = tap_hold->hold;
        } else {
            register_code16(tap_hold->tap);
            tap_hold->held = tap_hold->tap;
        }
    }
}

void tap_dance_tap_hold_reset(tap_dance_state_t *state, void *user_data) {
    tap_dance_tap_hold_t *tap_hold = (tap_dance_tap_hold_t *)user_data;

    if (tap_hold->held) {
        unregister_code16(tap_hold->held);
        tap_hold->held = 0;
    }
}

#define ACTION_TAP_DANCE_TAP_HOLD(tap, hold) \
    { .fn = {NULL, tap_dance_tap_hold_finished, tap_dance_tap_hold_reset}, .user_data = (void *)&((tap_dance_tap_hold_t){tap, hold, 0}), }


// Tap Dance declarations
enum {
    TD_PAREN,
    TD_BRACKET,
    TD_SQPAREN,
    TD_SLASH,
    TD_TAB_ESCAPE,
    TD_BSPC_DW,
};

// Tap Dance definitions
tap_dance_action_t tap_dance_actions[] = {
    [TD_PAREN]       = ACTION_TAP_DANCE_DOUBLE(LSFT(KC_8), LSFT(KC_9)),
    [TD_SQPAREN]     = ACTION_TAP_DANCE_DOUBLE(RALT(KC_8), RALT(KC_9)),
    [TD_BRACKET]     = ACTION_TAP_DANCE_DOUBLE(RALT(KC_7), RALT(KC_0)),
    [TD_SLASH]       = ACTION_TAP_DANCE_DOUBLE(LSFT(KC_7), RALT(KC_NUBS)),
    [TD_BSPC_DW]     = ACTION_TAP_DANCE_TAP_HOLD(KC_BSPC, LCTL(KC_BSPC)),
    [TD_TAB_ESCAPE]  = ACTION_TAP_DANCE_TAP_HOLD(KC_TAB, KC_ESC),
};

#ifdef CONSOLE_ENABLE
// Chatter logger: prints any key whose press follows its own release faster
// than a human can re-press (or a hold shorter than a real tap). Watch with
// `qmk console`. Rows 0-3 are the left half, 4-7 the right half.
#    ifndef CHATTER_LOG_MS
#        define CHATTER_LOG_MS 25
#    endif
static void chatter_log(keyrecord_t *record) {
    static uint16_t last_event[MATRIX_ROWS][MATRIX_COLS];
    static bool     seen[MATRIX_ROWS][MATRIX_COLS];

    if (!IS_KEYEVENT(record->event)) return;
    uint8_t r = record->event.key.row, c = record->event.key.col;
    if (r >= MATRIX_ROWS || c >= MATRIX_COLS) return;

    uint16_t dt = TIMER_DIFF_16(record->event.time, last_event[r][c]);
    if (seen[r][c] && dt < CHATTER_LOG_MS) {
        uprintf("CHATTER r%u c%u %s after %ums\n", r, c, record->event.pressed ? "re-press" : "short-hold", dt);
    }
    last_event[r][c] = record->event.time;
    seen[r][c]       = true;
}
#endif

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    tap_dance_action_t *action;
    tap_dance_state_t  *state;

#ifdef CONSOLE_ENABLE
    chatter_log(record);
#endif

    switch (keycode) {
        case TD(TD_TAB_ESCAPE):
        case TD(TD_BSPC_DW):
        // list all tap dance keycodes with tap-hold configurations
            action = &tap_dance_actions[TD_INDEX(keycode)];
            state  = tap_dance_get_state(TD_INDEX(keycode));
            if (!record->event.pressed && state != NULL && state->count && !state->finished) {
                tap_dance_tap_hold_t *tap_hold = (tap_dance_tap_hold_t *)action->user_data;
                tap_code16(tap_hold->tap);
            }
    }
    return true;
}


// clang-format off
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
/*
 * Base Layer: QWERTY
 *
 * ,-----------------------------------------------.                                    ,-------------------------------------------.
 * |  Tab    |   Q  |   W  |   E  |   R  |   T     |                                    |   Y  |   U  |   I  |   O  |   P  |  Bksp  |
 * |---------+------+------+------+------+---------|                                    |------+------+------+------+------+--------|
 * |  Shift  |   A  |   S  |   D  |   F  |   G     |                                    |   H  |   J  |   K  |   L  | ;  : |  Enter |
 * |---------+------+------+------+------+---------+---------------.      ,-------------+------+------+------+------+------+--------|
 * |  Ctrl   |   Z  |   X  |   C  |   V  |   B     | Left  | Right |      | AltGr|  Up  |   N  |   M  | , ;  | . :  | - _  |  RCTRL |
 * `-----------------------+------+------+---------+-------+-------|      |------+------+------+------+------+----------------------'
 *                         | LGUI | LAlt | Sym_Alt | Space | Nav   |      | Sym  | Down |  ESC | RGUI | Menu |
 *                         `---------------------------------------'      `----------------------------------'
 */
	[_QWERTY] = LAYOUT(
        KC_TAB   ,  KC_Q  ,  KC_W  ,  KC_E     ,  KC_R     ,  KC_T          ,                                                                                KC_Y     ,  KC_U   ,  KC_I     ,  KC_O    ,  KC_P       ,  KC_BSPC, 
        KC_LSFT  ,  KC_A  ,  KC_S  ,  KC_D     ,  KC_F     ,  KC_G          ,                                                                                KC_H     ,  KC_J   ,  KC_K     ,  KC_L    ,  HOME_NUHS  ,  MT(MOD_RSFT, KC_ENT), 
        KC_LCTL  ,  KC_Z  ,  KC_X  ,  KC_C     ,  KC_V     ,  KC_B          ,  KC_RALT   ,  TFKEYS  ,                                 TGAMING  ,  KC_ESC  ,  KC_N     ,  KC_M   ,  KC_COMM  ,  KC_DOT  ,  KC_SLSH    ,  KC_RCTL, 
                                      KC_LGUI  ,  KC_LALT  ,  MO(_SYM_ALT)  ,  KC_SPC    ,  NAV     ,                                 SYM      ,  KC_LEFT ,  KC_DOWN  ,  KC_UP  ,  KC_RGHT
    ),
/*
 * Layer: Gaming
 *
 * ,-----------------------------------------------.                                    ,-------------------------------------------.
 * |   Tab   |   1  |   2  |   3  |   4  |   5     |                                    |   6  |   7  |   8  |   9  |   0  |  Bksp  |
 * |---------+------+------+------+------+---------|                                    |------+------+------+------+------+--------|
 * |  Shift  |   A  |   S  |   D  |   F  |   G     |                                    |   H  |   J  |   K  |   L  | ;  : |  Enter |
 * |---------+------+------+------+------+---------+---------------.      ,-------------+------+------+------+------+------+--------|
 * |  Ctrl   |   Z  |   X  |   C  |   V  |   B     | Left  | Right |      | AltGr|  Up  |   N  |   M  | , ;  | . :  | - _  |  RCTRL |
 * `-----------------------+------+------+---------+-------+-------|      |------+------+------+------+------+----------------------'
 *                         | LGUI | LAlt | Sym_Alt | Space | Nav   |      | Sym  | Down |  ESC | RGUI | Menu |
 *                         `---------------------------------------'      `----------------------------------'
 */
    [_GAMING] = LAYOUT(
        KC_TAB   ,  KC_Q  ,  KC_W  ,  KC_E     ,  KC_R     ,  KC_T          ,                                                                     KC_Y     ,  KC_U   ,  KC_I     ,  KC_O    ,  KC_P       ,  KC_BSPC,
        KC_LSFT  ,  KC_A  ,  KC_S  ,  KC_D     ,  KC_F     ,  KC_G          ,                                                                     KC_H     ,  KC_J   ,  KC_K     ,  KC_L    ,  HOME_NUHS  ,  MT(MOD_RSFT, KC_ENT), 
        KC_LCTL  ,  KC_Z  ,  KC_X  ,  KC_C     ,  KC_V     ,  KC_B          ,  KC_RALT   ,  TFKEYS  ,                      TGAMING  ,  KC_ESC  ,  KC_N     ,  KC_M   ,  KC_COMM  ,  KC_DOT  ,  KC_SLSH    ,  KC_RCTL,
                                      KC_LGUI  ,  KC_LALT  ,  MO(_SYM_ALT)  ,  KC_SPC    ,  SYM     ,                      SYM      ,  KC_LEFT ,  KC_DOWN  ,  KC_UP  ,  KC_RGHT
    ),

/*
 * Layer: ALT Layer
 *
 * ,-------------------------------------------------.                                             ,----------------------------------------------------.
 * |  TAB  |  F9  |  F10  |  F11   |  F12   |  TRNS  |                                             |  NUM7  |  NUM8  |  NUM9  |  /    |   *    |  Bksp  |
 * |-------+------+-------+--------+--------+--------|                                             |--------+--------+--------+-------+--------+--------|
 * |  TRNS |  F5  |  F6   |  F7    |  F8    |  TRNS  |                                             |  NUM4  |  NUM5  |  NUM6  |   +   |  .     |  Enter |
 * |-------+------+-------+--------+--------+--------+---------------.         ,-------------------+--------+--------+--------+-------+--------+--------|
 * |  TRNS |  F1  |  F2   |  F3    |  F4    |  F     |  G      |  H  |         |  LSFT   |  TRNS   |  NUM1  |  NUM2  |  NUM3  | Enter |  TRNS  |  RCTL  |
 * `----------------------+--------+--------+--------+---------+-----|         |---------+---------+--------+--------+--------+-------------------------'
 *                        |  TRNS  |  TRNS  |  C     |  Space  |  V  |         |  LCTL   |  TRNS   |  NUM0  |  ,     |    .   |
 *                        `------------------------------------------'         `----------------------------------------------'
 */
    [_ALT] = LAYOUT(
        LALT(KC_TAB)  ,  KC_F9  ,  KC_F10  ,  KC_F11   ,  KC_F12   ,  KC_TRNS  ,                                                                            KC_P7  ,  KC_P8      ,  KC_P9    ,  KC_PSLS  ,  KC_PAST  ,  KC_BSPC  ,  
        KC_TRNS       ,  KC_F5  ,  KC_F6   ,  KC_F7    ,  KC_F8    ,  KC_TRNS  ,                                                                            KC_P4  ,  KC_P5      ,  KC_P6    ,  KC_PPLS  ,  KC_PCMM  ,  KC_ENT  ,  
        KC_TRNS       ,  KC_F1  ,  KC_F2   ,  KC_F3    ,  KC_F4    ,  KC_TRNS  ,  KC_TRNS  ,  KC_LALT  ,                            KC_LSFT  ,  KC_TRNS  ,  KC_P1  ,  KC_P2      ,  KC_P3    ,  KC_PENT  ,  KC_TRNS  ,  KC_RCTL  , 
                                              KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                            KC_LCTL  ,  KC_TRNS  ,  KC_P0  ,  KC_KP_DOT  ,  KC_DOT
    ),

/*
 * Layer: Navigation Layer
 *
 * ,---------------------------------------------------------------.                                           ,----------------------------------------------------.
 * |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  LSFT + PGUP     |                                           |  INS   |  HOME  |  PGUP  |  PAUS  |  LBRC  |  TRNS  |
 * |--------+--------+--------+--------+--------+------------------|                                           |--------+--------+--------+--------+--------+--------|
 * |  TRNS  |  LGUI  |  LALT  |  TRNS  |  TRNS  |  LSFT + PGDN     |                                           |  DEL   |  END   |  PGDN  |  SCLN  |  QUOT  |  TRNS  |
 * |--------+--------+--------+--------+--------+------------------+---------------.         ,-----------------+--------+--------+--------+--------+--------+--------|
 * |  TRNS  |  TRNS  |  NUM   |  TRNS  |  TRNS  |  TRNS            |  G      |  H  |         |  HOME  |  PGUP  |  END   |  MPRV  |  MPLY  |  MNXT  |  TRNS  |  PSCR  |
 * `--------------------------+--------+--------+------------------+---------+-----|         |--------+--------+--------+--------+--------+--------------------------'
 *                            |  TRNS  |  TRNS  |  TRNS            |  Space  |  V  |         |  TRNS  |  PGDN  |  MUTE  |  VOLD  |  VOLU  |
 *                            `----------------------------------------------------'         `--------------------------------------------'
 */



    [_NAV] = LAYOUT(
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  , KC_TRNS  ,  KC_TRNS  ,  LSFT(KC_PGUP)  ,                                                                       KC_INS   ,  KC_HOME  ,  KC_PGUP  ,  KC_PAUS  ,  KC_LBRC  ,  KC_TRNS, 
        KC_TRNS  ,  KC_LGUI  ,  KC_LALT  , KC_TRNS  ,  KC_TRNS  ,  KC_TRNS        ,                                                                       KC_DEL   ,  KC_END   ,  KC_PGDN  ,  KC_SCLN  ,  KC_QUOT  ,  KC_TRNS, 
        KC_TRNS  ,  KC_TRNS  ,  KC_NUM   , KC_TRNS  ,  KC_TRNS  ,  KC_TRNS        ,  KC_HOME  ,  KC_END   ,                       KC_MUTE  ,  KC_PGUP  ,  KC_END   ,  KC_MPRV  ,  KC_MPLY  ,  KC_MNXT  ,  KC_TRNS  ,  KC_PSCR,
                                           KC_TRNS  ,  KC_TRNS  ,  KC_TRNS        ,  KC_TRNS  ,  KC_TRNS  ,                       KC_MPLY  ,  KC_MPRV  ,  KC_VOLD  ,  KC_VOLU  ,  KC_MNXT
    ),

/*
 * Layer: Symbol Layer
 *
 * ,-----------------------------------------------.                                             ,-----------------------------------------------.
 * |  ½     |  1  |  2  |  3     |  4     |  5     |                                             |  6     |  7     |  8     |  9  |  0  |  +     |
 * |--------+-----+-----+--------+--------+--------|                                             |--------+--------+--------+-----+-----+--------|
 * |  LSFT  |  !  |  "  |  #     |  ¤     |  /     |                                             |  (     |  )     |  ´     |  ¨  |  '  |  NO    |
 * |--------+-----+-----+--------+--------+--------+-----------------.         ,-----------------+--------+--------+--------+-----+-----+--------|
 * |  LSFT  |  <  |  @  |  £     |  $     |  &     |  \     |  |     |         |  TRNS  |  ^     |  {     |  }     |  [     |  ]  |  -  |  TRNS  |
 * `--------------------+--------+--------+--------+--------+--------|         |--------+--------+--------+--------+--------+--------------------'
 *                      |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |         |  TRNS  |  TRNS  |  TRNS  |  RALT  |  TRNS  |
 *                      `--------------------------------------------'         `--------------------------------------------'
 */


    [_SYM] = LAYOUT(
        KC_GRV   ,  KC_1        ,  KC_2        ,  KC_3        ,  KC_4        ,  KC_5        ,                                                                                                      KC_6         ,  KC_7        ,  KC_8        ,  KC_9        ,  KC_0     ,  KC_MINS  , 
        KC_LSFT  ,  LSFT(KC_1)  ,  LSFT(KC_2)  ,  LSFT(KC_3)  ,  LSFT(KC_4)  ,  LSFT(KC_7)  ,                                                                                                      LSFT(KC_8)   ,  LSFT(KC_9)  ,  KC_EQL      ,  KC_RBRC     ,  KC_NUHS  ,  KC_TRNS  , 
        KC_LSFT  ,  KC_NUBS     ,  RALT(KC_2)  ,  RALT(KC_3)  ,  RALT(KC_4)  ,  LSFT(KC_6)  ,  RALT(KC_NUBS)  ,  RALT(KC_EQL)  ,                                           KC_TRNS  ,  KC_RCBR  ,  RALT(KC_7)   ,  RALT(KC_0)  ,  RALT(KC_8)  ,  RALT(KC_9)  ,  KC_SLSH  ,  KC_TRNS  ,  
                                                  KC_TRNS     ,  KC_TRNS     ,  KC_TRNS     ,  KC_TRNS        ,  KC_TRNS       ,                                           KC_TRNS  ,  KC_TRNS  ,  KC_TRNS      ,  KC_RALT     ,  KC_TRNS
    ),


/*
 * Layer: ALT Symbol Layer
 *
 * ,-----------------------------------------------------.                                             ,--------------------------------------------------.
 * |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |                                             |  TRNS  |  TRNS  |  TRNS  |  ø  |  TRNS  |  +     |
 * |--------+--------+--------+--------+--------+--------|                                             |--------+--------+--------+-----+--------+--------|
 * |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |                                             |  \     |  *     |  |     |  ~  |  TRNS  |  TRNS  |
 * |--------+--------+-----+-----------+--------+--------+-----------------.         ,-----------------+--------+--------+--------+-----+--------+--------|
 * |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |         |  TRNS  |  TRNS  |  <     |  >     |  /     |  =  |  <     |  TRNS  |
 * `--------------------------+--------+--------+--------+--------+--------|         |--------+--------+--------+--------+--------+-----------------------'
 *                            |  TRNS  |  TRNS  |  TRNS  |  TRNS  |  TRNS  |         |  TRNS  |  HOME  |  TRNS  |  RALT  |  END   |
 *                            `--------------------------------------------'         `--------------------------------------------'
 */

    [_SYM_ALT] = LAYOUT(
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                                                                              KC_TRNS        ,  KC_TRNS        ,  KC_TRNS       ,  KC_QUOT        ,  KC_TRNS        ,  KC_DEL  ,  
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                                                                              RALT(KC_NUBS)  ,  LSFT(KC_NUHS)  ,  RALT(KC_EQL)  ,  RALT(KC_RBRC)  ,  KC_TRNS        ,  KC_TRNS  ,  
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                              KC_TRNS  ,  KC_TRNS  ,  KC_NUBS        ,  LSFT(KC_NUBS)  ,  LSFT(KC_7)    ,  LSFT(KC_0)     ,  SS_ARROW_FUNC  ,  KC_TRNS  ,  
                                            KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                              KC_TRNS  ,  KC_HOME  ,  KC_PGUP        ,  KC_PGDN        ,  KC_END
    ),

/*
 * Base Layer: Function Layer
 *
 * ,-------------------------------------------------.                                                  ,--------------------------------------------------------------------------------.
 * |  TAB  |  F9  |  F10  |  F11   |  F12   |  TRNS  |                                                  |  NUM7          |  NUM8        |  NUM9        |  /            |   *    |  Bksp  |
 * |-------+------+-------+--------+--------+--------|                                                  |----------------+--------------+--------------+---------------+--------+--------|
 * |  TRNS |  F5  |  F6   |  F7    |  F8    |  TRNS  |                                                  |  NUM4          |  Mouse SUp   |  Mouse up    |  Mouse SDown  |  .     |  Enter |
 * |-------+------+-------+--------+--------+--------+---------------.         ,------------------------+----------------+--------------+--------------+---------------+--------+--------|
 * |  TRNS |  F1  |  F2   |  F3    |  F4    |  F     |  G      |  H  |         |  LSFT  |  TRNS         |  NUM1          |  Mouse left  |  Mouse down  |  Mouse right  |  TRNS  |  RCTL  |
 * `----------------------+--------+--------+--------+---------+-----|         |--------+---------------+----------------+--------------+--------------+---------------------------------'
 *                        |  TRNS  |  TRNS  |  C     |  Space  |  V  |         |  LCTL  |  Mouse Bleft  |  Mouse Bright  |  ,           |  .           |
 *                        `------------------------------------------'         `-----------------------------------------------------------------------'
 */

    [_FUNCTION] = LAYOUT(
        KC_TAB   ,  KC_F9  ,  KC_F10  ,  KC_F11   ,  KC_F12   ,  KC_TRNS  ,                                                                               KC_P7       ,  KC_P8    ,  KC_P9    ,  KC_PSLS  ,  KC_PAST  ,  KC_PMNS  ,  
        KC_TRNS  ,  KC_F5  ,  KC_F6   ,  KC_F7    ,  KC_F8    ,  KC_TRNS  ,                                                                               KC_P4       ,  _______  ,  _______  ,  _______  ,  KC_PCMM  ,  KC_PEQL  ,  
        KC_TRNS  ,  KC_F1  ,  KC_F2   ,  KC_F3    ,  KC_F4    ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                            KC_LSFT  ,  KC_TRNS     ,  KC_P1       ,  _______  ,  _______  ,  _______  ,  KC_TRNS  ,  KC_RCTL  , 
                                         KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                            KC_LCTL  ,  _______     ,  _______     ,  KC_TRNS  ,  KC_TRNS
    ),
    [_ADJUST] = LAYOUT(
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  DF(0)    ,  KC_TRNS  ,  KC_TRNS  ,                                                                            KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS   ,  KC_TRNS  ,  
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  DF(1)    ,  KC_TRNS  ,  KC_TRNS  ,                                                                            _______  ,  _______  ,  _______  ,  _______  ,  _______   ,  KC_TRNS  , 
        KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  DF(2)    ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                             KC_TRNS  , KC_TRNS  ,  KC_TRNS  ,  _______  ,  _______  ,  _______  ,  _______  ,  KC_TRNS  , 
                                            KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,                             KC_TRNS  , KC_TRNS  ,  KC_TRNS  ,  KC_TRNS  ,  KC_TRNS
    ),  


};


void keyboard_pre_init_user(void) {
  // Set our LED pin as output
  gpio_set_pin_output(24);
  // Turn the LED off
  // (Due to technical reasons, high is off and low is on)
  gpio_write_pin_high(24);
}



#ifdef OLED_ENABLE
// ---- Left (master) status screen: 128x64, 21 cols x 8 rows of text ----

#define OLED_COLS     21
#define OLED_FRAME_MS 33 // ~30 fps cap for the animated parts

// Our own copy of the OLED font so we can draw glyphs at 2x size.
#include OLED_FONT_H

static const char *layer_name(uint8_t layer) {
    switch (layer) {
        case _QWERTY:   return "QWERTY";
        case _GAMING:   return "GAMING";
        case _ALT:      return "NUMPAD";
        case _NAV:      return "NAVIGATION";
        case _SYM:      return "SYMBOLS";
        case _SYM_ALT:  return "SYM ALT";
        case _FUNCTION: return "FUNCTION";
        case _ADJUST:   return "ADJUST";
        default:        return "???";
    }
}

// Write `len` spaces with the given inversion.
static void oled_pad(uint8_t len, bool invert) {
    while (len--) oled_write_char(' ', invert);
}

static uint8_t abs_diff(int16_t a, int16_t b) {
    int16_t d = a - b;
    return d < 0 ? -d : d;
}

// Rows 0-1: name, OS + lock indicators, OS icon (2x2 glyph from glcdfont) on the right.
static void render_header(void) {
    static const char os_icon[][2][3] = {
        {{0x95, 0x96, 0}, {0xb5, 0xb6, 0}}, // apple
        {{0x97, 0x98, 0}, {0xb7, 0xb8, 0}}, // windows
        {{0x99, 0x9a, 0}, {0xb9, 0xba, 0}}, // linux
    };
    const char *os_name = "";
    int8_t      icon    = -1;
    switch (detected_host_os()) {
        case OS_LINUX:   os_name = "Linux";   icon = 2; break;
        case OS_WINDOWS: os_name = "Windows"; icon = 1; break;
        case OS_MACOS:   os_name = "macOS";   icon = 0; break;
        case OS_IOS:     os_name = "iOS";     icon = 0; break;
        default:         os_name = "...";     break;
    }

    led_t leds  = host_keyboard_led_state();
    bool  blink = (timer_read() / 400) & 1;

    oled_set_cursor(0, 0);
    oled_write("rekNa", false);
    oled_pad(OLED_COLS - 2 - 5, false);
    oled_write(icon >= 0 ? os_icon[icon][0] : "  ", false);

    oled_set_cursor(0, 1);
    oled_write(os_name, false);
    oled_pad(8 - strlen(os_name), false);
    oled_write("CAPS", leds.caps_lock && blink); // blinks while caps lock is on
    oled_pad(2, false);
    oled_write("NUM", leds.num_lock);
    oled_pad(OLED_COLS - 2 - 17, false);
    oled_write(icon >= 0 ? os_icon[icon][1] : "  ", false);
}

// y16-18: "KITT" scanner sweeping back and forth; faster the faster you type.
static void render_scanner(uint8_t wpm) {
    static int16_t pos = 0;
    static int8_t  dir = 1;

    pos += dir * (1 + wpm / 25);
    if (pos >= OLED_DISPLAY_WIDTH - 1) { pos = OLED_DISPLAY_WIDTH - 1; dir = -1; }
    if (pos <= 0)                      { pos = 0;                      dir = 1; }

    for (uint8_t x = 0; x < OLED_DISPLAY_WIDTH; x++) {
        uint8_t d = abs_diff(x, pos);
        oled_write_pixel(x, 16, d < 5);
        oled_write_pixel(x, 17, d < 10 || (x % 2 == 0)); // dotted rail + glow
        oled_write_pixel(x, 18, d < 5);
    }
}

// y20-37: inverted rounded box with the layer name at 2x size.
// Leaves y38-39 blank so the mod pills below don't touch it.
#define LAYER_BOX_Y0 20
#define LAYER_BOX_Y1 37

static void render_layer(void) {
    const char *name   = layer_name(get_highest_layer(layer_state | default_layer_state));
    uint8_t     len    = strlen(name);
    uint8_t     text_w = len * OLED_FONT_WIDTH * 2 - 2; // drop trailing blank column
    uint8_t     text_x = (OLED_DISPLAY_WIDTH - text_w) / 2;
    uint8_t     text_y = LAYER_BOX_Y0 + 2;

    for (uint8_t x = 0; x < OLED_DISPLAY_WIDTH; x++) {
        // Which font column (if any) sits under this x, at 2x scale.
        uint8_t glyph_bits = 0;
        if (x >= text_x && x < text_x + len * OLED_FONT_WIDTH * 2) {
            uint8_t gx  = (x - text_x) / 2;
            uint8_t chr = name[gx / OLED_FONT_WIDTH];
            glyph_bits  = pgm_read_byte(&font[(chr - OLED_FONT_START) * OLED_FONT_WIDTH + gx % OLED_FONT_WIDTH]);
        }

        bool edge = (x == 0 || x == OLED_DISPLAY_WIDTH - 1);
        for (uint8_t y = LAYER_BOX_Y0; y <= LAYER_BOX_Y1; y++) {
            bool corner = edge && (y == LAYER_BOX_Y0 || y == LAYER_BOX_Y1);
            bool text   = y >= text_y && y < text_y + 16 && (glyph_bits & (1 << ((y - text_y) / 2)));
            oled_write_pixel(x, y, !corner && !text); // text is knocked out of the filled box
        }
    }
}

// Row 5 (y40-47): modifier pills, rounded and filled while held.
static void render_mods(void) {
    static const char *labels[] = {"SFT", "CTL", "ALT", "GUI"};
    uint8_t            mods     = get_mods() | get_oneshot_mods();
    bool               active[] = {mods & MOD_MASK_SHIFT, mods & MOD_MASK_CTRL, mods & MOD_MASK_ALT, mods & MOD_MASK_GUI};

    for (uint8_t i = 0; i < 4; i++) {
        uint8_t col = 1 + i * 5;
        uint8_t x0  = col * OLED_FONT_WIDTH; // text cells span x0 .. x0+17
        oled_set_cursor(col, 5);
        oled_write(labels[i], active[i]);

        // 3px padding on both sides, with the four corners knocked out.
        for (uint8_t y = 40; y <= 47; y++) {
            bool corner_row = (y == 40 || y == 47);
            for (uint8_t p = 1; p <= 3; p++) {
                bool on = active[i] && !(p == 3 && corner_row);
                oled_write_pixel(x0 - p, y, on);
                oled_write_pixel(x0 + 17 + p, y, on);
            }
        }
    }
}

// Rows 6-7: WPM number + scrolling bar graph with a dotted session-best line.
#define WPM_GRAPH_X   24
#define WPM_GRAPH_Y   49
#define WPM_GRAPH_H   15
#define WPM_GRAPH_W   (OLED_DISPLAY_WIDTH - WPM_GRAPH_X)
#define WPM_SAMPLE_MS 500

static void render_wpm(uint8_t wpm) {
    static uint8_t  history[WPM_GRAPH_W];
    static uint8_t  best        = 0;
    static uint16_t last_sample = 0;
    static bool     drawn       = false;

    char buf[4];
    oled_set_cursor(0, 6);
    oled_write("WPM", false);
    oled_set_cursor(0, 7);
    snprintf(buf, sizeof(buf), "%3u", wpm);
    oled_write(buf, wpm >= best && wpm > 0); // inverted while you're at a new best

    if (drawn && timer_elapsed(last_sample) < WPM_SAMPLE_MS) return;
    last_sample = timer_read();
    drawn       = true;

    memmove(history, history + 1, WPM_GRAPH_W - 1);
    history[WPM_GRAPH_W - 1] = wpm;
    if (wpm > best) best = wpm;

    // Full scale sits a bit above the session best, never below 60 wpm.
    uint16_t scale  = best < 54 ? 60 : best + best / 8;
    uint8_t  best_h = (uint16_t)best * WPM_GRAPH_H / scale;

    for (uint8_t i = 0; i < WPM_GRAPH_W; i++) {
        uint8_t h = (uint16_t)history[i] * WPM_GRAPH_H / scale;
        if (history[i] && !h) h = 1;
        for (uint8_t y = 0; y < WPM_GRAPH_H; y++) {
            bool on = y < h;
            if (best && y == best_h && i % 3 == 0) on = !on; // dotted best line, visible over bars too
            oled_write_pixel(WPM_GRAPH_X + i, WPM_GRAPH_Y + WPM_GRAPH_H - 1 - y, on);
        }
    }
}

static void render_status(void) {
    static uint16_t last_frame = 0;
    if (timer_elapsed(last_frame) < OLED_FRAME_MS) return;
    last_frame = timer_read();

    uint8_t wpm = get_current_wpm();
    render_header();
    render_scanner(wpm);
    render_layer();
    render_mods();
    render_wpm(wpm);
}

// Used to draw on to the oled screen
bool oled_task_user(void) {
    if (is_keyboard_master()) {
        render_status();
    } else {
        #ifdef BONGOCAT_ENABLE
            //render_bongocat();  // renders bongocat
            draw_bongo(false);
        #else
            
            // clang-format off
            static const char PROGMEM kyria_logo[] = {
                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x30, 0x0c, 0x06, 
0x02, 0x03, 0x01, 0x01, 0x01, 0x03, 0x06, 0x0c, 0x18, 0x30, 0xe0, 0x80, 0xc0, 0x60, 0x30, 0xf0, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x19, 0x61, 0xc2, 0x0c, 0x08, 0x9f, 0x9f, 0x60, 0x60, 0x20, 
0x20, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x3f, 0x30, 0x78, 0x87, 0x01, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x30, 0x0d, 0x03, 0x01, 0x00, 0x00, 0x00, 0x00, 
0x80, 0x00, 0x00, 0x10, 0x00, 0x00, 0x04, 0x00, 0xf0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xfe, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0xc0, 0x40, 0x60, 
0x20, 0x20, 0x30, 0x30, 0x30, 0x30, 0x3f, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x01, 0x02, 0x84, 0xc4, 0xe4, 0xc2, 0xc2, 0x01, 0x00, 0x00, 0x80, 0xc0, 0x20, 0x18, 0x16, 0x11, 
0x10, 0x30, 0x20, 0x60, 0xc0, 0x80, 0x80, 0x80, 0xc0, 0xc0, 0xc0, 0x80, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x30, 0x68, 0xc8, 0x88, 0x08, 0x18, 0x0c, 0x83, 0x81, 0xc0, 0x80, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x02, 0x04, 0x04, 0x04, 0x08, 0x08, 0x08, 
0x08, 0x08, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x06, 0x02, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 
0x20, 0x20, 0x20, 0x40, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x30, 0x78, 0xc7, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x0f, 0x08, 0x0c, 0x06, 0x08, 0x08, 0x0f, 0x06, 0xff, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 
0xe0, 0x00, 0x00, 0x03, 0x07, 0x04, 0x06, 0x01, 0x01, 0x02, 0x02, 0x03, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x0f, 
0x78, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00, 0x00, 
0x03, 0x1e, 0x70, 0x40, 0x40, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x38, 0x68, 0x4c, 0x4c, 
0x44, 0x47, 0x40, 0x40, 0xc0, 0xf0, 0xff, 0x01, 0x01, 0x01, 0x01, 0x03, 0x03, 0x02, 0x02, 0x02, 
0x02, 0x02, 0x02, 0x02, 0x02, 0x03, 0x03, 0x01, 0x01, 0x01, 0x00, 0x00, 0x01, 0x03, 0x1c, 0x30, 
0x10, 0x10, 0x08, 0x0c, 0x06, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
            };
            oled_set_cursor(0, 0);
            // clang-format on
            oled_write_raw_P(kyria_logo, sizeof(kyria_logo));
        #endif
        
    }  
    
    return false;
}
#endif
