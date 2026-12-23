/** @file Ui.h
 *  @brief What the screens share: the virtual canvas, texts, the font, card pictures, buttons and sounds.
 *
 *  Everything is drawn on a canvas (Canvas.h) that is then shown in the window: 1280 x 720 to 800 on a wide window,
 *  720 x 1280 otherwise (beginFrame( CanvasE::LANDSCAPE )); each screen draws into the rectangles its layout gives for
 *  the canvas of the frame (Layout.h). The canvas texture has about twice the window's pixels and is reduced when
 *  shown (smooth edges and text). The felt with its lamp light is drawn over the whole window, so it fills the bars
 *  beside the canvas without an edge. Touch and mouse are mapped back onto the canvas. A gamepad moves a focus between
 *  everything that can be tapped (D-pad or left stick, Focus.h), A taps it, B goes back, the shoulder buttons go
 *  along the hand (Steam Deck), the triggers scroll a page. The arrow keys move the same focus, Tab and Shift+Tab go
 *  round it in reading order, Enter and Space tap it, or the screen's main action while the focus is hidden. The focus
 *  shows once the gamepad or those keys are used (on the Steam Deck from the start) and hides again on touch, the mouse
 *  or typing. A touch beside the boxes still hits the nearest within TouchSlop (Input.h); a press resting 0.4 s is a
 *  long press, a press that moves a drag (neither is a tap); lists glide on with momentum and spring back at their
 *  ends. The pointer, the keys and the gamepad can also come from scripts (automatic runs). Ui remembers the kind of
 *  input used last (input()); hover effects and the hint line follow it.
 *
 *  @author DokoCount
 */
#pragma once

#include "app/Audio.h"
#include "app/Canvas.h"
#include "app/IconAtlas.h"
#include "app/Input.h"
#include "app/Theme.h"

#include "doko_core/Card.h"

#include "raylib.h"

#include <map>
#include <string>
#include <vector>

namespace app
{

constexpr float CardRatio = 91.0f / 59.0f; ///< height over width of a Doppelkopf card

/** The colours of the screens of 1.3, now names for the palette of Theme.h. */
namespace colours
{
constexpr Color Felt     = theme::FeltMid;  ///< the table
constexpr Color FeltDark = theme::FeltDeep; ///< medals and badges on the table
constexpr Color Paper    = theme::Paper;    ///< fields, rows and slips of paper
constexpr Color Ink      = theme::Ink;      ///< text on paper
constexpr Color Light    = theme::Cream;    ///< text on the felt
constexpr Color Soft     = theme::Soft;     ///< secondary text on the felt
constexpr Color Gold     = theme::Gold;     ///< highlights; a button of this colour is the main action
constexpr Color Good     = theme::Mint;     ///< right
constexpr Color Bad      = theme::Amber;    ///< wrong (amber, not red: no punishment)
constexpr Color Amber    = theme::Amber;    ///< a gentle "not quite" in the lessons' feedback
constexpr Color Panel    = theme::Glass;    ///< the translucent ground of a panel on the felt
} // namespace colours

/** The font of a text (docs/PLAN_1.4.md section 3). */
enum class FontE
{
    TEXT,     ///< Barlow Regular: running text (the default)
    MEDIUM,   ///< Barlow Medium: list entries, numbers on keys
    SEMIBOLD, ///< Barlow SemiBold: buttons, names, small headings
    TITLE     ///< Fraunces SemiBold: titles and headings
};

/** The rank of a pill button. */
enum class PillE
{
    PRIMARY,  ///< the main action: gold, dark text, a soft shadow; at most one a screen
    SECONDARY ///< glass with a fine light rim, cream text
};

/** The look of a chip. */
enum class ChipE
{
    NEUTRAL, ///< glass, cream text
    GOLDEN,  ///< gold tint: streaks, announcements (GOLD is a colour of raylib)
    MINT,    ///< right
    AMBER    ///< not quite
};

/** The ground of a glass panel. */
enum class GlassE
{
    PLAIN,   ///< white at 6.5 % with a fine rim
    HIGH,    ///< white at 11 % (raised, e.g. an answer field's frame)
    GOLDEN,  ///< a gold tint fading to glass from the top left (the recommendation)
    FLOATING ///< plain glass with a soft shadow beneath (over cards or the table)
};

/** A part of the segmented progress band of a lesson. */
enum class BandE
{
    OPEN,    ///< still to come
    RIGHT,   ///< answered right (mint)
    CLOSE,   ///< answered not quite (amber)
    CURRENT  ///< the task now (gold)
};

/** The kind of input used last; hover effects, the focus ring and the hint line follow it. */
enum class InputE
{
    TOUCH,    ///< a finger (Android)
    MOUSE,    ///< the mouse
    KEYBOARD, ///< a key
    PAD       ///< a gamepad (from the start on the Steam Deck)
};

/** A gamepad button in the hint line. */
enum class PadE
{
    A,     ///< the lower face button (green)
    B,     ///< the right face button (red)
    X,     ///< the left face button (blue)
    Y,     ///< the upper face button (yellow)
    L1,    ///< the left shoulder button
    R1,    ///< the right shoulder button
    L2,    ///< the left trigger
    R2,    ///< the right trigger
    START, ///< the Start (Menu) button
    SELECT ///< the Select (View) button
};

/** An entry of the hint line: the gamepad's glyphs or the key caps, then a word. */
struct HintT
{
    std::vector<PadE>        m_pads; ///< the gamepad's buttons (shown after a gamepad was used)
    std::vector<std::string> m_keys; ///< the keys' caps, e.g. "Enter" (shown after the keyboard was used)
    std::string              m_word; ///< what they do
};

/** The four suits, for drawn pips (celebrations, emblems). */
enum class PipE
{
    CLUBS,    ///< Kreuz
    SPADES,   ///< Pik
    HEARTS,   ///< Herz
    DIAMONDS  ///< Karo
};

/** How a text is placed against its point. */
enum class AlignE
{
    LEFT,   ///< the point is the text's left edge
    CENTRE, ///< the point is its middle
    RIGHT   ///< the point is its right edge
};

/** What a box handed to Ui::tapped() is for the gamepad. */
enum class TargetE
{
    BUTTON, ///< a button or anything else to tap: the focus goes there and is drawn round it
    CARD,   ///< a card of the hand that may be played: the focus goes along the hand, the hand shows it itself
    HIDDEN, ///< scrolled out of view: the focus may go there (the screen then scrolls), the pointer cannot tap it
    NONE    ///< for the pointer only (cards that may not be played): the focus does not go there
};

/** The shared parts of the screens. */
class Ui
{
public:
    /** @brief Loads the font, the texts, the cards and the sounds.
     *  @param[in] sound open the sound device
     *  @param[in] log write the music's and the voices' decisions to stderr (automatic runs)
     */
    void load( bool sound, bool log = false );

