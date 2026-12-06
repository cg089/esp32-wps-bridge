/*
 * Host-side tests for the hardware-independent parts:
 *   gcc -Wall -Wextra -Werror -fsanitize=address,undefined -Imain \
 *       test/test_host.c main/validate.c main/dns_reply.c -o /tmp/test_host && /tmp/test_host
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "dns_reply.h"
#include "validate.h"

static void test_form_get(void)
{
    char out[16];

    assert(form_get("a=1&ssid=My+Net%21", "ssid", out, sizeof(out)) == FORM_OK);
    assert(strcmp(out, "My Net!") == 0);
    assert(form_get("xssid=1", "ssid", out, sizeof(out)) == FORM_MISSING);
    assert(form_get("ssid=", "ssid", out, sizeof(out)) == FORM_OK && out[0] == '\0');
    assert(form_get("ssid=%4", "ssid", out, sizeof(out)) == FORM_BAD_ENCODING);
    assert(form_get("ssid=%zz", "ssid", out, sizeof(out)) == FORM_BAD_ENCODING);
    assert(form_get("ssid=a%00b", "ssid", out, sizeof(out)) == FORM_BAD_ENCODING);
    assert(form_get("ssid=0123456789abcde", "ssid", out, sizeof(out)) == FORM_OK);
    assert(form_get("ssid=0123456789abcdef", "ssid", out, sizeof(out)) == FORM_TOO_LONG);
    assert(out[0] == '\0');
}

static void test_validation(void)
{
    char text[80];
    uint8_t channel = 0;

    assert(validate_ssid("Home") == VAL_OK);
    assert(validate_ssid("") != VAL_OK);
    assert(validate_ssid("a\nb") != VAL_OK);
    memset(text, 'a', sizeof(text));
    text[32] = '\0';
    assert(validate_ssid(text) == VAL_OK);
    text[32] = 'a';
    text[33] = '\0';
    assert(validate_ssid(text) != VAL_OK);

    assert(validate_passphrase("1234567") != VAL_OK);
    assert(validate_passphrase("12345678") == VAL_OK);
    assert(validate_passphrase("passw\xc3\xb6rter") != VAL_OK);
    memset(text, 'a', sizeof(text));
    text[63] = '\0';
    assert(validate_passphrase(text) == VAL_OK);
    text[63] = 'a';
    text[64] = '\0';
    assert(validate_passphrase(text) != VAL_OK);

    assert(parse_channel("1", &channel) && channel == 1);
    assert(parse_channel("13", &channel) && channel == 13);
    assert(!parse_channel("0", &channel));
    assert(!parse_channel("14", &channel));
    assert(!parse_channel("1a", &channel));
    assert(!parse_channel("", &channel));
}

static void test_apply_form(void)
{
    bridge_config_t old, next;

    config_set_defaults(&old);
    assert(!config_is_complete(&old));
    assert(config_apply_form(&old, "ssid=Netz&channel=6&pass=", &next) != VAL_OK);

    assert(config_apply_form(&old, "ssid=Netz&channel=6&pass=geheim%26%3Dx&setup_pass=", &next) == VAL_OK);
    assert(config_is_complete(&next));
    assert(strcmp(next.pass, "geheim&=x") == 0);
    assert(next.channel == 6);
    assert(strcmp(next.setup_pass, DEFAULT_SETUP_PASS) == 0);

    old = next;
    assert(config_apply_form(&old, "ssid=Neu&channel=11&pass=&setup_pass=anderes-pw", &next) == VAL_OK);
    assert(strcmp(next.ssid, "Neu") == 0);
    assert(strcmp(next.pass, "geheim&=x") == 0);
    assert(strcmp(next.setup_pass, "anderes-pw") == 0);

    /* Bei Fehlern bleibt das Ziel unveraendert. */
    bridge_config_t before = next;
    assert(config_apply_form(&old, "ssid=X&channel=99", &next) != VAL_OK);
    assert(config_apply_form(&old, "ssid=X&channel=1&pass=kurz", &next) != VAL_OK);
    assert(config_apply_form(&old, "ssid=X&channel=1&setup_pass=kurz", &next) != VAL_OK);
    assert(config_apply_form(&old, "channel=1", &next) != VAL_OK);
    assert(memcmp(&before, &next, sizeof(next)) == 0);
}

static void test_languages(void)
{
    assert(lang_from_form("lang=en&ssid=x") == LANG_EN);
    assert(lang_from_form("ssid=x&lang=de") == LANG_DE);
    assert(lang_from_form("ssid=x") == LANG_DE);
    assert(lang_from_form("lang=fr") == LANG_DE);

    for (int e = VAL_OK; e <= VAL_BAD_ENCODING; e++) {
        const char *de = validate_error_text((validate_error_t)e, LANG_DE);
        const char *en = validate_error_text((validate_error_t)e, LANG_EN);
        assert(de && en && de[0] && en[0]);
        if (e != VAL_OK) assert(strcmp(de, en) != 0);
    }
    assert(strcmp(validate_error_text(VAL_BAD_CHANNEL, LANG_EN), "The channel must be between 1 and 13.") == 0);
    assert(validate_error_text((validate_error_t)99, LANG_EN)[0] != '\0');
}

static void test_json_escape(void)
{
    char out[32];

    assert(json_escape("a\"b\\c", out, sizeof(out)));
    assert(strcmp(out, "a\\\"b\\\\c") == 0);
    assert(json_escape("\x01", out, sizeof(out)) && strcmp(out, "\\u0001") == 0);
    assert(json_escape("abc", out, 4));
    assert(!json_escape("abcd", out, 4));
}

static void test_dns(void)
{
    const uint8_t ip[4] = { 192, 168, 4, 1 };
    uint8_t query[] = {
        0x12, 0x34, 0x01, 0x00, 0, 1, 0, 0, 0, 0, 0, 0,
        3, 'f', 'o', 'o', 2, 'd', 'e', 0,
        0, 1, 0, 1,
    };
    uint8_t out[128];

    size_t len = dns_build_reply(query, sizeof(query), ip, out, sizeof(out));
    assert(len == sizeof(query) + 16);
    assert(out[0] == 0x12 && out[1] == 0x34);
    assert(out[2] == 0x85 && out[7] == 1);
    assert(memcmp(out + len - 4, ip, 4) == 0);

    query[sizeof(query) - 3] = 28;      /* AAAA: leere Antwort */
    len = dns_build_reply(query, sizeof(query), ip, out, sizeof(out));
    assert(len == sizeof(query) && out[7] == 0);

    /* abgeschnittene und unsinnige Anfragen */
    for (size_t n = 0; n < sizeof(query); n++) {
        assert(dns_build_reply(query, n, ip, out, sizeof(out)) == 0);
    }
    assert(dns_build_reply(query, sizeof(query), ip, out, 10) == 0);
    query[12] = 0xc0;
    assert(dns_build_reply(query, sizeof(query), ip, out, sizeof(out)) == 0);
}

int main(void)
{
    test_form_get();
    test_validation();
    test_apply_form();
    test_languages();
    test_json_escape();
    test_dns();
    puts("All tests passed.");
    return 0;
}
