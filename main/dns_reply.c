#include "dns_reply.h"

#include <string.h>

#define DNS_HEADER_LEN 12
#define DNS_ANSWER_LEN 16
#define DNS_TYPE_A     1
#define DNS_CLASS_IN   1

size_t dns_build_reply(const uint8_t *query, size_t query_len,
                       const uint8_t ip[4], uint8_t *out, size_t out_size)
{
    if (query_len < DNS_HEADER_LEN) return 0;
    if (query[2] & 0x80) return 0;                      /* ist selbst eine Antwort */
    if ((query[2] & 0x78) != 0) return 0;               /* nur Standardanfragen */
    if (query[4] != 0 || query[5] != 1) return 0;       /* genau eine Frage */

    size_t pos = DNS_HEADER_LEN;
    while (pos < query_len && query[pos] != 0) {
        if (query[pos] > 63) return 0;                  /* keine Kompression in Fragen */
        pos += (size_t)query[pos] + 1;
    }
    if (pos + 5 > query_len) return 0;                  /* Nullbyte, Typ, Klasse */

    uint16_t type = (uint16_t)((query[pos + 1] << 8) | query[pos + 2]);
    uint16_t cls = (uint16_t)((query[pos + 3] << 8) | query[pos + 4]);
    size_t question_end = pos + 5;
    int answer = (type == DNS_TYPE_A && cls == DNS_CLASS_IN);
    size_t total = question_end + (answer ? DNS_ANSWER_LEN : 0);

    if (total > out_size) return 0;

    memcpy(out, query, question_end);
    out[2] = (uint8_t)(0x84 | (query[2] & 0x01));       /* Antwort, autoritativ, RD uebernehmen */
    out[3] = 0;
    out[6] = 0;
    out[7] = answer ? 1 : 0;
    out[8] = out[9] = out[10] = out[11] = 0;            /* EDNS-Anhang faellt weg */

    if (answer) {
        const uint8_t record[DNS_ANSWER_LEN] = {
            0xc0, DNS_HEADER_LEN,                       /* Verweis auf den Namen */
            0, DNS_TYPE_A, 0, DNS_CLASS_IN,
            0, 0, 0, 30,                                /* TTL */
            0, 4,
            ip[0], ip[1], ip[2], ip[3],
        };
        memcpy(out + question_end, record, sizeof(record));
    }
    return total;
}
