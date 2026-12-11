/** @file Ui.h
 *  @brief What the screens share: the virtual canvas, texts, the font, card pictures, buttons and sounds.
 *
 *  Everything is drawn on a canvas of 720 x 1280 (a texture at twice that size) that is then shown in the window:
 *  in portrait as a whole, with bars at the sides; in landscape (every screen) split in two at a seam (700 at the
 *  table): the top part on the left, the rest on the right, so that text is as large as at the table. Touch and
 *  mouse are mapped back onto the canvas. A gamepad moves a focus between everything that can be tapped (D-pad or
 *  left stick, Focus.h), A taps it, B goes back, Start goes home, the shoulder buttons go along the hand (Steam
 *  Deck). The focus shows once the gamepad is used and hides again on touch or mouse.
 *
 *  @author DokoCount
 */
#pragma once

#include "app/Audio.h"

#include "doko_core/Card.h"

#include "raylib.h"

#include <map>
#include <string>
#include <vector>

namespace app
{

constexpr float CanvasW = 720.0f;  ///< the canvas' width
constexpr float CanvasH = 1280.0f; ///< the canvas' height
constexpr float CardRatio = 91.0f / 59.0f; ///< height over width of a Doppelkopf card
constexpr float SplitAt   = 700.0f;        ///< in the split landscape view: where the canvas is cut
constexpr float Detail    = 2.0f;          ///< the canvas texture's pixels per canvas unit

/** The colours of the app. */
namespace colours
{
constexpr Color Felt      = { 22, 92, 58, 255 };    ///< the table
constexpr Color FeltDark  = { 15, 66, 42, 255 };    ///< the bars and panels
constexpr Color Paper     = { 247, 242, 229, 255 }; ///< buttons
constexpr Color Ink       = { 34, 30, 28, 255 };    ///< text on paper
constexpr Color Light     = { 236, 240, 230, 255 }; ///< text on the felt
constexpr Color Soft      = { 186, 210, 192, 255 }; ///< secondary text on the felt
constexpr Color Gold      = { 232, 190, 90, 255 };  ///< highlights
constexpr Color Good      = { 120, 200, 120, 255 }; ///< right
constexpr Color Bad       = { 236, 120, 100, 255 }; ///< wrong
constexpr Color Amber     = { 240, 172, 82, 255 };  ///< a gentle "not quite" in the lessons' feedback
constexpr Color Panel     = { 0, 0, 0, 52 };        ///< the translucent ground of a panel on the felt
} // namespace colours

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

    /** @brief Fits the canvas to the window and reads the gamepad; call at the start of each frame.
     *  @param[in] split the screen may be split in landscape (every screen is)
     *  @param[in] seam where the canvas is cut in the split view (300 to 980); nothing may cross it
     */
    void beginFrame( bool split, float seam = SplitAt );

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

    /** @brief Whether this frame shows the canvas split in two (landscape): nothing may then cross SplitAt.
     *  @return true then
     */
    bool split() const { return m_split; }

    /** @brief Where the split view cuts the canvas this frame (SplitAt unless the screen chose another).
     *  @return the canvas y of the cut
     */
    float seam() const { return m_seam; }

    /** @brief Whether the gamepad's B button asks to go back this frame.
     *  @return true then
     */
    bool padBack() const;

    /** @brief Whether the gamepad's Start button asks for the home screen this frame.
     *  @return true then
     */
    bool padHome() const;

    /** @brief Moves the gamepad's focus as if the gamepad had been used, for pictures of the autoplay: one step every
     *         third frame.
     *  @param[in] moves u, d, l, r (the D-pad), the shoulder buttons as less and greater signs, a (the A button)
     *  @param[in] from the frame of the first step
     */
    void setPadScript( const std::string &moves, long from )
    {
        m_padScript     = moves;
        m_padScriptFrom = from;
    }

    /** @brief The pointer on the canvas.
     *  @return its position
     */
    Vector2 pointer() const;

