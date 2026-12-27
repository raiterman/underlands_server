// The server's side of Steam: is this ticket genuine, what is the player called, and buying gem packs.
// Needs STEAM_KEY (publisher Web API key, with Microtransaction rights for the packs) and STEAM_APPID.
// STEAM_LIVE=1 takes real money; without it purchases go to Steam's sandbox. Requests run curl on a worker thread.
#pragma once
#include "ads.hpp"
#include "json.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>

namespace steamweb {
inline bool only(const std::string& s, const char* set, size_t max) { return !s.empty() && s.size() <= max && s.find_first_not_of(set) == std::string::npos; }
inline bool digits(const std::string& s) { return only(s, "0123456789", 20); }
inline bool hex(const std::string& s) { return s.size() >= 32 && only(s, "0123456789abcdefABCDEF", 5120); }
struct User { bool ok = false; std::string id, name; };
enum Paid { UNKNOWN, OPEN, PAID, DEAD };
struct Web {
  std::string key, app, api = "https://partner.steam-api.com"; bool live = false;
  bool on() const { return only(key, "0123456789abcdefABCDEF", 64) && digits(app); }
  // the key reaches curl through the environment and standard input, never through a command line
  J call(const char* path, const std::string& params, bool post) const {
    const std::string cmd = "printf 'url = \"%s\"\\ndata = \"key=%s&%s\"\\n' '"+api+path+"' \"$STEAM_KEY\" '"+params+"' | curl -sS --max-time 10 "+(post ? "" : "-G ")+"-K - 2>/dev/null";
    std::string out; if (FILE* f = popen(cmd.c_str(), "r")) { char b[4096]; for (size_t n; (n = fread(b, 1, sizeof b, f)) > 0 && out.size() < 1000000;) out.append(b, n); pclose(f); } J r; if (!J::parse(out, r)) return J(); return r["response"]; }
  User verify(const std::string& ticket) const { User u; if (!hex(ticket)) return u; const J p = call("/ISteamUserAuth/AuthenticateUserTicket/v1/", "appid="+app+"&identity=bonkworlds&ticket="+ticket, false)["params"];
    if (p["result"].s != "OK" || !digits(p["steamid"].s)) return u; u.ok = true; u.id = p["steamid"].s; const J l = call("/ISteamUser/GetPlayerSummaries/v2/", "steamids="+u.id, false)["players"]; if (!l.a.empty()) u.name = l.a[0]["personaname"].s; return u; }
  const char* txn() const { return live ? "/ISteamMicroTxn" : "/ISteamMicroTxnSandbox"; }
  // on success Steam shows its own payment window over the game
  bool start(const std::string& order, const std::string& id, int item, int cents, const std::string& what) const { return call((std::string(txn())+"/InitTxn/v3/").c_str(), "orderid="+order+"&steamid="+id+"&appid="+app+"&itemcount=1&language=en&currency=USD&itemid[0]="+std::to_string(item)+"&qty[0]=1&amount[0]="+std::to_string(cents)+"&description[0]="+ads::encode(what), true)["result"].s == "OK"; }
  std::string status(const std::string& order) const { const J r = call((std::string(txn())+"/QueryTxn/v3/").c_str(), "appid="+app+"&orderid="+order, false); return r["result"].s == "OK" ? r["params"]["status"].s : ""; }
  // only Steam decides whether an order is paid; safe to repeat after a lost answer
  Paid settle(const std::string& order) const { std::string s = status(order); if (s == "Approved") { if (call((std::string(txn())+"/FinalizeTxn/v2/").c_str(), "orderid="+order+"&appid="+app, true)["result"].s == "OK") return PAID; s = status(order); } return s == "Succeeded" ? PAID : s == "Init" || s == "Approved" ? OPEN : s.empty() ? UNKNOWN : DEAD; }
};
}
