#include "HostKeys.h"
#if JUCE_WINDOWS
 #include <windows.h>
#endif
namespace ui
{
namespace
{
struct Session
{
    juce::Component::SafePointer<juce::TextEditor> box; std::function<void()> ended; bool active = false, fresh = false; int grabs = 0;
   #if JUCE_WINDOWS
    HWND window = nullptr; HHOOK keys = nullptr, messages = nullptr;
   #endif
};
struct Arrows
{
    juce::Component::SafePointer<juce::Component> list; std::function<void (int)> move;
   #if JUCE_WINDOWS
    HWND window = nullptr; HHOOK keys = nullptr, messages = nullptr;
   #endif
};
Arrows arrowKeys;
Session session; // one keyboard, so one box at a time, shared by all open editors

#if JUCE_WINDOWS
bool embedded (HWND w) { const auto p = w != nullptr ? GetAncestor (w, GA_PARENT) : nullptr; return p != nullptr && p != GetDesktopWindow(); }

int juceKey (WPARAM vk)
{
    using K = juce::KeyPress;
    switch (vk)
    {
        case VK_BACK: return K::backspaceKey; case VK_DELETE: return K::deleteKey; case VK_RETURN: return K::returnKey; case VK_ESCAPE: return K::escapeKey;
        case VK_LEFT: return K::leftKey; case VK_RIGHT: return K::rightKey; case VK_UP: return K::upKey; case VK_DOWN: return K::downKey;
        case VK_HOME: return K::homeKey; case VK_END: return K::endKey; case VK_PRIOR: return K::pageUpKey; case VK_NEXT: return K::pageDownKey;
        case VK_TAB: return K::tabKey; case VK_INSERT: return K::insertKey; default: return 0;
    }
}
bool takeArrow (WPARAM vk, bool down)
{
    if (arrowKeys.keys == nullptr) return false;
    if (vk >= VK_F1 && vk <= VK_F24) { if (down) HostKeys::pauseArrows(); return false; } // the host may show another window now
    if ((vk != VK_UP && vk != VK_DOWN) || arrowKeys.list == nullptr || ! arrowKeys.list->isShowing() || juce::Component::getCurrentlyModalComponent() != nullptr) return false;
    if (! HostKeys::underTest) for (int k : { VK_SHIFT, VK_CONTROL, VK_MENU }) if ((GetKeyState (k) & 0x8000) != 0) return false;
    if (down) { const auto move = arrowKeys.move; move (vk == VK_DOWN ? 1 : -1); }
    return true;
}
// True when the box used the key, so that nobody else gets it.
bool take (WPARAM vk, LPARAM info, bool down)
{
    if (takeArrow (vk, down)) return true;
    auto* box = session.box.getComponent(); if (! session.active || box == nullptr || ! box->isShowing()) return false;
    const auto held = [] (int k) { return (! HostKeys::underTest || HostKeys::testHoldsKeys) && (GetKeyState (k) & 0x8000) != 0; };
    switch (vk) { case VK_SHIFT: case VK_CONTROL: case VK_MENU: case VK_LSHIFT: case VK_RSHIFT: case VK_LCONTROL: case VK_RCONTROL: case VK_LMENU: case VK_RMENU:
                  case VK_LWIN: case VK_RWIN: case VK_CAPITAL: case VK_NUMLOCK: case VK_PACKET: case VK_PROCESSKEY: return false; default: break; }
    const bool shift = held (VK_SHIFT), ctrl = held (VK_CONTROL), alt = held (VK_MENU), altGr = ctrl && alt;
    if (vk >= VK_F1 && vk <= VK_F24) return false;
    if (alt && ! altGr) return false;                                              // Alt+F4 and the menus
    if (ctrl && ! altGr && juceKey (vk) == 0 && juce::String ("ACVXZY").indexOfChar ((juce::juce_wchar) vk) < 0) return false; // Ctrl+S still saves the project
    if (! down) return true; // the host must not see a release without its press

    juce::ModifierKeys mods ((shift ? juce::ModifierKeys::shiftModifier : 0) | (ctrl && ! altGr ? juce::ModifierKeys::ctrlModifier : 0));
    if (const int k = juceKey (vk)) { box->keyPressed (juce::KeyPress (k, mods, 0)); return true; }
    if (ctrl && ! altGr) { box->keyPressed (juce::KeyPress ((int) vk, mods, 0)); return true; }
    BYTE state[256] {}; if (! HostKeys::underTest) GetKeyboardState (state); wchar_t text[8] {};
    for (int k : { VK_SHIFT, VK_CONTROL, VK_MENU }) state[k] = (BYTE) (held (k) ? 0x80 : 0);
    const int n = ToUnicodeEx ((UINT) vk, (UINT) ((info >> 16) & 0xff), state, text, 7, 0, GetKeyboardLayout (0));
    for (int i = 0; i < n; ++i) if (text[i] >= 32 && session.active && session.box != nullptr) session.box->keyPressed (juce::KeyPress ((int) text[i], {}, (juce::juce_wchar) text[i]));
    return true;
}
// Keys straight from the keyboard. The newest hook is asked first, so this is ahead of anything the host installed when it started.
LRESULT CALLBACK keyHook (int code, WPARAM vk, LPARAM info)
{
    if (code == HC_ACTION && take (vk, info, (info & (LPARAM) 0x80000000) == 0)) return 1;
    return CallNextHookEx (nullptr, code, vk, info);
}
// Keys passed on by another window or program, and clicks into other windows of the host.
LRESULT CALLBACK messageHook (int code, WPARAM remove, LPARAM p)
{
    auto& m = *reinterpret_cast<MSG*> (p);
    if (code == HC_ACTION && (remove & PM_REMOVE) != 0)
    {
        const bool down = m.message == WM_KEYDOWN || m.message == WM_SYSKEYDOWN, up = m.message == WM_KEYUP || m.message == WM_SYSKEYUP;
        if ((down || up) && take (m.wParam, m.lParam, down)) { m = {}; m.message = WM_NULL; return 0; }
        const bool click = m.message == WM_LBUTTONDOWN || m.message == WM_RBUTTONDOWN || m.message == WM_MBUTTONDOWN || m.message == WM_NCLBUTTONDOWN || m.message == WM_NCRBUTTONDOWN;
        if (click && session.active && m.hwnd != session.window) HostKeys::stop();
        if (click && arrowKeys.keys != nullptr && m.hwnd != arrowKeys.window) HostKeys::pauseArrows();
    }
    return CallNextHookEx (nullptr, code, remove, p);
}
#endif
}

bool HostKeys::typing() { return session.active && session.box != nullptr; }
bool HostKeys::typingIn (const juce::Component* c) { return c != nullptr && typing() && session.box.getComponent() == c; }

void HostKeys::start (juce::TextEditor& box, std::function<void()> ended)
{
    if (typingIn (&box)) return;
    stop(); session.box = &box; session.ended = std::move (ended); session.active = true; session.fresh = false; session.grabs = 0;
   #if JUCE_WINDOWS
    session.window = box.getPeer() != nullptr ? static_cast<HWND> (box.getPeer()->getNativeHandle()) : nullptr;
    if (embedded (session.window))
    {
        const auto module = static_cast<HINSTANCE> (juce::Process::getCurrentModuleInstanceHandle()); const auto thread = GetCurrentThreadId();
        session.keys = SetWindowsHookExW (WH_KEYBOARD, keyHook, module, thread); session.messages = SetWindowsHookExW (WH_GETMESSAGE, messageHook, module, thread);
    }
   #endif
    box.grabKeyboardFocus(); box.repaint();
}
void HostKeys::stop()
{
    if (! session.active) return;
    session.active = false; const auto ended = std::exchange (session.ended, {}); const auto box = std::exchange (session.box, {});
   #if JUCE_WINDOWS
    for (auto* h : { &session.keys, &session.messages }) if (*h != nullptr) { UnhookWindowsHookEx (*h); *h = nullptr; }
    session.window = nullptr;
   #endif
    if (box != nullptr) { box->removeColour (juce::TextEditor::highlightColourId); box->setHighlightedRegion ({}); if (box->hasKeyboardFocus (true)) box->giveAwayKeyboardFocus(); box->repaint(); }
    if (ended) ended();
}
static void resumeArrows()
{
   #if JUCE_WINDOWS
    auto* list = arrowKeys.list.getComponent(); if (arrowKeys.keys != nullptr || list == nullptr || ! list->isShowing() || list->getPeer() == nullptr) return;
    arrowKeys.window = static_cast<HWND> (list->getPeer()->getNativeHandle());
    const auto module = static_cast<HINSTANCE> (juce::Process::getCurrentModuleInstanceHandle()); const auto thread = GetCurrentThreadId();
    arrowKeys.keys = SetWindowsHookExW (WH_KEYBOARD, keyHook, module, thread); arrowKeys.messages = SetWindowsHookExW (WH_GETMESSAGE, messageHook, module, thread);
   #endif
}
void HostKeys::arrows (juce::Component& list, std::function<void (int)> move) { pauseArrows(); arrowKeys.list = &list; arrowKeys.move = std::move (move); resumeArrows(); }
void HostKeys::pauseArrows()
{
   #if JUCE_WINDOWS
    for (auto* h : { &arrowKeys.keys, &arrowKeys.messages }) if (*h != nullptr) { UnhookWindowsHookEx (*h); *h = nullptr; }
   #endif
}
void HostKeys::clicked (const juce::MouseEvent& e)
{
    resumeArrows();
    auto* box = dynamic_cast<juce::TextEditor*> (e.eventComponent); if (box == nullptr && e.eventComponent != nullptr) box = e.eventComponent->findParentComponentOfClass<juce::TextEditor>();
    if (box == nullptr) stop(); else if (box->isEnabled() && ! box->isReadOnly() && ! typingIn (box)) { start (*box); session.fresh = ! e.mods.isPopupMenu(); }
}
void HostKeys::released (const juce::MouseEvent& e)
{
    if (std::exchange (session.fresh, false) && typing() && ! e.mouseWasDraggedSinceMouseDown()) session.box->selectAll();
}

void HostKeys::tick (juce::Component& editor)
{
    if (arrowKeys.list == nullptr || ! arrowKeys.list->isShowing()) pauseArrows();
    if (auto* box = session.box.getComponent(); session.active && (box == nullptr || editor.isParentOf (box)))
    {
        if (box == nullptr || ! box->isShowing() || (! underTest && ! juce::Process::isForegroundProcess())) stop();
        // JUCE draws a selection at half strength without the focus, which a host may keep. Make up for that, or Ctrl+A seems to do nothing.
        else if (const auto c = box->getLookAndFeel().findColour (juce::TextEditor::highlightColourId); box->findColour (juce::TextEditor::highlightColourId) != (box->hasKeyboardFocus (true) ? c : c.withMultipliedAlpha (2.0f)))
            box->setColour (juce::TextEditor::highlightColourId, box->hasKeyboardFocus (true) ? c : c.withMultipliedAlpha (2.0f));
        // Focus only draws the caret and selects text nicely. Ask a few times, then let the host have it: typing works either way.
        else if (! box->hasKeyboardFocus (true) && session.grabs < 3 && juce::Component::getCurrentlyModalComponent() == nullptr) { ++session.grabs; box->grabKeyboardFocus(); }
    }
   #if JUCE_WINDOWS
    auto* peer = editor.getPeer(); if (peer == nullptr) return;
    const auto self = static_cast<HWND> (peer->getNativeHandle()), parent = GetAncestor (self, GA_PARENT), focus = GetFocus();
    if (! embedded (self)) return;
    if (focus != self)
    {
        if (focus != nullptr && IsChild (focus, self)) last = focus; // only windows around us, never some other text box of the host
        return;
    }
    if (typing() || juce::Component::getCurrentlyModalComponent() != nullptr || (! underTest && juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())) return;
    const auto before = static_cast<HWND> (last);
    SetFocus (before != nullptr && IsWindow (before) && IsChild (before, self) ? before : parent);
   #else
    juce::ignoreUnused (editor, last);
   #endif
}
}
