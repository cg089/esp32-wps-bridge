#include "validate.h"

#include <stdio.h>
#include <string.h>

static const char *const ERROR_TEXT[][2] = {
    [VAL_OK]                = { "OK", "OK" },
    [VAL_SSID_MISSING]      = { "Die SSID fehlt.",
                                "The SSID is missing." },
    [VAL_SSID_TOO_LONG]     = { "Die SSID ist länger als 32 Byte.",
                                "The SSID is longer than 32 bytes." },
    [VAL_SSID_CONTROL_CHARS] = { "Die SSID enthält Steuerzeichen.",
                                 "The SSID contains control characters." },
    [VAL_PASS_MISSING]      = { "Das WLAN-Passwort fehlt.",
                                "The Wi-Fi password is missing." },
    [VAL_PASS_TOO_SHORT]    = { "Das Passwort braucht mindestens 8 Zeichen.",
                                "The password needs at least 8 characters." },
    [VAL_PASS_TOO_LONG]     = { "Das Passwort darf höchstens 63 Zeichen haben.",
                                "The password may have at most 63 characters." },
    [VAL_PASS_NOT_ASCII]    = { "Das Passwort darf nur ASCII-Zeichen enthalten (keine Umlaute).",
                                "The password may only contain ASCII characters (no umlauts or accents)." },
    [VAL_BAD_CHANNEL]       = { "Der Kanal muss zwischen 1 und 13 liegen.",
                                "The channel must be between 1 and 13." },
    [VAL_BAD_ENCODING]      = { "Die Eingabe ist fehlerhaft kodiert.",
                                "The input is incorrectly encoded." },
};

const char *validate_error_text(validate_error_t error, lang_t lang)
{
    if ((unsigned)error >= sizeof(ERROR_TEXT) / sizeof(ERROR_TEXT[0])) error = VAL_OK;
    return ERROR_TEXT[error][lang == LANG_EN ? 1 : 0];
}

static int hex_value(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static form_result_t url_decode(const char *in, size_t in_len, char *out, size_t out_size)
{
    size_t n = 0;

    for (size_t i = 0; i < in_len; i++) {
        char c = in[i];
        if (c == '+') {
            c = ' ';
        } else if (c == '%') {
            if (i + 2 >= in_len) return FORM_BAD_ENCODING;
            int hi = hex_value(in[i + 1]);
            int lo = hex_value(in[i + 2]);
            if (hi < 0 || lo < 0) return FORM_BAD_ENCODING;
            c = (char)((hi << 4) | lo);
            if (c == '\0') return FORM_BAD_ENCODING;
            i += 2;
        }
        if (n + 1 >= out_size) return FORM_TOO_LONG;
        out[n++] = c;
    }
    out[n] = '\0';
    return FORM_OK;
}

form_result_t form_get(const char *body, const char *key, char *out, size_t out_size)
{
    if (out_size == 0) return FORM_TOO_LONG;
    out[0] = '\0';

    size_t key_len = strlen(key);
    const char *p = body;

    while (*p) {
        const char *end = strchr(p, '&');
        size_t pair_len = end ? (size_t)(end - p) : strlen(p);

        if (pair_len > key_len && strncmp(p, key, key_len) == 0 && p[key_len] == '=') {
            form_result_t r = url_decode(p + key_len + 1, pair_len - key_len - 1, out, out_size);
            if (r != FORM_OK) out[0] = '\0';
            return r;
        }
        if (!end) break;
        p = end + 1;
    }
    return FORM_MISSING;
}

lang_t lang_from_form(const char *body)
{
    char value[4];

    if (form_get(body, "lang", value, sizeof(value)) == FORM_OK && strcmp(value, "en") == 0) {
        return LANG_EN;
    }
    return LANG_DE;
}

validate_error_t validate_ssid(const char *ssid)
{
    size_t len = strlen(ssid);

    if (len == 0) return VAL_SSID_MISSING;
    if (len > SSID_MAX_LEN) return VAL_SSID_TOO_LONG;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)ssid[i];
        if (c < 0x20 || c == 0x7f) return VAL_SSID_CONTROL_CHARS;
    }
    return VAL_OK;
}

