#pragma once
// What to do with one WebSocket client on each broadcast tick. Pure C++ so tests/ws_stall_test.cpp can check it on a PC.
// A client that vanished without closing (phone left Wi-Fi) stops acknowledging data, its send buffer fills, and a blocking
// send then stalls for the whole send timeout. So: never send to a socket that is not writable, and drop it after a short stall.
#include <stdint.h>
enum class SendAction { Send, Skip, Close };
struct ClientHealth { uint32_t notWritableSince = 0; };   // 0 = not stalled
inline SendAction decideSend(bool writable, uint32_t nowMs, ClientHealth &h, uint32_t closeAfterMs = 1500) {
  if (writable) { h.notWritableSince = 0; return SendAction::Send; }
  if (!h.notWritableSince) h.notWritableSince = nowMs | 1;
  return (uint32_t)(nowMs - h.notWritableSince) >= closeAfterMs ? SendAction::Close : SendAction::Skip;
}