    /** @brief Whether the pointer was released this frame (a tap or a click) or the gamepad tapped.
     *  @return true on release
     */
    bool released() const { return IsMouseButtonReleased( MOUSE_BUTTON_LEFT ) || m_padTap; }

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
     */
    void draw( const std::string &text, float x, float y, float size, Color colour, AlignE align = AlignE::LEFT ) const;

    /** @brief Draws a text broken into lines inside a width.
     *  @param[in] text the text
     *  @param[in] x the left edge (or the middle when centred)
     *  @param[in] y the top
     *  @param[in] width the width
     *  @param[in] size the height of a line
     *  @param[in] colour the colour
     *  @param[in] align how x is meant
     *  @return the height used
     */
    float drawWrapped( const std::string &text, float x, float y, float width, float size, Color colour,
                       AlignE align = AlignE::LEFT ) const;

    /** @brief The width of a text.
     *  @param[in] text the text
     *  @param[in] size its height
     *  @return the width on the canvas
     */
    float width( const std::string &text, float size ) const;

    /** @brief The height drawWrapped() would use, without drawing.
     *  @param[in] text the text
     *  @param[in] width the width
     *  @param[in] size the height of a line
     *  @return the height
     */
    float measureWrapped( const std::string &text, float width, float size ) const;

    /** @brief Draws the felt: the table colour with a fine grain and a soft vignette (each half on its own in the
     *         split view, so nothing straddles the cut).
     *  @param[in] alpha how opaque (below 1 for the fade between screens)
     */
    void drawBackground( float alpha = 1.0f ) const;

    /** @brief Draws a panel: a rounded, translucent ground with an optional heading.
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

    /** @brief A button: drawn, and true when tapped this frame.
     *  @param[in] box where
     *  @param[in] label its text
     *  @param[in] size the text's height
     *  @param[in] enabled whether it reacts
     *  @param[in] fill its colour
     *  @return true when tapped
     */
    bool button( Rectangle box, const std::string &label, float size = 40.0f, bool enabled = true,
                 Color fill = colours::Paper ) const;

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
     */
    void setLook( int felt, int back, float textScale, bool bigIndex );

    /** @brief The table's colour.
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
     *  @return the lines
     */
    std::vector<std::string> wrap( const std::string &text, float width, float size ) const;

    Font                             m_font     = {};     ///< Barlow with the German letters
    std::map<std::string, std::string> m_texts;             ///< key to text
    std::map<int, Texture2D>           m_cards;             ///< kindOf() to picture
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
    bool                               m_split    = false;  ///< the landscape view split in two
    float                              m_seam     = SplitAt; ///< where the split view cuts the canvas
    RenderTexture2D                    m_canvas   = {};     ///< the canvas
    mutable std::vector<Rectangle>     m_targets;           ///< the boxes that could be tapped this frame
    mutable std::vector<TargetE>       m_kinds;             ///< and what each is
    int                                m_focusAt  = -1;     ///< the gamepad's focus: its index among the boxes
    Rectangle                          m_focus    = { -1, -1, 0, 0 }; ///< and its box when it was found
    size_t                             m_focusOf  = 0;      ///< the number of boxes then
    bool                               m_padTap   = false;  ///< the gamepad tapped the focus this frame
    bool                               m_padUsed  = false;  ///< the gamepad has been used (show the focus)
    double                             m_stickAt  = 0.0;    ///< when the stick last moved the focus
    std::string                        m_padScript;         ///< the autoplay's gamepad steps still to come
    long                               m_padScriptFrom = 0; ///< and the frame they start at
    int                                m_felt     = 0;      ///< the table colour
    int                                m_backKind = 0;      ///< the card back
    float                              m_textScale = 1.0f;  ///< the size of running text
    bool                               m_bigIndex = false;  ///< large corner indices
    Vector2                            m_offset   = {};     ///< where the canvas starts in the window
    Texture2D                          m_grain    = {};     ///< the felt's grain and vignette, made once at the start
    long                               m_frame    = 0;      ///< frames counted by beginFrame()
    mutable long                       m_tapFrame = -1;     ///< the frame of the last tap on a box
    mutable Rectangle                  m_tapBox   = {};     ///< and its box
};

} // namespace app