validate_error_t validate_passphrase(const char *pass)
{
    size_t len = strlen(pass);

    if (len < PASS_MIN_LEN) return VAL_PASS_TOO_SHORT;
    if (len > PASS_MAX_LEN) return VAL_PASS_TOO_LONG;
    for (size_t i = 0; i < len; i++) {
        unsigned char c = (unsigned char)pass[i];
        if (c < 0x20 || c > 0x7e) return VAL_PASS_NOT_ASCII;
    }
    return VAL_OK;
}

bool parse_channel(const char *text, uint8_t *channel)
{
    unsigned value = 0;
    size_t len = strlen(text);

    if (len == 0 || len > 2) return false;
    for (size_t i = 0; i < len; i++) {
        if (text[i] < '0' || text[i] > '9') return false;
        value = value * 10 + (unsigned)(text[i] - '0');
    }
    if (value < CHANNEL_MIN || value > CHANNEL_MAX) return false;
    *channel = (uint8_t)value;
    return true;
}

void config_set_defaults(bridge_config_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->channel = DEFAULT_CHANNEL;
    strcpy(cfg->setup_pass, DEFAULT_SETUP_PASS);
}

bool config_is_complete(const bridge_config_t *cfg)
{
    return validate_ssid(cfg->ssid) == VAL_OK && validate_passphrase(cfg->pass) == VAL_OK;
}

static validate_error_t form_error(form_result_t result, validate_error_t too_long)
{
    switch (result) {
    case FORM_TOO_LONG:
        return too_long;
    case FORM_BAD_ENCODING:
        return VAL_BAD_ENCODING;
    default:
        return VAL_OK;
    }
}

/* Optional password field: empty or absent means "unchanged". */
static validate_error_t apply_password(const char *body, const char *key, char *target)
{
    char value[PASS_MAX_LEN + 1];

    form_result_t result = form_get(body, key, value, sizeof(value));
    if (result == FORM_MISSING) return VAL_OK;
    if (result != FORM_OK) return form_error(result, VAL_PASS_TOO_LONG);
    if (value[0] == '\0') return VAL_OK;

    validate_error_t error = validate_passphrase(value);
    if (error != VAL_OK) return error;
    strcpy(target, value);
    return VAL_OK;
}

validate_error_t config_apply_form(const bridge_config_t *old, const char *body, bridge_config_t *out)
{
    bridge_config_t next = *old;
    char ssid[SSID_MAX_LEN + 1];
    char channel[3];
    validate_error_t error;

    form_result_t result = form_get(body, "ssid", ssid, sizeof(ssid));
    if (result == FORM_MISSING) return VAL_SSID_MISSING;
    if (result != FORM_OK) return form_error(result, VAL_SSID_TOO_LONG);
    if ((error = validate_ssid(ssid)) != VAL_OK) return error;
    strcpy(next.ssid, ssid);

    if (form_get(body, "channel", channel, sizeof(channel)) != FORM_OK ||
        !parse_channel(channel, &next.channel)) {
        return VAL_BAD_CHANNEL;
    }

    if ((error = apply_password(body, "pass", next.pass)) != VAL_OK) return error;
    if (next.pass[0] == '\0') return VAL_PASS_MISSING;

    if ((error = apply_password(body, "setup_pass", next.setup_pass)) != VAL_OK) return error;

    *out = next;
    return VAL_OK;
}

bool json_escape(const char *in, char *out, size_t out_size)
{
    size_t n = 0;

    for (; *in; in++) {
        unsigned char c = (unsigned char)*in;
        char tmp[7];

        if (c == '"' || c == '\\') {
            snprintf(tmp, sizeof(tmp), "\\%c", c);
        } else if (c < 0x20) {
            snprintf(tmp, sizeof(tmp), "\\u%04x", (unsigned)c);
        } else {
            tmp[0] = (char)c;
            tmp[1] = '\0';
        }
        size_t len = strlen(tmp);
        if (n + len >= out_size) return false;
        memcpy(out + n, tmp, len);
        n += len;
    }
    if (n >= out_size) return false;
    out[n] = '\0';
    return true;
}