    /** @brief Frees everything loaded. */
    void unload();

    /** @brief Fits the canvas to the window and reads the input; call at the start of each frame.
     *  @param[in] wanted LANDSCAPE: 1280 x 720 to 800 on a wide window, 720 x 1280 otherwise; PORTRAIT: always
     *             720 x 1280
     */
    void beginFrame( CanvasE wanted );

    /** @brief The canvas of this frame.
     *  @return PORTRAIT or LANDSCAPE
     */
    CanvasE layer() const { return m_fit.m_layer; }

    /** @brief The canvas of this frame with its size and place in the window.
     *  @return the fit
     */
    const CanvasFitT &fit() const { return m_fit; }

    /** @brief The width of this frame's canvas.
     *  @return 720 or 1280
     */
    float canvasWidth() const { return m_fit.m_w; }

    /** @brief The height of this frame's canvas.
     *  @return 1280, or 720 to 800 in landscape
     */
    float canvasHeight() const { return m_fit.m_h; }

    /** @brief The kind of input used last.
     *  @return touch, mouse, keyboard or gamepad
     */
    InputE input() const { return m_input; }

    /** @brief Starts drawing onto the canvas. */
    void beginCanvas();

    /** @brief Ends drawing onto the canvas (draws the gamepad's focus). */
    void endCanvas();

    /** @brief Shows the canvas in the window (inside BeginDrawing). */
    void present() const;

    /** @brief Limits drawing to a part of the canvas (for scrolling lists).
     *  @param[in] area the part, in canvas units
     */
    void clip( Rectangle area ) const;

    /** @brief Window pixels per canvas unit.
     *  @return the scale
     */
    float scale() const { return m_scale; }

    /** @brief Whether back is asked for this frame: Esc, the phone's back key, the gamepad's B, a right click (also
     *         while the screen is blocked: the dialogs need it).
     *  @return true then
     */
    bool backRequested() const;

    /** @brief Whether the gamepad's Start button was pressed this frame (also while blocked).
     *  @return true then
     */
    bool startPressed() const;

    /** @brief Whether a key was pressed this frame (the keyboard or the script of it); Enter does not count while Alt
     *         is held (Alt+Enter is fullscreen). Nothing while the screen is blocked.
     *  @param[in] key the key (raylib's KeyboardKey)
     *  @return true then
     */
    bool key( int key ) const;

    /** @brief Whether a key was pressed this frame, also while the screen is blocked (the dialogs, fullscreen).
     *  @param[in] key the key
     *  @return true then
     */
    bool keyRaw( int key ) const;

    /** @brief Whether F11 or Alt+Enter was pressed this frame (fullscreen; Enter then counts for nothing else).
     *  @return true then
     */
    bool fullscreenKey() const;

    /** @brief The characters typed this frame (digits and letters; none while Ctrl or Alt is held or blocked).
     *  @return them
     */
    const std::string &typed() const { return m_blocked ? m_none : m_typed; }

    /** @brief The characters typed this frame for a text, in UTF-8 with umlauts and blanks. A screen that asks for them
     *         takes text: Space is a character there and taps nothing, and typing hides the focus.
     *  @return them
     */
    const std::string &letters() const
    {
        m_textEntry = true;
        return m_blocked ? m_none : m_letters;
    }

    /** @brief Whether Ctrl is held (the keyboard or the script).
     *  @return true then
     */
    bool ctrl() const { return m_ctrl; }

    /** @brief Whether Alt is held.
     *  @return true then
     */
    bool alt() const { return m_alt; }

    /** @brief Blocks the screen's input (a dialog lies over it): taps, keys, the gamepad's buttons are not seen, and no
     *         box becomes a place for the focus, until it is unblocked.
     *  @param[in] on true to block
     */
    void setBlocked( bool on ) { m_blocked = on; }

    /** @brief Whether the screen's input is blocked.
     *  @return true then
     */
    bool blocked() const { return m_blocked; }

    /** @brief The next box handed to tapped() is the screen's main action: Enter and Space tap it while the focus is
     *         hidden (pill() does this for a primary pill by itself). */
    void markPrimary() const { m_primaryNext = true; }

    /** @brief The next primary pill is no main action for Enter and Space (the announcement at the table: Enter
     *         must not announce by mistake). */
    void notPrimary() const { m_primarySkip = true; }

    /** @brief Moves the focus to a box handed to tapped() this frame (from the next frame on) and shows it: a card
     *         chosen by its key.
     *  @param[in] box the box as handed to tapped()
     */
    void requestFocus( Rectangle box ) const
    {
        m_wantFocus    = box;
        m_wantFocusSet = true;
    }

