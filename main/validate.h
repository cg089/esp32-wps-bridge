/* Input validation and form decoding. Plain C, no ESP-IDF needed. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SSID_MAX_LEN        32
#define PASS_MIN_LEN        8
#define PASS_MAX_LEN        63
#define CHANNEL_MIN         1
#define CHANNEL_MAX         13
#define DEFAULT_CHANNEL     1
#define DEFAULT_SETUP_PASS  "wps-setup"

typedef struct {
    char ssid[SSID_MAX_LEN + 1];
    char pass[PASS_MAX_LEN + 1];
    uint8_t channel;
    char setup_pass[PASS_MAX_LEN + 1];
} bridge_config_t;

typedef enum {
    FORM_OK,
    FORM_MISSING,
    FORM_TOO_LONG,
    FORM_BAD_ENCODING,
} form_result_t;

typedef enum {
    VAL_OK = 0,
    VAL_SSID_MISSING,
    VAL_SSID_TOO_LONG,
    VAL_SSID_CONTROL_CHARS,
    VAL_PASS_MISSING,
    VAL_PASS_TOO_SHORT,
    VAL_PASS_TOO_LONG,
    VAL_PASS_NOT_ASCII,
    VAL_BAD_CHANNEL,
    VAL_BAD_ENCODING,
} validate_error_t;

typedef enum {
    LANG_DE,
    LANG_EN,
} lang_t;

/* Human-readable text for an error, in the given language. */
const char *validate_error_text(validate_error_t error, lang_t lang);

/* Reads the "lang" field of a form ("de" or "en"); German if absent. */
lang_t lang_from_form(const char *body);

/* Reads one field of an application/x-www-form-urlencoded body. */
form_result_t form_get(const char *body, const char *key, char *out, size_t out_size);

validate_error_t validate_ssid(const char *ssid);
validate_error_t validate_passphrase(const char *pass);

bool parse_channel(const char *text, uint8_t *channel);

void config_set_defaults(bridge_config_t *cfg);
bool config_is_complete(const bridge_config_t *cfg);

/*
 * Applies submitted form data to a new configuration. Empty password fields
 * keep the old value. Returns VAL_OK on success; otherwise *out is untouched.
 */
validate_error_t config_apply_form(const bridge_config_t *old, const char *body, bridge_config_t *out);

/* Returns false if the buffer is too small. */
bool json_escape(const char *in, char *out, size_t out_size);
