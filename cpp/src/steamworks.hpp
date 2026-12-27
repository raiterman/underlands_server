// Steam on the player's machine: name, sign-in ticket and the answer to a purchase. The Steamworks library is
// loaded when it lies next to the game, so the game builds and runs without the SDK.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

class Steam {
  struct Msg { int32_t user; int id; uint8_t* data; int size; };
#ifdef _WIN32
  HMODULE lib = nullptr;
  template <class F> F fn(const char* n) const { return reinterpret_cast<F>(GetProcAddress(lib, n)); }
#else
  void* lib = nullptr;
  template <class F> F fn(const char* n) const { return reinterpret_cast<F>(dlsym(lib, n)); }
#endif
  void *user = nullptr, *friends = nullptr; int pipe = 0; uint32_t handle = 0; double asked = 0; bool failed = false; std::string ticket;
  void* face(const char* stem) const { for (int v = 40; v > 14; v--) { char b[64]; snprintf(b, 64, "%s_v%03d", stem, v); if (auto f = fn<void* (*)()>(b)) return f(); } return nullptr; }
 public:
  bool on = false, overlayActive = false; std::string name, id;
  bool start(const std::string& dir) {
#ifdef UNDERLANDS_STEAM
#ifdef _WIN32
    if (!getenv("SteamAppId")) _putenv_s("SteamAppId", "1794310");
#else
    setenv("SteamAppId", "1794310", 0);
#endif
#endif
#ifdef _WIN32
    const char* file = "steam_api64.dll";
    lib = LoadLibraryA((dir+file).c_str());
    if (!lib) lib = LoadLibraryA(file);
#elif defined(__APPLE__)
    const char* file = "libsteam_api.dylib";
    lib = dlopen((dir+file).c_str(), RTLD_NOW);
    if (!lib) lib = dlopen(file, RTLD_NOW);
#else
    const char* file = "libsteam_api.so";
    lib = dlopen((dir+file).c_str(), RTLD_NOW);
    if (!lib) lib = dlopen(file, RTLD_NOW);
#endif
    if (!lib) return false; auto init = fn<int (*)(char*)>("SteamAPI_InitFlat"); auto manual = fn<void (*)()>("SteamAPI_ManualDispatch_Init"); auto getPipe = fn<int (*)()>("SteamAPI_GetHSteamPipe"); char err[1024] = "";
    if (!init || !manual || !getPipe || !fn<void*>("SteamAPI_ManualDispatch_RunFrame") || !fn<void*>("SteamAPI_ManualDispatch_GetNextCallback") || !fn<void*>("SteamAPI_ManualDispatch_FreeLastCallback") || init(err)) { fprintf(stderr, "Steam is not available: %s\n", err); return false; }
    manual(); pipe = getPipe(); user = face("SteamAPI_SteamUser"); friends = face("SteamAPI_SteamFriends"); auto who = fn<uint64_t (*)(void*)>("SteamAPI_ISteamUser_GetSteamID"); auto nick = fn<const char* (*)(void*)>("SteamAPI_ISteamFriends_GetPersonaName"); if (!user || !friends || !who || !nick) return false;
    id = std::to_string(who(user)); if (const char* n = nick(friends)) name = n; return on = true; }
  void overlay(const char* dialog = "Friends") { if (!on || !friends) return; if (auto f = fn<void (*)(void*, const char*)>("SteamAPI_ISteamFriends_ActivateGameOverlay")) f(friends, dialog); }
  void poll(double now, const std::function<void(const std::string&, bool)>& bought) {
    if (!on) return; if (asked && now-asked > 6 && ticket.empty()) failed = true; fn<void (*)(int)>("SteamAPI_ManualDispatch_RunFrame")(pipe); auto next = fn<bool (*)(int, Msg*)>("SteamAPI_ManualDispatch_GetNextCallback"); auto done = fn<void (*)(int)>("SteamAPI_ManualDispatch_FreeLastCallback");
    for (Msg m{}; next(pipe, &m); done(pipe)) {
      if (m.id == 331 && m.size >= 1) { overlayActive = m.data[0] != 0; }
      if (m.id == 168 && m.size >= 12) { uint32_t h; int res, n; memcpy(&h, m.data, 4); memcpy(&res, m.data+4, 4); memcpy(&n, m.data+8, 4); if (h != handle) continue; if (res != 1 || n < 16 || n > 2560 || 12+n > m.size) { failed = true; continue; } ticket.clear(); char b[3]; for (int i = 0; i < n; i++) { snprintf(b, 3, "%02x", m.data[12+i]); ticket += b; } }
      // Steam packs this one to 4 bytes on Mac and Linux
      if (m.id == 152 && m.size >= 13) { uint64_t o; memcpy(&o, m.data+4, 8); bought(std::to_string(o), m.data[12] != 0); } } }
  // true once there is a ticket to send, or no point in waiting for one
  bool ready(double now) { if (!on || failed || !ticket.empty()) return true; if (!asked) { asked = now; auto ask = fn<uint32_t (*)(void*, const char*)>("SteamAPI_ISteamUser_GetAuthTicketForWebApi"); handle = ask ? ask(user, "bonkworlds") : 0; failed = !handle; } return failed; }
  // a ticket is good for one sign-in
  std::string use() { std::string t; t.swap(ticket); asked = 0; failed = false; return t; }
  void stop() { if (on) if (auto f = fn<void (*)()>("SteamAPI_Shutdown")) f(); on = false; }
};
