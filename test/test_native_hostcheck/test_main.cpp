// SPDX-License-Identifier: GPL-2.0-or-later
// Host tests (`pio test -e native`): which Host headers the web server
// accepts, lib/bridgecore/hostcheck.*. Made-up name and private address.
#include <unity.h>

#include "hostcheck.h"

using namespace bridge;

void setUp() {}
void tearDown() {}

static const char *NAME = "shade-bridge";
static const char *IP = "192.168.1.20";

static void yes(const char *h) { TEST_ASSERT_TRUE_MESSAGE(hostAllowed(h, NAME, IP), h); }
static void no(const char *h) { TEST_ASSERT_FALSE_MESSAGE(hostAllowed(h, NAME, IP), h); }

void test_ip_with_and_without_port() {
  yes("192.168.1.20");
  yes("192.168.1.20:80");
  no("192.168.1.2");
  no("192.168.1.200");
}

void test_hostname_and_local_suffixes() {
  yes("shade-bridge");
  yes("shade-bridge.local");
  yes("shade-bridge.lan");
  yes("shade-bridge.home");
  yes("shade-bridge.home.arpa");
  yes("shade-bridge.local:80");
  yes("shade-bridge.local.");  // final dot
}

void test_case_ignored() {
  yes("Shade-Bridge.LOCAL");
  yes("SHADE-BRIDGE");
}

void test_rebinding_names_refused() {
  no("evil.example");
  no("shade-bridge.evil.example");
  no("shade-bridge.com");
  no("evilshade-bridge.local");
  no("shade-bridge-x.local");
  no("local");
  no("localhost");
}

void test_malformed_refused() {
  no("");
  no(nullptr);
  no(":80");
  no("shade-bridge:");
  no("shade-bridge:8x");
  no(".");
}

void test_no_ip_yet() {
  TEST_ASSERT_TRUE(hostAllowed("shade-bridge.local", NAME, ""));
  TEST_ASSERT_FALSE(hostAllowed("0.0.0.0", NAME, ""));
  TEST_ASSERT_FALSE(hostAllowed("shade-bridge", "", ""));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_ip_with_and_without_port);
  RUN_TEST(test_hostname_and_local_suffixes);
  RUN_TEST(test_case_ignored);
  RUN_TEST(test_rebinding_names_refused);
  RUN_TEST(test_malformed_refused);
  RUN_TEST(test_no_ip_yet);
  return UNITY_END();
}
