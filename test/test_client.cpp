// Tests mc_client.c against a fake node that uses MeshCore's real framing code.
#include <Arduino.h>
#include <helpers/ArduinoSerialInterface.h>
#include <stdio.h>
#include <string>
#include <vector>
extern "C" {
#include "mc_client.h"
}
using std::string; using std::vector;
static int fails, checks;
#define CHECK(x) do { checks++; if (!(x)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #x); } } while (0)

static Stream wire;               // in: iPod -> node, out: node -> iPod
static ArduinoSerialInterface node;
static vector<mc_message> got;
struct St { uint32_t id; int st; uint32_t ack; };
static vector<St> sts;
static bool dead, fail_send, mute_send; static uint32_t clk = 1800000000;
static vector<string> queue, sent; static int nchan = 2, ncontacts = 3, cmds;

static int w(const void* b, int n) { const uint8_t* p = (const uint8_t*)b; if (!dead) wire.in.insert(wire.in.end(), p, p + n); return n; }
static void msg(const mc_message* m) { got.push_back(*m); }
static void st(uint32_t id, mc_send_status s, uint32_t ack) { sts.push_back({id, (int)s, ack}); }
static const mc_callbacks cbs = { w, msg, st };
static mc_client c; static uint32_t now = 0xfffff000; // wraps during the test

static void reply(const string& s) { node.writeFrame((const uint8_t*)s.data(), s.size()); }
static string le32(uint32_t v) { return string({(char)v, (char)(v >> 8), (char)(v >> 16), (char)(v >> 24)}); }
static string pad(string s, size_t n) { s.resize(n); return s; }
static string key(int i) { return pad(string(6, (char)(0xA0 + i)), 32); }
static void run_node() {
  uint8_t f[MAX_FRAME_SIZE + 1]; size_t n;
  while ((n = node.checkRecvFrame(f)) > 0) {
    cmds++;
    switch (f[0]) {
    case 22: CHECK(n == 2 && f[1] == 3); reply(pad(string("\x0d\x0e\x32", 3) + (char)nchan, 82)); break;
    case 1: CHECK(n >= 8); reply(pad(string("\x05\x01\x16\x16", 4) + key(9), 58) + "iPodNode"); break;
    case 5: reply("\x09" + le32(clk)); break;
    case 6: memcpy(&clk, &f[1], 4); reply(string(1, 0)); break;
    case 31: reply(pad(string("\x12") + (char)f[1] + (f[1] == 0 ? "Public" : ""), 34) + string(16, 'k')); break;
    case 4:
      reply("\x02" + le32(ncontacts));
      for (int i = 0; i < ncontacts; i++)
        reply(pad("\x03" + key(i) + (char)(i == 2 ? 2 : 1), 100) + pad("Contact" + std::to_string(i), 32) + string(16, 0));
      reply("\x04" + le32(0)); break;
    case 10: if (queue.empty()) reply("\x0a"); else { reply(queue.front()); queue.erase(queue.begin()); } break;
    case 2: sent.push_back(string((char*)f, n)); if (!mute_send) reply(fail_send ? string("\x01\x02") : string("\x06\x01", 2) + le32(0x12345678) + le32(5000)); break;
    case 3: sent.push_back(string((char*)f, n)); if (!mute_send) reply(string(1, 0)); break;
    case 7: reply(string(1, 0)); break;
    default: CHECK(!"unexpected command");
    }
  }
}
static void run(int ms) {
  for (int t = 0; t < ms; t += 50) {
    now += 50; mc_tick(&c, now); run_node();
    vector<uint8_t> v(wire.out.begin(), wire.out.end()); wire.out.clear();
    for (size_t i = 0; i < v.size(); i += 7) mc_rx(&c, &v[i], (int)std::min<size_t>(7, v.size() - i)); // odd chunks
  }
}
static string dm(int k, const string& t) { return string("\x10\x14\0\0", 4) + key(k).substr(0, 6) + string("\x02\0", 2) + le32(1800000001) + t; }
static string ch(int i, const string& t) { return string("\x11\xf7\0\0", 4) + (char)i + string("\xff\0", 2) + le32(1800000002) + t; }