    /** @brief Forgets the focus: the next frame places it anew (the preferred box, the hand's first card, the main
     *         action, the box at the top left). For a new screen or page. */
    void resetFocus()
    {
        m_focus   = { -1, -1, 0, 0 };
        m_focusAt = -1;
    }

    /** @brief Whether the focus shows (after the gamepad or the keys that move it).
     *  @return true then
     */
    bool focusShown() const { return m_padUsed; }

    /** @brief Whether the pointer (finger or mouse button) is down.
     *  @return true then
     */
    bool pointerDown() const { return !m_blocked && m_ptrDown; }

    /** @brief Whether the pointer went down this frame.
     *  @return true then
     */
    bool pointerPressed() const { return !m_blocked && m_ptrPressed; }

    /** @brief Whether the pointer went up this frame (a tap, the end of a drag or of a long press).
     *  @return true then
     */
    bool pointerReleased() const { return !m_blocked && m_ptrReleased; }

    /** @brief Where the pointer went down last.
     *  @return the point on the canvas
     */
    Vector2 pressPoint() const { return m_pressAtPointer; }

    /** @brief Whether the pointer is held down without moving since LongPress seconds (a long press).
     *  @return true then
     */
    bool held() const;

    /** @brief A screen shows something for the long press (the card enlarged): the release is then no tap. */
    void claimHold() const { m_holdClaimed = true; }

    /** @brief Whether this runs on the Steam Deck (Steam sets SteamDeck=1).
     *  @return true then
     */
    bool deck() const { return m_deck; }

    /** @brief Runs on a fixed time step (automatic runs): the frame time is 1/60 s, whatever the clock says.
     *  @param[in] on true for the fixed step
     */
    void setFixedStep( bool on ) { m_fixedStep = on; }

    /** @brief A shoulder button pressed this frame (the gamepad or the autoplay's script of it): L1 goes left, R1
     *         right; the hand's cards and the areas of the home screen follow it.
     *  @return -1 for L1, 1 for R1, 0 for none
     */
    int shoulder() const { return m_blocked ? 0 : m_shoulder; }

    /** @brief Whether a button of the gamepad was pressed this frame (the gamepad or its script; nothing while
     *         blocked): the screens' own buttons X, Y, Select, the triggers.
     *  @param[in] pad the button
     *  @return true then
     */
    bool padPressed( PadE pad ) const;

    /** @brief Starts a part of the canvas that scrolls (a page or a list): the mouse wheel and dragging move it, a box
     *         tapped inside is only hit where it shows, a box out of view is still reached by the gamepad's focus (the
     *         part then scrolls to it, endScroll()). Draw its content shifted by offset; end it with endScroll().
     *  @param[in] view the part of the canvas it shows
     *  @param[in] content the height of its content (from the last frame is good enough)
     *  @param[in,out] offset how far it is scrolled: 0 at the top, negative further down; kept in range
     */
    void beginScroll( Rectangle view, float content, float &offset );

    /** @brief Ends the part begun by beginScroll(): the drawing is no longer clipped, and when the gamepad's focus lies
     *         on a box of it that is not fully in view, it scrolls so that the box shows.
     *  @param[in,out] offset how far it is scrolled
     */
    void endScroll( float &offset );

    /** @brief Whether the pointer has moved since it was pressed (a drag): its release is no tap.
     *  @return true then
     */
    bool dragged() const { return m_dragged; }

    /** @brief Moves the gamepad's focus as if the gamepad had been used, for pictures of the autoplay: one step every
     *         third frame.
     *  @param[in] moves u, d, l, r (the D-pad), the shoulder buttons as less and greater signs, [ and ] the triggers,
     *             a, b, x, y the face buttons, v View (Select), s Start, a dot for a step of nothing (padStep())
     *  @param[in] from the frame of the first step
     */
    void setPadScript( const std::string &moves, long from )
    {
        m_padScript     = moves;
        m_padScriptFrom = from;
    }

    /** @brief Presses keys as if the keyboard had been used (automatic runs): one step every third frame.
     *  @param[in] steps the steps (parseKeyScript())
     *  @param[in] from the frame of the first step
     */
    void setKeyScript( const std::vector<KeyStepT> &steps, long from )
    {
        m_keyScript     = steps;
        m_keyScriptFrom = from;
    }

    /** @brief Moves the pointer as a script says (automatic runs): taps, drags, long presses, the wheel.
     *  @param[in] steps the steps (parsePointerScript())
     *  @param[in] mouse whether it is the mouse (else a finger)
     *  @param[in] from the frame of the first step
     */
    void setPointerScript( const std::vector<PointerStepT> &steps, bool mouse, long from )
    {
        m_tapScript     = steps;
        m_tapMouse      = mouse;
        m_tapScriptFrom = from;
    }

    /** @brief The pointer on the canvas.
     *  @return its position
     */
    Vector2 pointer() const;

    /** @brief Whether the pointer was released this frame (a tap or a click) or the gamepad tapped.
     *  @return true on release
     */
    bool released() const { return !m_blocked && ( m_ptrReleased || m_padTap ); }

    /** @brief A text by its key, with {0}, {1} replaced.
     *  @param[in] key the key in assets/text/de.txt
     *  @param[in] args the values
     *  @return the text, or the key itself when it is missing
     */
    std::string text( const std::string &key, const std::vector<std::string> &args = {} ) const;

