#include <SDL.h>
#include <SDL_syswm.h>
#import <Foundation/Foundation.h>
#import <UIKit/UIKit.h>

static int gKbdVisible = 0;

extern "C" void underlands_ios_safe_area(SDL_Window* win, int* left, int* right, int* top, int* bottom) {
  if (left) *left = 0;
  if (right) *right = 0;
  if (top) *top = 0;
  if (bottom) *bottom = 0;
  if (!win) return;
  SDL_SysWMinfo info;
  SDL_VERSION(&info.version);
  if (!SDL_GetWindowWMInfo(win, &info) || info.subsystem != SDL_SYSWM_UIKIT) return;
  UIWindow* uiw = info.info.uikit.window;
  if (!uiw) return;
  UIEdgeInsets e = uiw.safeAreaInsets;
  CGFloat scale = uiw.screen ? uiw.screen.nativeScale : [UIScreen mainScreen].nativeScale;
  if (left) *left = int(e.left * scale + 0.5);
  if (right) *right = int(e.right * scale + 0.5);
  if (top) *top = int(e.top * scale + 0.5);
  if (bottom) *bottom = int(e.bottom * scale + 0.5);
}

extern "C" void underlands_ios_kbd_init() {
  static bool done = false;
  if (done) return;
  done = true;
  NSNotificationCenter* nc = [NSNotificationCenter defaultCenter];
  [nc addObserverForName:UIKeyboardWillShowNotification object:nil queue:[NSOperationQueue mainQueue] usingBlock:^(NSNotification*) {
    gKbdVisible = 1;
  }];
  [nc addObserverForName:UIKeyboardWillHideNotification object:nil queue:[NSOperationQueue mainQueue] usingBlock:^(NSNotification*) {
    gKbdVisible = 0;
  }];
}

extern "C" int underlands_ios_kbd_visible() {
  return gKbdVisible;
}

extern "C" void underlands_ios_set_kbd(SDL_Window* win, int show) {
  if (show) {
    if (SDL_IsTextInputActive()) SDL_StopTextInput();
    SDL_StartTextInput();
    gKbdVisible = 1;
  } else {
    SDL_StopTextInput();
    [[UIApplication sharedApplication] sendAction:@selector(resignFirstResponder) to:nil from:nil forEvent:nil];
    if (win) {
      SDL_SysWMinfo info;
      SDL_VERSION(&info.version);
      if (SDL_GetWindowWMInfo(win, &info) && info.subsystem == SDL_SYSWM_UIKIT && info.info.uikit.window) {
        [info.info.uikit.window endEditing:YES];
      }
    }
    gKbdVisible = 0;
  }
}
