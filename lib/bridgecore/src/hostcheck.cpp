// SPDX-License-Identifier: GPL-2.0-or-later
#include "hostcheck.h"

#include <string.h>

namespace bridge {

// Suffixes a router or mDNS may put after the hostname. Kept to names that
// can't be registered on the public internet, so no outside site can own
// "<hostname><suffix>".
static const char *const LOCAL_SUFFIXES[] = {".local", ".lan", ".home", ".home.arpa", ".internal", ".localdomain"};

static char lower(char c) { return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c; }

// Case-insensitive match of host[0..n) against a + b (b may be null).
static bool matches(const char *host, size_t n, const char *a, const char *b) {
  size_t la = strlen(a), lb = b ? strlen(b) : 0;
  if (n != la + lb) return false;
  for (size_t i = 0; i < la; i++)
    if (lower(host[i]) != a[i]) return false;
  for (size_t i = 0; i < lb; i++)
    if (lower(host[la + i]) != b[i]) return false;
  return true;
}

bool hostAllowed(const char *host, const char *hostname, const char *ip) {
  if (!host || !*host) return false;
  size_t n = strlen(host);
  // Strip a :port (digits only) and then one final dot.
  const char *colon = strrchr(host, ':');
  if (colon) {
    if (!colon[1]) return false;
    for (const char *p = colon + 1; *p; p++)
      if (*p < '0' || *p > '9') return false;
    n = (size_t)(colon - host);
  }
  if (n && host[n - 1] == '.') n--;
  if (!n) return false;
  if (ip && *ip && matches(host, n, ip, nullptr)) return true;
  if (!hostname || !*hostname) return false;
  if (matches(host, n, hostname, nullptr)) return true;
  for (const char *s : LOCAL_SUFFIXES)
    if (matches(host, n, hostname, s)) return true;
  return false;
}

}  // namespace bridge
