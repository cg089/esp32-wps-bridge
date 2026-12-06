/* Minimale DNS-Antwort fuer das Captive Portal. Reines C, ohne ESP-IDF. */
#pragma once

#include <stddef.h>
#include <stdint.h>

/*
 * Baut die Antwort auf eine Anfrage mit genau einer Frage: A-Anfragen werden
 * mit "ip" beantwortet, alle anderen Typen mit einer leeren Antwort.
 * Rueckgabe: Laenge der Antwort oder 0, wenn die Anfrage verworfen wird.
 */
size_t dns_build_reply(const uint8_t *query, size_t query_len,
                       const uint8_t ip[4], uint8_t *out, size_t out_size);
