// Build/run: g++ -std=c++17 -O1 -Wall -pthread -o /tmp/ws_stall_test tests/ws_stall_test.cpp && /tmp/ws_stall_test
// Two clients: A reads normally, B connects and never reads (a phone that left the Wi-Fi). Server sends a 320 byte frame every 25 ms.
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <thread>
#include <atomic>
#include <chrono>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "../WsPolicy.h"
using namespace std::chrono;
static uint32_t nowMs() { return (uint32_t)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count(); }
static int mkListen(int &port) { int s = socket(AF_INET, SOCK_STREAM, 0); int one = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = 0; bind(s, (sockaddr *)&a, sizeof a); listen(s, 4);
  socklen_t l = sizeof a; getsockname(s, (sockaddr *)&a, &l); port = ntohs(a.sin_port); return s; }
static int connectTo(int port, int rcvbuf) { int c = socket(AF_INET, SOCK_STREAM, 0); setsockopt(c, SOL_SOCKET, SO_RCVBUF, &rcvbuf, sizeof rcvbuf);
  sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(port); connect(c, (sockaddr *)&a, sizeof a); return c; }
static bool writable(int fd) { fd_set w; FD_ZERO(&w); FD_SET(fd, &w); timeval tv = {0, 0}; return select(fd + 1, nullptr, &w, nullptr, &tv) > 0 && FD_ISSET(fd, &w); }

struct Result { uint32_t maxTick = 0, bClosedAt = 0; long aBytes = 0; };
static Result run(bool fixed, uint32_t sendTimeoutS, uint32_t seconds) {
  int port; int ls = mkListen(port);
  int ca = connectTo(port, 4096), cb = connectTo(port, 4096);
  int sa = accept(ls, nullptr, nullptr), sb = accept(ls, nullptr, nullptr);
  int sndbuf = 4096; for (int s : {sa, sb}) setsockopt(s, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof sndbuf);
  timeval to = {(long)sendTimeoutS, 0}; for (int s : {sa, sb}) setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &to, sizeof to);
  std::atomic<long> aBytes{0}; std::atomic<bool> stop{false};
  std::thread reader([&] { char buf[2048]; while (!stop) { fd_set r; FD_ZERO(&r); FD_SET(ca, &r); timeval tv = {0, 20000}; if (select(ca + 1, &r, nullptr, nullptr, &tv) > 0) { long n = read(ca, buf, sizeof buf); if (n > 0) aBytes += n; } } });
  int fds[2] = {sa, sb}; ClientHealth h[2]; bool open_[2] = {true, true}; char msg[320]; memset(msg, 'x', sizeof msg);
  Result r; uint32_t t0 = nowMs();
  while (nowMs() - t0 < seconds * 1000) {
    uint32_t a = nowMs();
    for (int i = 0; i < 2; ++i) { if (!open_[i]) continue;
      if (fixed) { SendAction act = decideSend(writable(fds[i]), nowMs(), h[i]);
        if (act == SendAction::Send) { if (send(fds[i], msg, sizeof msg, MSG_NOSIGNAL) < 0) { close(fds[i]); open_[i] = false; } }
        else if (act == SendAction::Close) { close(fds[i]); open_[i] = false; if (i == 1) r.bClosedAt = nowMs() - t0; } }
      else send(fds[i], msg, sizeof msg, MSG_NOSIGNAL); }    // what the firmware did: plain blocking send
    uint32_t spent = nowMs() - a; if (spent > r.maxTick) r.maxTick = spent;
    if (spent < 25) std::this_thread::sleep_for(milliseconds(25 - spent));
  }
  stop = true; reader.join(); r.aBytes = aBytes; for (int s : {ca, cb, ls}) close(s); for (int i = 0; i < 2; ++i) if (open_[i]) close(fds[i]); return r;
}
int main() {
  int fails = 0;
  Result o = run(false, 5, 9);
  printf("old (blocking send, 5 s timeout): longest tick of the main loop %u ms\n", o.maxTick);
  Result n = run(true, 5, 9);
  printf("new (writable check, drop after 1.5 s): longest tick %u ms, dead client dropped after %u ms, healthy client got %ld bytes (expected about %d)\n", n.maxTick, n.bClosedAt, n.aBytes, 9 * 40 * 320);
  if (!(o.maxTick > 1000)) { puts("FAIL: could not reproduce the stall"); ++fails; }
  if (!(n.maxTick < 60)) { puts("FAIL: still stalls"); ++fails; }
  if (!(n.bClosedAt > 0 && n.bClosedAt < 4000)) { puts("FAIL: dead client not dropped"); ++fails; }
  if (!(n.aBytes > 9 * 40 * 320 * 0.9)) { puts("FAIL: healthy client starved"); ++fails; }
  puts(fails ? "FAILED" : "ALL OK"); return fails != 0; }