    /** @brief Draws a text.
     *  @param[in] text the text
     *  @param[in] x where
     *  @param[in] y its top
     *  @param[in] size its height
     *  @param[in] colour its colour
     *  @param[in] align how x is meant
     *  @param[in] font the font (Barlow Regular unless said)
     *  @param[in] spacing extra space between letters, in canvas units (small headings in capitals)
     */
    void draw( const std::string &text, float x, float y, float size, Color colour, AlignE align = AlignE::LEFT,
               FontE font = FontE::TEXT, float spacing = 0.0f ) const;

    /** @brief Draws a text broken into lines inside a width.
     *  @param[in] text the text
     *  @param[in] x the left edge (or the middle when centred)
     *  @param[in] y the top
     *  @param[in] width the width
     *  @param[in] size the height of a line
     *  @param[in] colour the colour
     *  @param[in] align how x is meant
     *  @param[in] font the font
     *  @return the height used
     */
    float drawWrapped( const std::string &text, float x, float y, float width, float size, Color colour,
                       AlignE align = AlignE::LEFT, FontE font = FontE::TEXT ) const;

    /** @brief The width of a text.
     *  @param[in] text the text
     *  @param[in] size its height
     *  @param[in] font the font
     *  @param[in] spacing extra space between letters
     *  @return the width on the canvas
     */
    float width( const std::string &text, float size, FontE font = FontE::TEXT, float spacing = 0.0f ) const;

    /** @brief The height drawWrapped() would use, without drawing.
     *  @param[in] text the text
     *  @param[in] width the width
     *  @param[in] size the height of a line
     *  @param[in] font the font
     *  @return the height
     */
    float measureWrapped( const std::string &text, float width, float size, FontE font = FontE::TEXT ) const;

    /** @brief The largest size up to a wish at which a text fits a width (shrink to fit).
     *  @param[in] text the text
     *  @param[in] size the size wished for
     *  @param[in] room the width there is
     *  @param[in] font the font
     *  @return the size, at most size
     */
    float fitted( const std::string &text, float size, float room, FontE font = FontE::TEXT ) const;

    /** @brief A small heading in capitals with wide letters (section headings: "FARBEN", "LEHRGÄNGE").
     *  @param[in] text the heading (written as it is; the text files hold it in capitals)
     *  @param[in] x the left edge
     *  @param[in] y the top
     *  @param[in] size its height (13 to 16)
     *  @param[in] colour its colour (theme::Mute, or theme::GoldText over a recommendation)
     */
    void heading( const std::string &text, float x, float y, float size = 15.0f, Color colour = theme::Mute ) const;

    /** @brief Draws an icon of the atlas, tinted.
     *  @param[in] icon the icon (nothing for IconE::NONE)
     *  @param[in] centre where its middle goes
     *  @param[in] size its width and height
     *  @param[in] tint its colour
     */
    void icon( IconE icon, Vector2 centre, float size, Color tint ) const;

    /** @brief Draws a soft shadow under a rounded box (the precomputed nine-patch texture).
     *  @param[in] box the box that casts it
     *  @param[in] radius the box's corner radius
     *  @param[in] blur how far the shadow spreads beyond the edge
     *  @param[in] alpha how dark, 0 to 1
     *  @param[in] dy how far it falls below the box
     *  @param[in] colour its colour (black; a colour for a glow)
     */
    void shadow( Rectangle box, float radius, float blur = 18.0f, float alpha = 0.28f, float dy = 6.0f,
                 Color colour = BLACK ) const;

    /** @brief Fills a rounded box with a gradient (smooth corners, any radius up to a pill).
     *  @param[in] box the box
     *  @param[in] radius the corner radius (clamped to half the shorter side)
     *  @param[in] from the colour at the top (or top left)
     *  @param[in] to the colour at the bottom (or bottom right)
     *  @param[in] diagonal from the top left to the bottom right instead of top to bottom
     */
    void fillRounded( Rectangle box, float radius, Color from, Color to, bool diagonal = false ) const;

    /** @brief Draws a glass panel: translucent, corners of 22, a fine light rim; the felt shows through.
     *  @param[in] box where
     *  @param[in] radius the corner radius
     *  @param[in] kind its ground
     */
    void glass( Rectangle box, float radius = 22.0f, GlassE kind = GlassE::PLAIN ) const;

    /** @brief A pill button (fully round ends) with an optional leading icon: drawn, true when tapped this frame.
     *  @param[in] box where (56 high in landscape, 64 in portrait)
     *  @param[in] label its text
     *  @param[in] rank PRIMARY (gold, at most one a screen) or SECONDARY (glass)
     *  @param[in] icon the icon before the text, or IconE::NONE
     *  @param[in] enabled whether it reacts
     *  @param[in] size the text's height (0: from the height, 22 at 56)
     *  @return true when tapped
     */
    bool pill( Rectangle box, const std::string &label, PillE rank = PillE::SECONDARY, IconE icon = IconE::NONE,
               bool enabled = true, float size = 0.0f ) const;

    /** @brief A round tool button of glass with an icon and a small word below (Tipp, Zettel, Zurücknehmen).
     *  @param[in] centre the circle's middle
     *  @param[in] icon the icon
     *  @param[in] word the word below (empty for none)
     *  @param[in] on switched on (a gold tint: the crib sheet shown)
     *  @param[in] diameter the circle's size (56 to 60)
     *  @param[in] enabled whether it reacts
     *  @return true when tapped
     */
    bool toolButton( Vector2 centre, IconE icon, const std::string &word, bool on = false, float diameter = 60.0f,
                     bool enabled = true ) const;

    /** @brief A tile: glass with a gold icon, a title, a line below and a progress bar (courses, lessons).
     *  @param[in] box where
     *  @param[in] icon the icon (IconE::NONE: none)
     *  @param[in] title its title
     *  @param[in] sub the line below (empty for none)
     *  @param[in] progress the bar's share, 0 to 1 (below 0: no bar)
     *  @param[in] enabled whether it reacts (locked tiles are faint)
     *  @return true when tapped
     */
    bool tile( Rectangle box, IconE icon, const std::string &title, const std::string &sub, float progress = -1.0f,
               bool enabled = true ) const;

