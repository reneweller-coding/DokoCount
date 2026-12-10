/** @file Ui.h
 *  @brief What the screens share: the virtual canvas, texts, the font, card pictures, buttons and sounds.
 *
 *  Everything is drawn on a canvas of 720 x 1280 (a texture at twice that size) that is then shown in the window:
 *  in portrait as a whole, with bars at the sides; in landscape, while playing, split in two, the table (the top
 *  700) on the left and the answers and the hand (the rest) on the right. Touch and mouse are mapped back onto the
 *  canvas. A gamepad moves a focus between everything that can be tapped (D-pad or left stick), A taps it, B goes
 *  back (Steam Deck).
 *
 *  @author DokoCount
 */
#pragma once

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
} // namespace colours

/** How a text is placed against its point. */
enum class AlignE
{
    LEFT,   ///< the point is the text's left edge
    CENTRE, ///< the point is its middle
    RIGHT   ///< the point is its right edge
};

/** The shared parts of the screens. */
class Ui
{
public:
    /** @brief Loads the font, the texts, the cards and the sounds.
     *  @param[in] sound open the sound device
     */
    void load( bool sound );

    /** @brief Frees everything loaded. */
    void unload();

    /** @brief Fits the canvas to the window and reads the gamepad; call at the start of each frame.
     *  @param[in] split the screen may be split in landscape (sessions and the free game)
     */
    void beginFrame( bool split );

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

    /** @brief Whether the gamepad's B button asks to go back this frame.
     *  @return true then
     */
    bool padBack() const;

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
     *  @return true on a tap inside it
     */
    bool tapped( Rectangle box ) const;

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

    /** @brief Plays the sound for a right answer. */
    void soundRight() const;

    /** @brief Plays the sound for a wrong answer. */
    void soundWrong() const;

    /** @brief Plays the sound of a card or trick being turned. */
    void soundCard() const;

    /** @brief Sets the loudness.
     *  @param[in] level 0 (off) to VolumeLevels - 1 (loud)
     */
    void setVolume( int level );

    /** @brief The loudness.
     *  @return 0 (off) to VolumeLevels - 1
     */
    int volume() const { return m_volume; }

    static constexpr int VolumeLevels = 4; ///< off, quiet, middle, loud

    /** @brief Sets the look (PLAN 5 unlocks, PLAN 8 phase 14 accessibility).
     *  @param[in] felt the table colour, 0 to 2
     *  @param[in] back the card back, 0 or 1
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
    Font                               m_font     = {};     ///< Barlow with the German letters
    std::map<std::string, std::string> m_texts;             ///< key to text
    std::map<int, Texture2D>           m_cards;             ///< kindOf() to picture
    Texture2D                          m_back     = {};     ///< the back
    bool                               m_audio    = false;  ///< the sound device is open
    int                                m_volume   = 2;      ///< the loudness, 0 for off
    Sound                              m_right    = {};     ///< two soft rising chimes
    Sound                              m_wrong    = {};     ///< two soft falling low tones
    Sound                              m_card     = {};     ///< a short rustle
    float                              m_scale    = 1.0f;   ///< canvas to window
    bool                               m_split    = false;  ///< the landscape view split in two
    RenderTexture2D                    m_canvas   = {};     ///< the canvas
    mutable std::vector<Rectangle>     m_targets;           ///< the boxes that could be tapped this frame
    std::vector<Rectangle>             m_lastTargets;       ///< and in the last frame
    Rectangle                          m_focus    = { -1, -1, 0, 0 }; ///< the gamepad's focus
    bool                               m_padTap   = false;  ///< the gamepad tapped the focus this frame
    bool                               m_padUsed  = false;  ///< the gamepad has been used (show the focus)
    double                             m_stickAt  = 0.0;    ///< when the stick last moved the focus
    int                                m_felt     = 0;      ///< the table colour
    int                                m_backKind = 0;      ///< the card back
    float                              m_textScale = 1.0f;  ///< the size of running text
    bool                               m_bigIndex = false;  ///< large corner indices
    Vector2                            m_offset   = {};     ///< where the canvas starts in the window
};

} // namespace app
