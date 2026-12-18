/** @file Input.h
 *  @brief The pure parts of the input (docs/PLAN_1.4.md section 6), without raylib's functions: the size of touch
 *         targets and which target a touch beside the boxes means, the momentum of scrolled lists, the keys of the
 *         table, and the scripts of the automatic runs (--pad, --keys, --taps in main.cpp).
 *
 *  Only raylib's header is needed, for the numbers of the keys. The tests (tests/test_input.cpp) run all of it without
 *  a window.
 *
 *  @author DokoCount
 */
#pragma once

#include "app/Focus.h"

#include <cmath>
#include <string>
#include <vector>

namespace app
{

/** @name Touch targets
 *  The rule: a target is at least 48 dp (Material) on the narrowest phone, 360 dp across the canvas' short side of 720
 *  units: 0.5 dp a unit, so 96 units. The visible element may be smaller (the plan's 64 in portrait, 56 high in
 *  landscape); a touch up to TouchSlop beside it still hits it (the nearest target when several are that close), so an
 *  element of 48 units has a hit area of 96 where its neighbours leave the room. On the Steam Deck (7", 1280 x 800,
 *  0.74 dp a unit) 48 dp are 65 units: 48 units and the slop are enough there anyway.
 *  @{ */
constexpr float MinTouchDp       = 48.0f;                                ///< the least size of a target, in dp
constexpr float NarrowPhoneDp    = 360.0f;                               ///< the short side of the narrowest phone
constexpr float MinTouchUnits    = MinTouchDp * 720.0f / NarrowPhoneDp;  ///< that in canvas units (96)
constexpr float TouchSlop        = 24.0f;                                ///< how far beside a box a touch still hits it
constexpr float MinVisibleTarget = MinTouchUnits - 2.0f * TouchSlop;     ///< the least visible side of a target (48)
constexpr float DragSlop         = 14.0f;  ///< how far the pointer may move before a press becomes a drag (no tap)
constexpr double LongPress       = 0.4;    ///< seconds a press must rest for a long press (the card enlarged)
constexpr double StickRepeat     = 0.22;   ///< seconds between the focus' steps while the stick is held (start value)
constexpr float  SwipeMin        = 80.0f;  ///< how far a drag must go sideways to turn a page (the first start's)
/** @} */

/** @brief Whether a drag turns a page (the first start's pages): far enough sideways and clearly more sideways than
 *         up or down.
 *  @param[in] dx the drag's way to the right, in canvas units
 *  @param[in] dy its way down
 *  @return 1 for the next page (a drag to the left), -1 for the page before (to the right), 0 for none
 */
inline int swipeOf( float dx, float dy )
{
    if ( std::fabs( dx ) < SwipeMin || std::fabs( dx ) < 1.5f * std::fabs( dy ) )
        return 0;
    return dx < 0.0f ? 1 : -1;
}

/** @brief Whether a target of this size is large enough for a finger (with the slop around it).
 *  @param[in] w its width in canvas units
 *  @param[in] h its height in canvas units
 *  @return true when both sides with the slop on both edges reach MinTouchUnits
 */
inline bool touchable( float w, float h )
{
    return w + 2.0f * TouchSlop >= MinTouchUnits && h + 2.0f * TouchSlop >= MinTouchUnits;
}

/** @brief The box a touch means: the one it lies in, else the nearest whose edge lies within the slop.
 *  @param[in] boxes the targets of the frame shown (cards included)
 *  @param[in] x the touch's x
 *  @param[in] y the touch's y
 *  @param[in] slop how far beside a box a touch still counts
 *  @return the box, -1 for none
 */
int touchTarget( const std::vector<FocusBoxT> &boxes, float x, float y, float slop );

/** @name Momentum scrolling
 *  A list let go while it moves glides on and slows down (Friction a second); pulled past an end it gives only half
 *  (Rubber) and at most Overshoot, and springs back once let go.
 *  @{ */
constexpr float Friction   = 3.2f;   ///< how fast the glide slows, per second (exponential)
constexpr float Spring     = 14.0f;  ///< how fast an overshoot springs back, per second (exponential)
constexpr float Rubber     = 0.45f;  ///< how much of a pull past an end moves the list
constexpr float Overshoot  = 90.0f;  ///< the farthest past an end, in canvas units
constexpr float StopSpeed  = 6.0f;   ///< below this speed (units a second) the glide stops
constexpr float StopOnTap  = 40.0f;  ///< a press on a list gliding faster than this only stops it (no tap)
/** @} */

/** @brief A drag moves a list: the finger's way, resisted past the ends.
 *  @param[in] offset how far it is scrolled (0 at the top, negative further down)
 *  @param[in] least the lowest offset in range (0 or less)
 *  @param[in] delta the finger's way this frame (down is positive)
 *  @return the new offset, at most Overshoot past an end
 */
float dragScroll( float offset, float least, float delta );

/** @brief A list not held glides on and springs back from past its ends.
 *  @param[in] offset how far it is scrolled
 *  @param[in] least the lowest offset in range
 *  @param[in,out] velocity its speed in units a second (down positive); slowed, 0 once it rests
 *  @param[in] dt the frame's seconds
 *  @return the new offset
 */
float glideScroll( float offset, float least, float &velocity, float dt );

/** @brief The speed a list takes from a drag: the frame's way over its time, smoothed with the speed before.
 *  @param[in] velocity the speed so far
 *  @param[in] delta the way this frame
 *  @param[in] dt the frame's seconds
 *  @return the new speed
 */
float dragVelocity( float velocity, float delta, float dt );

/** @name The keys of the table
 *  @{ */

/** @brief The card of the hand a key chooses: 1 to 9 and 0 the first ten, Q and W the eleventh and twelfth.
 *  @param[in] key the key (raylib's KeyboardKey; the number pad's digits too)
 *  @return 0 to 11, -1 for another key
 */
int handKeyIndex( int key );

/** What a letter does at the table. */
enum class TableKeyE
{
    NONE, ///< nothing
    TIP,  ///< T: the tip
    CRIB, ///< S: the Spickzettel on and off
    UNDO, ///< Z or Backspace: take the last card back
    CALL, ///< A: the announcement allowed now (after asking)
    NEXT  ///< N: the next game (on the result)
};

/** @brief What a key does at the table.
 *  @param[in] key the key
 *  @return its meaning
 */
TableKeyE tableKey( int key );

/** @} */

/** @name The scripts of the automatic runs
 *  @{ */

/** @brief Whether a character is a step of the gamepad's script (--pad): u d l r the D-pad, less and greater signs
 *         L1 and R1, [ and ] L2 and R2, a b x y the face buttons, v View (Select), s Start, a dot one step of nothing.
 *  @param[in] c the character
 *  @return true then
 */
bool padStep( char c );

/** One step of the keyboard's script (--keys): a key with its modifiers, or a wait. */
struct KeyStepT
{
    int  m_key   = 0;     ///< the key (raylib's KeyboardKey), 0 for a wait
    int  m_char  = 0;     ///< the character it types (digits, letters), 0 for none
    bool m_ctrl  = false; ///< with Ctrl
    bool m_shift = false; ///< with Shift
    bool m_alt   = false; ///< with Alt
};

/** @brief Reads the keyboard's script: tokens separated by commas or spaces, each one step (every third frame):
 *         0 to 9, a to z, enter, space, esc, back (Android's back key), bksp, tab, up, down, left, right, pgup, pgdn,
 *         f11, a dot for a wait; prefixes ctrl+, shift+, alt+ (also together, ctrl+shift+tab).
 *  @param[in] script the script
 *  @param[out] steps the steps
 *  @return the first token not understood, empty when all were
 */
std::string parseKeyScript( const std::string &script, std::vector<KeyStepT> &steps );

/** What a step of the pointer's script does. */
enum class PointerE
{
    TAP,   ///< press and release at a point (two frames down, then up)
    DRAG,  ///< press at a point, move to another over frames, release there
    HOLD,  ///< press at a point and keep it down for frames, then release
    WHEEL, ///< turn the wheel at a point for one frame
    RIGHT, ///< a right click at a point (one frame)
    WAIT   ///< frames with the pointer up
};

/** One step of the pointer's script (--taps). */
struct PointerStepT
{
    PointerE m_kind   = PointerE::WAIT; ///< what it does
    float    m_x0     = 0.0f;           ///< where it starts (canvas units)
    float    m_y0     = 0.0f;           ///< and its y
    float    m_x1     = 0.0f;           ///< where a drag ends
    float    m_y1     = 0.0f;           ///< and its y
    int      m_frames = 1;              ///< how long it takes, its release frame included
    float    m_wheel  = 0.0f;           ///< WHEEL: the ticks (negative scrolls down)
};

/** @brief Reads the pointer's script: steps separated by semicolons or spaces, in canvas units:
 *         t:x,y (tap), d:x0,y0,x1,y1,n (drag over n frames), h:x,y,n (hold n frames), w:x,y,ticks (wheel),
 *         r:x,y (right click), p:n (n frames up); a first step "mouse" makes it the mouse, else it is a finger.
 *  @param[in] script the script
 *  @param[out] steps the steps
 *  @param[out] mouse whether it plays the mouse
 *  @return the first step not understood, empty when all were
 */
std::string parsePointerScript( const std::string &script, std::vector<PointerStepT> &steps, bool &mouse );

/** @brief The frames a pointer's script takes.
 *  @param[in] steps the steps
 *  @return their frames together
 */
long pointerScriptLength( const std::vector<PointerStepT> &steps );

/** The pointer as a script has it in a frame. */
struct PointerStateT
{
    bool  m_active = false; ///< the script still runs (else the real pointer counts)
    float m_x      = 0.0f;  ///< where it is
    float m_y      = 0.0f;  ///< and its y
    bool  m_down   = false; ///< the button or finger is down
    float m_wheel  = 0.0f;  ///< the wheel's ticks this frame
    bool  m_right  = false; ///< a right click this frame
};

/** @brief The pointer of a script in a frame.
 *  @param[in] steps the steps
 *  @param[in] frame the frames since the script began (0 the first)
 *  @return the state; inactive before 0 and after the last step
 */
PointerStateT pointerAt( const std::vector<PointerStepT> &steps, long frame );

/** @} */

} // namespace app