    /** @brief A card to tap: glass that brightens under the mouse and gives a little when pressed; the caller draws its
     *         content over it.
     *  @param[in] box where
     *  @param[in] radius its corner radius
     *  @param[in] kind its ground
     *  @param[in] enabled whether it reacts (else it is no place for the gamepad's focus either)
     *  @return true when tapped
     */
    bool card( Rectangle box, float radius = 22.0f, GlassE kind = GlassE::PLAIN, bool enabled = true ) const;

    /** @brief The next box handed to tapped() is where the gamepad's focus starts on this screen (instead of the hand's
     *         first card or the box at the top left), as long as the focus has not been placed yet. */
    void preferFocus() const { m_preferNext = true; }

    /** @brief The width chip() takes.
     *  @param[in] text the text
     *  @param[in] icon the icon or IconE::NONE
     *  @param[in] height the chip's height
     *  @return the width
     */
    float chipWidth( const std::string &text, IconE icon = IconE::NONE, float height = 34.0f ) const;

    /** @brief A chip: a small pill with an optional icon that shows a state ("Re angesagt", a streak, a badge).
     *  @param[in] x the left edge (the right edge for AlignE::RIGHT, the middle for CENTRE)
     *  @param[in] y the top
     *  @param[in] text the text
     *  @param[in] icon the icon or IconE::NONE
     *  @param[in] kind its colours
     *  @param[in] align how x is meant
     *  @param[in] height its height (34; 28 in tight places)
     *  @return its width
     */
    float chip( float x, float y, const std::string &text, IconE icon = IconE::NONE, ChipE kind = ChipE::NEUTRAL,
                AlignE align = AlignE::LEFT, float height = 34.0f ) const;

    /** @brief A progress ring with a text in the middle ("3/5").
     *  @param[in] centre the middle
     *  @param[in] radius the outer radius (46 at 92 across)
     *  @param[in] share how much of it is gold, 0 to 1
     *  @param[in] label the text in the middle
     */
    void progressRing( Vector2 centre, float radius, float share, const std::string &label ) const;

    /** @brief A progress bar: a rounded track with a gold part.
     *  @param[in] box where (8 high in tiles)
     *  @param[in] share the filled part, 0 to 1
     *  @param[in] colour the filled part's colour
     */
    void progressBar( Rectangle box, float share, Color colour = theme::Gold ) const;

    /** @brief The segmented progress band of a lesson: one short bar per task.
     *  @param[in] box where (8 high)
     *  @param[in] parts the tasks
     */
    void progressBand( Rectangle box, const std::vector<BandE> &parts ) const;

    /** @brief A round number key of glass (the keypad): drawn, true when tapped.
     *  @param[in] centre the middle
     *  @param[in] label the digit (empty when an icon is given)
     *  @param[in] icon an icon instead of a digit, or IconE::NONE
     *  @param[in] accent a gold tint (a key that does something special)
     *  @param[in] diameter its size (76)
     *  @param[in] enabled whether it reacts
     *  @return true when tapped
     */
    bool numberKey( Vector2 centre, const std::string &label, IconE icon = IconE::NONE, bool accent = false,
                    float diameter = 76.0f, bool enabled = true ) const;

    /** @brief The short soft glow of the feedback round a box: mint for right, amber for not quite; it swells and
     *         fades within 0.6 s.
     *  @param[in] box the box answered with
     *  @param[in] radius its corner radius
     *  @param[in] right right or not quite
     *  @param[in] age the seconds since the answer
     */
    void feedbackGlow( Rectangle box, float radius, bool right, float age ) const;

    /** @brief The hint line at the bottom of the canvas (40 high, dark): the gamepad's glyphs after a gamepad was
     *         used, the key caps after the keyboard was used, nothing after touch or the mouse.
     *  @param[in] hints the entries, left to right
     *  @param[in] left where the line starts (right of the navigation rail)
     *  @return the height it takes (0 when nothing is shown)
     */
    float hintLine( const std::vector<HintT> &hints, float left = 0.0f ) const;

    /** @brief Whether the hint line shows this frame (after the gamepad or the keyboard was used).
     *  @return true then
     */
    bool hintsShown() const { return m_input == InputE::PAD || m_input == InputE::KEYBOARD; }

    /** @brief A segmented choice: a dark track with one round segment per option, the chosen one tinted gold; drawn,
     *         and the option tapped this frame returned.
     *  @param[in] box where (48 high in a settings row)
     *  @param[in] options the options' words
     *  @param[in] current the option chosen now
     *  @param[in] enabled whether it reacts
     *  @return the option chosen after this frame (current when none was tapped)
     */
    int segmented( Rectangle box, const std::vector<std::string> &options, int current, bool enabled = true ) const;

    /** @brief Draws the glyph of a gamepad button: a coloured round letter, a lozenge for shoulder buttons.
     *  @param[in] pad the button
     *  @param[in] x its left edge
     *  @param[in] cy its vertical middle
     *  @param[in] size its height (26)
     *  @return its width
     */
    float padGlyph( PadE pad, float x, float cy, float size = 26.0f ) const;

    /** @brief Draws a key cap of the keyboard with its name.
     *  @param[in] key the name ("Enter", "Esc", "1")
     *  @param[in] x its left edge
     *  @param[in] cy its vertical middle
     *  @param[in] size its height (26)
     *  @return its width
     */
    float keyCap( const std::string &key, float x, float cy, float size = 26.0f ) const;