int main() {
  node.begin(wire); node.enable();
  dead = true; mc_init(&c, &cbs, now); run(20000);
  CHECK(c.link == MC_LINK_DOWN); CHECK(!mc_send_channel(&c, 1, 0, "x"));

  dead = false; queue.push_back(dm(0, "waiting for you")); run(6000);
  CHECK(c.link == MC_LINK_UP); CHECK(string(c.node_name) == "iPodNode");
  CHECK(c.num_channels == 1 && string(c.channels[0].name) == "Public");
  CHECK(c.num_contacts == 3 && string(c.contacts[1].name) == "Contact1" && c.contacts[2].type == 2);
  CHECK(got.size() == 1 && string(got[0].text) == "waiting for you" && !got[0].is_channel && got[0].snr4 == 20 && got[0].path_len == 2 && got[0].timestamp == 1800000001);
  CHECK(mc_find_contact(&c, got[0].key) == &c.contacts[0]);

  got.clear(); queue.push_back(ch(0, "Bob: hi all")); queue.push_back(ch(0, "Eve: two")); reply("\x83"); run(500);
  CHECK(got.size() == 2 && got[0].is_channel && got[0].channel == 0 && got[0].snr4 == -9 && got[0].path_len == 0xff && string(got[1].text) == "Eve: two");

  // longest frame, cut in the middle of a character
  got.clear(); { string t(164, 'a'); t += "\xf0\x9f"; string f = dm(0, t); f.resize(176, 'a'); f[175] = '\x9f'; f[174] = '\xf0'; queue.push_back(f); } reply("\x83"); run(500);
  CHECK(got.size() == 1 && string(got[0].text) == string(158, 'a'));

  // direct message, delivered
  CHECK(mc_send_direct(&c, 7, (const uint8_t*)key(1).data(), "hello")); CHECK(!mc_send_direct(&c, 8, (const uint8_t*)key(1).data(), "too soon")); run(500);
  CHECK(sent.size() == 1 && sent[0].substr(7, 6) == key(1).substr(0, 6) && sent[0].substr(13) == "hello");
  { uint32_t ts; memcpy(&ts, &sent[0][3], 4); CHECK(ts >= clk && ts < clk + 60); }
  CHECK(sts.size() == 1 && sts[0].id == 7 && sts[0].st == MC_SEND_SENT && sts[0].ack == 0x12345678);
  reply("\x82" + le32(0x12345678) + le32(900)); run(100);
  CHECK(sts.size() == 2 && sts[1].st == MC_SEND_DELIVERED && sts[1].ack == 0x12345678);

  // refused, and no answer: failed, never sent twice
  sts.clear(); sent.clear(); fail_send = true; mc_send_direct(&c, 9, (const uint8_t*)key(1).data(), "x"); run(500); CHECK(sts.size() == 1 && sts[0].st == MC_SEND_FAILED);
  fail_send = false; mute_send = true; sts.clear(); sent.clear(); mc_send_channel(&c, 10, 0, "once"); run(5000);
  CHECK(sent.size() == 1 && sts.size() == 1 && sts[0].st == MC_SEND_FAILED && c.link == MC_LINK_UP); mute_send = false;

  // channel text limit leaves room for "iPodNode: ", without splitting a character
  sent.clear(); { string t(149, 'b'); t += "\xc3\xa9zzz"; CHECK(mc_max_channel_text(&c) == 150); mc_send_channel(&c, 11, 0, t.c_str()); } run(500); CHECK(sent.size() == 1 && sent[0].size() == 7 + 149);

  // noise, half a frame, then a real one
  got.clear(); for (uint8_t b : {0x3e, 0xff, 0xff, 0x3e, 0x20, 0x00, 0x01}) wire.out.push_back(b); run(1000);
  queue.push_back(ch(0, "after noise")); reply("\x83"); run(500); CHECK(got.size() == 1 && string(got[0].text) == "after noise");

  // missed notification: found by polling, or right after a buffer overflow
  got.clear(); queue.push_back(ch(0, "polled")); run(31000); CHECK(got.size() == 1);
  got.clear(); queue.push_back(ch(0, "lost")); mc_rx_lost(&c); run(500); CHECK(got.size() == 1);

  // unknown sender makes it reload contacts
  got.clear(); ncontacts = 6; queue.push_back(dm(5, "new here")); reply("\x83"); run(32000); CHECK(got.size() == 1 && c.num_contacts == 6 && mc_find_contact(&c, got[0].key));

  mc_set_node_time(&c, 1900000000); run(500); CHECK(clk == 1900000000 && mc_node_time(&c) - clk < 5); CHECK(c.link == MC_LINK_UP && c.num_channels == 1);
  mc_send_advert(&c); int before = cmds; run(200); CHECK(cmds == before + 1);

  // unplug, plug in again
  dead = true; run(45000); CHECK(c.link == MC_LINK_DOWN); dead = false; run(8000); CHECK(c.link == MC_LINK_UP && c.num_channels == 1 && c.num_contacts == 6);

  // random bytes must not crash it or read out of bounds (see sanitizers)
  srand(1); for (int i = 0; i < 300000; i++) { uint8_t b[40]; int n = rand() % 40; for (int j = 0; j < n; j++) b[j] = rand() % 3 ? rand() : ">\x05\x00\x10\x11\x12\x03"[rand() % 7]; mc_rx(&c, b, n); if (!(i % 5)) { now += 50; mc_tick(&c, now); wire.in.clear(); wire.out.clear(); } }
  // well framed junk of every type
  for (int i = 0; i < 300000; i++) { int n = 1 + rand() % 176; string f(n, 0); for (auto& x : f) x = rand(); f[0] = rand() % 30; if (rand() % 4 == 0) f[0] |= 0x80; const uint8_t cmdsx[] = {1,2,3,4,5,6,7,10,22,31}; c.pending = cmdsx[rand() % 10]; reply(f); vector<uint8_t> v(wire.out.begin(), wire.out.end()); wire.out.clear(); wire.in.clear(); mc_rx(&c, v.data(), v.size()); }
  printf("%d checks, %d failed\n", checks, fails); return fails != 0;
}
