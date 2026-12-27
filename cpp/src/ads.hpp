// Rewarded video through ayeT-Studios. The game opens /ads in the player's browser, the network plays
// the ad there, and gems are given only when the network's own server calls /ads/reward with a valid
// signature. Nothing the player's machine says is believed.
// Setup: AYET_KEY (API key), AYET_PLACEMENT (number), AYET_ADSLOT (name), AYET_ADSLOT_ID (optional number), AD_GEMS (100)
#pragma once
#include "json.hpp"
#include "sha256.hpp"
#include <algorithm>
#include <map>
#include <string>

namespace ads {
using Query = std::map<std::string, std::string>;   // sorted by name, which is the order that gets signed
inline Query query(const std::string& s) {
  auto plain = [](const std::string& v) { std::string r; for (size_t i = 0; i < v.size(); i++) if (v[i] == '+') r += ' '; else if (v[i] == '%' && i+2 < v.size() && isxdigit((unsigned char)v[i+1]) && isxdigit((unsigned char)v[i+2])) { r += char(std::stoi(v.substr(i+1, 2), nullptr, 16)); i += 2; } else r += v[i]; return r; };
  Query q; for (size_t p = 0; p < s.size();) { const size_t e = std::min(s.find('&', p), s.size()), m = std::min(s.find('=', p), e); if (e > p) q[plain(s.substr(p, m-p))] = m < e ? plain(s.substr(m+1, e-m-1)) : ""; p = e+1; } return q; }
inline std::string encode(const std::string& s) { std::string r; char b[4]; for (unsigned char c : s) if (isalnum(c) || c == '-' || c == '_' || c == '.') r += char(c); else if (c == ' ') r += '+'; else { snprintf(b, 4, "%%%02X", c); r += b; } return r; }
inline bool genuine(const Query& q, const std::string& key, const std::string& sig) { if (key.empty() || sig.size() != 64) return false; std::string t; for (auto& [k, v] : q) t += (t.empty() ? "" : "&")+encode(k)+"="+encode(v); const std::string h = sha::hmac(key, t); int d = 0; for (int i = 0; i < 64; i++) d |= h[i]^tolower((unsigned char)sig[i]); return !d; }
inline bool goodId(const std::string& s) { return s.size() == 32 && s.find_first_not_of("0123456789abcdef") == std::string::npos; }

struct Config { std::string key, placement, slot, slotId; int gems = 100; bool on() const { return !key.empty() && !slot.empty() && !placement.empty() && placement.size() < 10 && placement.find_first_not_of("0123456789") == std::string::npos && gems > 0; } };
// head = the consent banner's own tags, if the operator has set one up
inline std::string page(const Config& c, const std::string& id, const std::string& head) {
  std::string slot; for (char q : J(c.slot).str()) if (q == '<') slot += "\\u003c"; else slot += q;
  return "<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'><meta name=referrer content=origin><title>Blocksprout: Watch a video</title>"+head+
  "<script src='https://cdn.ayet.io/offerwall/js/ayetvideosdk.min.js'></script><style>body{margin:0;min-height:100vh;display:grid;place-items:center;background:#0c3448;font:18px/1.5 ui-monospace,Menlo,monospace;color:#fff}main{width:min(720px,92vw);text-align:center;background:#246884;border:4px solid #a8e0f4;padding:24px;box-sizing:border-box}h1{color:#ffe45c;font-size:26px;margin:0 0 8px}button{font:inherit;font-weight:700;color:#0c3408;background:#5cc040;border:4px solid #c8ff9c;padding:12px 28px;cursor:pointer}button:disabled{background:#8098a4;border-color:#b8c8d0;color:#203038;cursor:default}#v{margin:16px auto 0}</style>"
  "<main><h1>Watch a video, earn "+std::to_string(c.gems)+" gems</h1><p id=s role=status>Getting ready</p><button id=b disabled>Watch video</button><div id=v></div></main><script>\n"
  "const s=document.getElementById('s'),b=document.getElementById('b'),say=t=>{s.textContent=t},again=t=>{say(t);b.disabled=false};\n"
  "if(!window.AyetVideoSdk)say('The ad could not load. If you use an ad blocker, turn it off for this page and reload.');else{const A=AyetVideoSdk;let won=false,ready=false;const fail=()=>say('Could not reach the ad network, please reload.');\n"
  "A.callbackError=()=>again('No video is available right now, try again soon.');A.callbackPlaying=()=>say('Watch to the end to get your reward.');A.callbackComplete=()=>{if(!won)again('Video finished, waiting for the reward to be confirmed.')};\n"
  "A.callbackRewarded=()=>{won=true;again('Well done! Your gems arrive in the game within a minute.')};\n"
  "A.init("+c.placement+",'"+id+"',null).then(()=>{ready=true;again('Press the button to start the video.')},fail);setTimeout(()=>{if(!ready)fail()},15000);\n"
  "b.onclick=()=>{won=false;b.disabled=true;say('Looking for a video');A.requestAd("+slot+",()=>A.playFullsizeAd(),()=>again('No video is available right now, try again soon.'))}}\n</script></html>"; }
}