    /** @brief Draws the felt: the lamp light from the top middle to the dark rim, with a fine grain; the same
     *         texture lies under the whole window, so the canvas joins it without an edge.
     *  @param[in] alpha how opaque (below 1 for the fade between screens)
     */
    void drawBackground( float alpha = 1.0f ) const;

    /** @brief Draws a panel: glass (GlassE::PLAIN) with an optional heading in the title font.
     *  @param[in] box where
     *  @param[in] heading its heading (empty for none)
     *  @return where its content starts (below the heading)
     */
    float panel( Rectangle box, const std::string &heading = {} ) const;

    /** @brief The height a panel adds around its content (heading and margins).
     *  @param[in] heading whether it has a heading
     *  @return the height
     */
    static float panelExtra( bool heading ) { return heading ? 66.0f : 28.0f; }

    /** @brief Draws a suit's pip as a shape (the font has no suit signs).
     *  @param[in] pip the suit
     *  @param[in] centre where
     *  @param[in] size its height
     *  @param[in] colour its colour
     */
    void drawPip( PipE pip, Vector2 centre, float size, Color colour ) const;

    /** @brief The box tapped this frame, for the answer's flash.
     *  @param[out] box the box
     *  @return true when something was tapped this frame
     */
    bool tappedNow( Rectangle &box ) const;

    /** @brief Whether the pointer was released over a box, or the gamepad tapped it; the box becomes a place the
     *         gamepad's focus can go to.
     *  @param[in] box the box
     *  @param[in] kind what the box is for the gamepad
     *  @return true on a tap inside it
     */
    bool tapped( Rectangle box, TargetE kind = TargetE::BUTTON ) const;

    /** @brief Whether the box last handed to tapped() holds the gamepad's focus and the focus shows.
     *  @return true then
     */
    bool focused() const;

    /** @brief Draws a card.
     *  @param[in] card the card
     *  @param[in] box where; its height should be its width times CardRatio
     *  @param[in] tint the tint (WHITE for none)
     */
    void drawCard( doko::Card card, Rectangle box, Color tint = WHITE ) const;

    /** @brief Draws only a card's top left corner with its index (for strips of small cards).
     *  @param[in] card the card
     *  @param[in] box where the corner goes
     */
    void drawCorner( doko::Card card, Rectangle box ) const;

    /** @brief Turns what is drawn next about a point (the cards of a trick or a fan): until unturn(), drawing happens
     *         in coordinates whose origin is that point, turned by the angle. Nothing may be tapped in between.
     *  @param[in] centre the point on the canvas
     *  @param[in] degrees the angle, clockwise
     */
    void turn( Vector2 centre, float degrees ) const;

    /** @brief Ends what turn() began. */
    void unturn() const;

    /** @brief Draws a card's back.
     *  @param[in] box where
     */
    void drawBack( Rectangle box ) const;

    /** @brief Writes every effect that would sound, with its time, to stderr (a recording mixes them in later).
     *  @param[in] on true for on
     */
    void setLogEffects( bool on ) { m_logEffects = on; }

    /** @brief Plays the sound for a right answer. */
    void soundRight() const;

    /** @brief Plays the sound for a wrong answer. */
    void soundWrong() const;

    /** @brief Plays the sound of a card or trick being turned. */
    void soundCard() const;

    /** @brief Plays the rustle of the cards being dealt (about 1 s, in the rhythm of the deal's packets). */
    void soundDeal() const;

    /** @brief Plays the soft swish of a trick being taken in. */
    void soundCollect() const;

    /** @brief Plays a small chime: the own party has won a Fuchs, a Karlchen or a Doppelkopf. */
    void soundChime() const;

    /** @brief Plays two soft, short notes: somebody at the table says something (a speech bubble pops up). */
    void soundSay() const;

    /** @brief The music and the voices.
     *  @return the player
     */
    Audio &audio() { return m_music; }

    /** @brief Sets the loudness of the effects (the clicks, chimes and swishes; music and voices have their own).
     *  @param[in] level 0 (off) to VolumeLevels - 1 (loud)
     */
    void setVolume( int level );

    /** @brief The loudness.
     *  @return 0 (off) to VolumeLevels - 1
     */
    int volume() const { return m_volume; }

    static constexpr int VolumeLevels = 4; ///< off, quiet, middle, loud
    static constexpr int OwnBacks     = 2; ///< card backs drawn by the program (after the picture and its red twin)

    /** @brief Sets the look (PLAN 5 unlocks, PLAN 8 phase 14 accessibility).
     *  @param[in] felt the table colour, 0 to 2
     *  @param[in] back the card back: 0 the picture, 1 the same in red, 2 and 3 the program's own designs
     *  @param[in] textScale the size of running text, 1 to 1.4
     *  @param[in] bigIndex draw the corner index of the cards larger
     *  @param[in] fourColours the four-colour deck: Kreuz green, Karo orange
     */
    void setLook( int felt, int back, float textScale, bool bigIndex, bool fourColours );

    /** @brief A suit sign's colour on the dark ground, as the deck chosen has it.
     *  @param[in] pip the suit
     *  @return the colour
     */
    Color pipColour( PipE pip ) const;

    /** @brief The table's colour (the middle shade of the table cloth).
     *  @return it
     */
    Color felt() const;

    /** @brief The size factor of running text.
     *  @return 1 to 1.4
     */
    float textScale() const { return m_textScale; }

private:
    /** @brief Breaks a text into lines inside a width.
     *  @param[in] text the text
     *  @param[in] width the width
     *  @param[in] size the text's height
     *  @param[in] font the font
     *  @return the lines
     */
    std::vector<std::string> wrap( const std::string &text, float width, float size, FontE font ) const;

