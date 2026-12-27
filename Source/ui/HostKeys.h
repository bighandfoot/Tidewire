#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
namespace ui
{
// Computer-key playing belongs to the host: FL Studio turns typed letters into notes for the selected channel, records them, and
// has its own shortcuts. So the host has the keyboard, except from a click into a text box until the typing ends.
//
// Typing does not rely on keyboard focus. A host may take the focus straight back, or read keys before any window gets them.
// While a box is active inside a host window, its keys are picked up at the head of the message queue and put into the box.
class HostKeys
{
public:
    ~HostKeys() { stop(); pauseArrows(); }
    void tick (juce::Component& editor); // call at frame rate
    static bool typing();                // a text box is active
    static bool typingIn (const juce::Component*);
    static void start (juce::TextEditor&, std::function<void()> ended = {}); // ended runs once, however the typing ends
    static void stop();
    // While the list is on screen, the up and down keys go to it (-1 or 1), also during typing. A click in another window or a
    // function key gives them back to the host; the next click in the editor takes them again.
    static void arrows (juce::Component& list, std::function<void (int)> move);
    static void pauseArrows();
    // Tests run beside someone using the computer: their window is never in front, and that person's Shift, Ctrl and mouse are not theirs.
    static inline bool underTest = false, testHoldsKeys = false; // the second: Shift and Ctrl are set by the test itself
    static void clicked (const juce::MouseEvent&); // every click in the editor: into a box starts typing, anywhere else ends it
    static void released (const juce::MouseEvent&); // coming back to a box selects its old text, ready to be replaced or deleted
private:
    void* last = nullptr; // the host window that had the keyboard before us
};
}
