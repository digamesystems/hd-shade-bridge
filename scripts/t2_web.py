# SPDX-License-Identifier: GPL-2.0-or-later
"""Tier 2 web test ("t2"): checks the board's web server over the network.

Needs a flashed bridge on the same network, so it's run by hand from the PC,
never in CI. Python 3 standard library only.

    python scripts/t2_web.py <board address>      e.g. 192.168.1.20 or myname.local

If a web password is set on the board ('web pass'), put it in the
BRIDGE_WEB_PASS environment variable, or the login tests are skipped.

What it checks: requests must be addressed to the bridge's own IP or hostname
(other Host headers get 403), every POST must carry "X-Shade-Bridge: 1", the
bridge never grants cross-site (CORS) permission, the page sends the header,
and /api/status reports whether a login is set.

It never moves a shade: every POST it sends is one the bridge refuses even when
it gets past the checks (deleting a preset that doesn't exist, setting a time
zone that doesn't exist), so a broken check shows up as a wrong status code,
not as a command on air. Nothing on the board is changed.
"""
import base64
import http.client
import json
import os
import socket
import sys

TIMEOUT = 5
NO_SUCH_PRESET = "t2-no-such-preset"
NO_SUCH_ZONE = "Nowhere/T2_Test"

target = None
password = os.environ.get("BRIDGE_WEB_PASS", "")
results = []  # (name, passed, detail)


def request(method, path, host=None, headers=None, body=None, auth=True):
    """Sends one request to the board; host overrides the Host header."""
    h = dict(headers or {})
    h["Host"] = host or target
    if auth and password:
        h["Authorization"] = "Basic " + base64.b64encode(("admin:" + password).encode()).decode()
    if body is not None:
        h.setdefault("Content-Type", "application/x-www-form-urlencoded")
    conn = http.client.HTTPConnection(target, 80, timeout=TIMEOUT)
    try:
        conn.request(method, path, body=body, headers=h)
        r = conn.getresponse()
        return r.status, {k.lower(): v for k, v in r.getheaders()}, r.read().decode("utf-8", "replace")
    finally:
        conn.close()


def check(name, passed, detail=""):
    results.append((name, bool(passed), detail))
    print(("PASS  " if passed else "FAIL  ") + name + ("" if passed or not detail else "   (" + detail + ")"))


def expect(name, method, path, want, **kw):
    try:
        status, _, body = request(method, path, **kw)
    except (OSError, http.client.HTTPException) as e:
        return check(name, False, "no answer: " + str(e))
    check(name, status == want, "got %d, wanted %d: %s" % (status, want, body[:80]))


def main():
    global target
    if len(sys.argv) != 2:
        print(__doc__)
        return 2
    target = sys.argv[1]

    # Ask the board for its own IP and name, so each allowed form can be tried.
    try:
        status, _, body = request("GET", "/api/status")
    except (OSError, http.client.HTTPException) as e:
        print("No answer from %s: %s" % (target, e))
        return 1
    if status == 401:
        print("The board wants a login: set BRIDGE_WEB_PASS and run again.")
        return 1
    if status != 200:
        print("GET /api/status answered %d: %s" % (status, body[:200]))
        return 1
    s = json.loads(body)
    ip, name = s["wifi"]["ip"], s["wifi"]["host"]
    print("Board: firmware %s, login %s, radio %s\n" % (s["version"], "set" if s.get("login") else "not set", s["radio"]))

    check("status has a 'login' field", "login" in s)

    # Requests addressed by an allowed name or address.
    for h in (ip, ip + ":80", name, name + ".local", name.upper() + ".LOCAL", name + ".lan"):
        expect("GET /api/status, Host: " + h, "GET", "/api/status", 200, host=h)

    # Other names: what a DNS-rebinding page would send.
    for h in ("evil.example", name + ".evil.example", name + ".com", "x" + name + ".local", "localhost"):
        expect("GET /api/status refused, Host: " + h, "GET", "/api/status", 403, host=h)
    expect("GET / refused, Host: evil.example", "GET", "/", 403, host="evil.example")

    # POSTs: refused without the header; with it they get past the checks
    # and are refused by the handler instead (404 / 400), so nothing changes.
    form = "name=" + NO_SUCH_PRESET
    expect("POST without the header refused", "POST", "/api/preset/delete", 403, body=form)
    expect("POST with the header set to 0 refused", "POST", "/api/preset/delete", 403,
           body=form, headers={"X-Shade-Bridge": "0"})
    expect("POST with the header passes the checks (404: no such preset)", "POST", "/api/preset/delete", 404,
           body=form, headers={"X-Shade-Bridge": "1"})
    expect("POST with the header, lowercase name, passes (404)", "POST", "/api/preset/delete", 404,
           body=form, headers={"x-shade-bridge": "1"})
    expect("POST with the header but a wrong Host refused", "POST", "/api/preset/delete", 403,
           body=form, headers={"X-Shade-Bridge": "1"}, host="evil.example")
    expect("POST /api/tz with the header passes the checks (400: unknown zone)", "POST", "/api/tz", 400,
           body="zone=" + NO_SUCH_ZONE, headers={"X-Shade-Bridge": "1"})

    # The browser's permission check before a cross-site POST with a custom
    # header (CORS preflight): the bridge must not grant it.
    try:
        status, hdrs, _ = request("OPTIONS", "/api/pos", headers={
            "Origin": "http://evil.example",
            "Access-Control-Request-Method": "POST",
            "Access-Control-Request-Headers": "x-shade-bridge"})
        check("cross-site preflight not granted (no Access-Control-Allow-Origin)",
              "access-control-allow-origin" not in hdrs, "got %d, %s" % (status, hdrs.get("access-control-allow-origin")))
    except (OSError, http.client.HTTPException) as e:
        check("cross-site preflight not granted", False, "no answer: " + str(e))

    # The page itself sends the header with its POSTs.
    try:
        status, _, page = request("GET", "/")
        check("page sends X-Shade-Bridge with its POSTs", status == 200 and "'X-Shade-Bridge':'1'" in page,
              "status %d" % status)
    except (OSError, http.client.HTTPException) as e:
        check("page sends X-Shade-Bridge", False, "no answer: " + str(e))

    # Login, when one is set.
    if s.get("login"):
        if password:
            expect("GET /api/status without the login refused (401)", "GET", "/api/status", 401, auth=False)
            expect("POST with the header but without the login refused (401)", "POST", "/api/preset/delete", 401,
                   body=form, headers={"X-Shade-Bridge": "1"}, auth=False)
        else:
            print("SKIP  login tests: set BRIDGE_WEB_PASS")
    else:
        print("SKIP  login tests: no login set on the board")

    failed = [r for r in results if not r[1]]
    print("\n%d checks: %d passed, %d failed" % (len(results), len(results) - len(failed), len(failed)))
    return 1 if failed else 0


if __name__ == "__main__":
    socket.setdefaulttimeout(TIMEOUT)
    sys.exit(main())
