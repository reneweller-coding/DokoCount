/** @file Ui.h
 *  @brief What the screens share: the virtual canvas, texts, the font, card pictures, buttons and sounds.
 *
 *  Everything is laid out on a canvas of 720 x 1280 that is scaled to the window, in portrait or landscape, with
 *  bars at the sides; touch and mouse are mapped back onto it.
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

    /** @brief Fits the canvas to the window; call at the start of each frame before drawing. */
    void beginFrame();

    /** @brief The camera that draws the canvas into the window.
     *  @return it
     */
    Camera2D camera() const;

    /** @brief The pointer on the canvas.
     *  @return its position
     */
    Vector2 pointer() const;

    /** @brief Whether the pointer was released this frame (a tap or a click).
     *  @return true on release
     */
    bool released() const { return IsMouseButtonReleased( MOUSE_BUTTON_LEFT ); }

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

    /** @brief Whether the pointer was released over a box.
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

    /** @brief Switches the sound on or off.
     *  @param[in] on true for on
     */
    void setSound( bool on ) { m_soundOn = on; }

    /** @brief Whether the sound is on.
     *  @return true when on
     */
    bool soundOn() const { return m_soundOn; }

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
    bool                               m_soundOn  = true;   ///< the player wants sound
    Sound                              m_right    = {};     ///< two rising tones
    Sound                              m_wrong    = {};     ///< a low tone
    Sound                              m_card     = {};     ///< a short rustle
    float                              m_scale    = 1.0f;   ///< canvas to window
    int                                m_felt     = 0;      ///< the table colour
    int                                m_backKind = 0;      ///< the card back
    float                              m_textScale = 1.0f;  ///< the size of running text
    bool                               m_bigIndex = false;  ///< large corner indices
    Vector2                            m_offset   = {};     ///< where the canvas starts in the window
};

} // namespace app