    /** @brief The atlas of a font for a size: the smallest of the sizes made (36, 54, 80, 120, 180 pixels) that is at
     *         least the size's pixels in the canvas texture; made the first time it is needed.
     *  @param[in] font the font
     *  @param[in] size the text's height in canvas units
     *  @return the atlas
     */
    const Font &fontFor( FontE font, float size ) const;

    /** How a button looks this frame: pressed, hovered. */
    struct PressT
    {
        float m_scale = 1.0f;  ///< 0.97 while pressed and 120 ms after a tap
        float m_dark  = 0.0f;  ///< how much darker, 0 to 1
        bool  m_hover = false; ///< the mouse is over it (only after the mouse was used)
    };

    /** @brief How a button looks this frame.
     *  @param[in] box the button
     *  @param[in] enabled whether it reacts
     *  @return its state
     */
    PressT pressOf( Rectangle box, bool enabled ) const;

    /** @brief Reads which kind of input was used this frame. */
    void readInput();

    /** @brief Reads the gamepad (or the autoplay's script of it) and moves the focus; the end of beginFrame(). */
    void readPad();

    /** @brief Makes the canvas texture fit this frame's canvas and detail (made anew when either changed). */
    void fitTexture();

    /** @brief Makes the felt anew when the window's size or the table cloth changed. */
    void fitFelt();

    /** @brief Draws the window's felt into the canvas where a band of the canvas lies in the window.
     *  @param[in] band the band of the canvas
     *  @param[in] at where its top left corner lies in the window
     *  @param[in] tint the felt's tint (its alpha fades it)
     */
    void feltUnder( Rectangle band, Vector2 at, Color tint ) const;

    static constexpr int FontRoles = 4; ///< the fonts of FontE
    static constexpr int FontSizes = 5; ///< the atlas sizes per font

    mutable Font                       m_fonts[ FontRoles ][ FontSizes ] = {}; ///< the atlases, made when needed
    unsigned char                     *m_fontData[ FontRoles ] = {};          ///< the fonts' files, read once
    int                                m_fontBytes[ FontRoles ] = {};         ///< and their sizes
    std::vector<int>                   m_codepoints;        ///< the characters the atlases hold
    std::map<std::string, std::string> m_texts;             ///< key to text
    std::map<int, Texture2D>           m_cards;             ///< kindOf() to picture
    std::map<int, Texture2D>           m_fourCards;         ///< the same for Kreuz and Karo of the four-colour deck
    bool                               m_fourColours = false; ///< the four-colour deck is chosen

    /** @brief The picture of a card in the deck chosen.
     *  @param[in] card the card
     *  @return the picture, null when it is missing
     */
    const Texture2D *picture( doko::Card card ) const;

    /** @brief Loads Kreuz and Karo of the four-colour deck: the aces, tens and nines as they are, the court cards with
     *         their index field laid over the figure at both corners. */
    void loadFourColours();
    Texture2D                          m_back     = {};     ///< the back
    Texture2D                          m_ownBacks[ OwnBacks ] = {}; ///< the backs drawn by the program at the start
    bool                               m_audio    = false;  ///< the sound device is open
    bool                               m_logEffects = false; ///< the effects are logged to stderr

    /** @brief Logs an effect when asked to (setLogEffects()).
     *  @param[in] name the effect's name
     */
    void logEffect( const char *name ) const;

    Audio                              m_music;             ///< the music and the voices
    int                                m_volume   = 2;      ///< the loudness, 0 for off
    Sound                              m_right    = {};     ///< two soft rising chimes
    Sound                              m_wrong    = {};     ///< two soft falling low tones
    Sound                              m_card     = {};     ///< a short rustle
    Sound                              m_deal     = {};     ///< twelve brushes: the deal
    Sound                              m_collect  = {};     ///< a dark swish: a trick taken in
    Sound                              m_chime    = {};     ///< three bright soft notes: a special point won
    Sound                              m_say      = {};     ///< two soft short notes: an announcement
    float                              m_scale    = 1.0f;   ///< canvas to window
    float                              m_detail   = 2.0f;   ///< canvas texture pixels per canvas unit
    CanvasFitT                         m_fit;               ///< this frame's canvas and where it lies
    InputE                             m_input    = InputE::MOUSE; ///< the input used last
    Texture2D                          m_icons    = {};     ///< the icon atlas
    Texture2D                          m_shadow   = {};     ///< the soft shadow's nine-patch
    Texture2D                          m_feltTex  = {};     ///< the felt of the whole window
    int                                m_feltW    = 0;      ///< the window's width it was made for
    int                                m_feltH    = 0;      ///< the window's height it was made for
    int                                m_feltOf   = -1;     ///< the table cloth it was made for
    int                                m_feltWait = 0;      ///< frames the window's size has differed from the felt's
    mutable std::vector<float>         m_radii;             ///< the corner radius of each box that could be tapped
    mutable float                      m_nextRadius = -1.0f; ///< the radius of the box handed to tapped() next
    mutable double                     m_pressAt  = -1.0;   ///< when a box was last tapped (the press motion)
    mutable Rectangle                  m_pressBox = {};     ///< and that box
    RenderTexture2D                    m_canvas   = {};     ///< the canvas
    mutable std::vector<Rectangle>     m_targets;           ///< the boxes that could be tapped this frame
    mutable std::vector<TargetE>       m_kinds;             ///< and what each is
    int                                m_focusAt  = -1;     ///< the gamepad's focus: its index among the boxes
    Rectangle                          m_focus    = { -1, -1, 0, 0 }; ///< and its box when it was found
    size_t                             m_focusOf  = 0;      ///< the number of boxes then
    bool                               m_padTap   = false;  ///< the gamepad tapped the focus this frame
    bool                               m_padUsed  = false;  ///< the gamepad has been used (show the focus)
    double                             m_stickAt  = 0.0;    ///< when the stick last moved the focus
    int                                m_shoulder = 0;      ///< the shoulder button of this frame: -1, 0 or 1
    mutable bool                       m_preferNext = false; ///< the next box handed to tapped() is the preferred start
    mutable int                        m_preferAt = -1;     ///< the preferred start's index among this frame's boxes
    Vector2                            m_pressAtPointer = {}; ///< where the pointer was pressed last (canvas)
    bool                               m_dragged  = false;  ///< the pointer has moved away since it was pressed
    bool                               m_inView   = false;  ///< a scrolling part is being drawn (beginScroll())
    Rectangle                          m_view     = {};     ///< and the part of the canvas it shows
    float                              m_viewContent = 0.0f; ///< and the height of its content
    size_t                             m_viewFirst = 0;     ///< the first box tapped() got inside it
    mutable Rectangle                  m_focusNow = {};     ///< the box of the gamepad's focus as handed in this frame
    mutable long                       m_focusNowFrame = -1; ///< the frame it was handed in
    mutable size_t                     m_focusNowIndex = 0; ///< and its index among the boxes
    std::string                        m_padScript;         ///< the autoplay's gamepad steps still to come
    long                               m_padScriptFrom = 0; ///< and the frame they start at
    int                                m_felt     = 0;      ///< the table colour
    int                                m_backKind = 0;      ///< the card back
    float                              m_textScale = 1.0f;  ///< the size of running text
    bool                               m_bigIndex = false;  ///< large corner indices
    Vector2                            m_offset   = {};     ///< where the canvas starts in the window
    long                               m_frame    = 0;      ///< frames counted by beginFrame()
    mutable long                       m_tapFrame = -1;     ///< the frame of the last tap on a box
    mutable Rectangle                  m_tapBox   = {};     ///< and its box

