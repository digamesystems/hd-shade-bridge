// SPDX-License-Identifier: GPL-2.0-or-later
// Which names a request may be addressed to (its Host header). A web page on
// another site can't make the browser send a request to the bridge under the
// bridge's own name, so refusing other names blocks DNS rebinding: a site
// whose name is pointed at the bridge's address after the page loads.
// Allowed, letters in any case, with or without a :port and a final dot:
//   the bridge's IP address, its hostname, and the hostname followed by one of
//   the suffixes home routers and mDNS use (LOCAL_SUFFIXES).
#pragma once

namespace bridge {

// host: the Host header as sent. hostname: the bridge's name (already
// lowercase, see normalizeHostname). ip: dotted quad, e.g. "192.168.1.20".
bool hostAllowed(const char *host, const char *hostname, const char *ip);

}  // namespace bridge