    // The input of 1.4 (P6): the pointer, the keys and the gamepad's buttons of this frame, real or from a script.
    Vector2                            m_ptr      = {};     ///< the pointer on the canvas
    Vector2                            m_ptrDelta = {};     ///< its way since the last frame, in canvas units
    bool                               m_ptrDown  = false;  ///< the finger or the left button is down
    bool                               m_ptrPressed = false; ///< it went down this frame
    bool                               m_ptrReleased = false; ///< it went up this frame
    float                              m_wheel    = 0.0f;   ///< the wheel's ticks this frame
    bool                               m_rightClick = false; ///< a right click this frame
    double                             m_pressTime = 0.0;   ///< when the pointer went down (m_time)
    mutable bool                       m_holdClaimed = false; ///< a screen showed something for the long press
    bool                               m_pressStopped = false; ///< the press only stopped a gliding list (no tap)
    bool                               m_slopHit  = false;  ///< a release beside the boxes meant m_slopBox
    Rectangle                          m_slopBox  = {};     ///< the box it meant
    std::vector<int>                   m_keys;              ///< the keys pressed this frame
    std::string                        m_typed;             ///< the characters typed this frame
    std::string                        m_letters;           ///< the same with umlauts, in UTF-8
    mutable bool                       m_textEntry = false; ///< the screen takes text (letters() was called)
    std::string                        m_none;              ///< nothing typed (while blocked)
    bool                               m_ctrl     = false;  ///< Ctrl is held
    bool                               m_shift    = false;  ///< Shift is held
    bool                               m_alt      = false;  ///< Alt is held
    bool                               m_pads[ 10 ] = {};   ///< the gamepad's buttons pressed this frame, by PadE
    bool                               m_blocked  = false;  ///< a dialog lies over the screen
    mutable bool                       m_primaryNext = false; ///< the next box handed to tapped() is the main action
    mutable int                        m_primaryAt = -1;    ///< the main action's index among this frame's boxes
    mutable Rectangle                  m_wantFocus = {};    ///< a box the focus is to go to (requestFocus())
    mutable bool                       m_wantFocusSet = false; ///< and whether there is one
    mutable bool                       m_primarySkip = false; ///< the next primary pill is no main action for Enter
    bool                               m_hadCards = false;  ///< the last frame but one had cards of the hand to play
    bool                               m_focusAuto = true;  ///< the focus was placed by itself, not moved by the player
    mutable bool                       m_backNext = false;  ///< the next box handed to tapped() is a round back button
    mutable int                        m_backAt   = -1;     ///< the back button's index among this frame's boxes
    int                                m_page     = 0;      ///< a page to scroll this frame: -1 up, 1 down
    bool                               m_paged    = false;  ///< a scrolling part has taken it
    bool                               m_refocus  = false;  ///< the focus goes near m_refocusAt next frame
    Vector2                            m_refocusAt = {};    ///< after a page was scrolled
    Rectangle                          m_refocusView = {};  ///< inside this part
    std::map<const float *, float>     m_velocity;          ///< the glide of each scrolling part, by its offset
    bool                               m_deck     = false;  ///< the Steam Deck
    bool                               m_fixedStep = false; ///< automatic runs: 1/60 s a frame
    double                             m_time     = 0.0;    ///< the clock of this frame (fixed in automatic runs)
    float                              m_dt       = 1.0f / 60.0f; ///< the frame's seconds
    std::vector<KeyStepT>              m_keyScript;         ///< the keyboard's script still to come
    long                               m_keyScriptFrom = 0; ///< and the frame it starts at
    std::vector<PointerStepT>          m_tapScript;         ///< the pointer's script
    bool                               m_tapMouse = false;  ///< it is the mouse (else a finger)
    long                               m_tapScriptFrom = 0; ///< and the frame it starts at
};

} // namespace app
