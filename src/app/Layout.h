/** @file Layout.h
 *  @brief Where things lie on the screens: the seats' cards and names on the table of 1.3 (shared by lessons and the
 *         free game), and the named rectangles of the screens of 1.4.
 *
 *  A screen of 1.4 draws into named rectangles that a layout function gives for the canvas of the frame
 *  (Ui::fit()): one struct of RectT per screen, one function that fills it for PORTRAIT and for LANDSCAPE (and the
 *  landscape canvas' height of 720 to 800). The drawing is written once; only the rectangles differ. The functions
 *  build the rectangles from the helpers of Canvas.h (inset(), takeTop(), columns(), rows()) and have no raylib, so
 *  the tests can check that nothing overlaps or leaves the canvas.
 *
 *  @author DokoCount
 */
#pragma once

#include "app/Ui.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace app
{

/** @brief Where each seat's card of a trick lies: you at the bottom, left, opposite, right.
 *  @param[in] seat 0 to 3
 *  @return the top left corner
 */
inline Vector2 trickPlace( int seat )
{
    static const Vector2 places[] = { { 300.0f, 405.0f }, { 110.0f, 268.0f }, { 300.0f, 128.0f }, { 490.0f, 268.0f } };
    return places[ seat ];
}

/** @brief Where each seat's name is written.
 *  @param[in] seat 0 to 3
 *  @return the point and how it is aligned
 */
inline std::pair<Vector2, AlignE> labelPlace( int seat )
{
    switch ( seat )
    {
    case 0: return { { 290.0f, 470.0f }, AlignE::RIGHT };
    case 1: return { { 170.0f, 228.0f }, AlignE::CENTRE };
    case 2: return { { 432.0f, 150.0f }, AlignE::LEFT };
    default: return { { 550.0f, 228.0f }, AlignE::CENTRE };
    }
}

/** @brief A raylib rectangle of a layout's rectangle.
 *  @param[in] r the rectangle
 *  @return the same as Rectangle
 */
inline Rectangle rectOf( RectT r )
{
    return { r.m_x, r.m_y, r.m_w, r.m_h };
}

/** The named rectangles of the sample screen "Bausteine" (--screen bausteine). */
struct BausteineLayoutT
{
    RectT m_back;     ///< the round back button
    RectT m_title;    ///< the title and the line below it
    RectT m_chips;    ///< the chips (right-aligned in landscape, below the title in portrait)
    RectT m_colours;  ///< the panel of colours and fonts
    RectT m_buttons;  ///< the panel of buttons, tools and feedback
    RectT m_progress; ///< the panel of progress, tiles and number keys
    RectT m_hint;     ///< the hint line at the bottom
};

/** @brief The rectangles of the sample screen.
 *  @param[in] fit the canvas of the frame
 *  @return the rectangles: in landscape three panels side by side, in portrait one below the other
 */
inline BausteineLayoutT bausteineLayout( const CanvasFitT &fit )
{
    BausteineLayoutT l;
    const bool       wide = fit.m_layer == CanvasE::LANDSCAPE;
    RectT            area = inset( { 0.0f, 0.0f, fit.m_w, fit.m_h }, wide ? 28.0f : 20.0f, wide ? 20.0f : 18.0f );
    l.m_hint              = { 0.0f, fit.m_h - 40.0f, fit.m_w, 40.0f };
    area.m_h -= 40.0f;                    // the hint line
    RectT head = takeTop( area, wide ? 64.0f : 112.0f, wide ? 18.0f : 12.0f );
    takeBottom( area, 0.0f, wide ? 16.0f : 12.0f );
    l.m_back   = { head.m_x, head.m_y + 7.0f, 50.0f, 50.0f };
    if ( wide )
    {
        l.m_title = { head.m_x + 66.0f, head.m_y, head.m_w * 0.5f, head.m_h };
        l.m_chips = { head.m_x + head.m_w * 0.5f + 66.0f, head.m_y + 15.0f, head.m_w * 0.5f - 66.0f, 34.0f };
        const std::vector<RectT> cols = columns( area, { 1.0f, 1.0f, 1.0f }, 20.0f );
        l.m_colours  = cols[ 0 ];
        l.m_buttons  = cols[ 1 ];
        l.m_progress = cols[ 2 ];
    }
    else
    {
        l.m_title = { head.m_x + 66.0f, head.m_y, head.m_w - 66.0f, 64.0f };
        l.m_chips = { head.m_x, head.m_y + 74.0f, head.m_w, 34.0f };
        const std::vector<RectT> parts = rows( area, { 300.0f, 318.0f, 420.0f }, 14.0f );
        l.m_colours  = parts[ 0 ];
        l.m_buttons  = parts[ 1 ];
        l.m_progress = parts[ 2 ];
    }
    return l;
}

/** The named rectangles of the five areas of the home screen (Lernen, Spielen, Mehr; docs/PLAN_1.4.md section 3). */
struct AreaLayoutT
{
    bool  m_wide = false; ///< the landscape canvas: the rail at the left (else the bar at the bottom)
    RectT m_nav;          ///< the rail (96 wide, the whole height) or the bar (the whole width at the bottom)
    RectT m_view;         ///< the part the page scrolls in: right of the rail and above the hint line, or above the bar
    RectT m_page;         ///< the page's content at scroll 0: its left edge, top and width (the height is the view's)
    RectT m_hint;         ///< the hint line (right of the rail; empty in portrait or when it does not show)
};

constexpr float RailW = 96.0f;  ///< the width of the navigation rail in landscape
constexpr float BarH  = 112.0f; ///< the height of the navigation bar in portrait
constexpr float HintH = 40.0f;  ///< the height of the hint line

/** @brief The rectangles of an area of the home screen.
 *  @param[in] fit the canvas of the frame
 *  @param[in] hints whether the hint line shows (it shows in landscape only)
 *  @return the rectangles: in landscape the rail left and the page right of it, in portrait the bar at the bottom
 */
inline AreaLayoutT areaLayout( const CanvasFitT &fit, bool hints )
{
    AreaLayoutT l;
    l.m_wide = fit.m_layer == CanvasE::LANDSCAPE;
    if ( l.m_wide )
    {
        const float hint = hints ? HintH : 0.0f;
        l.m_nav          = { 0.0f, 0.0f, RailW, fit.m_h };
        l.m_view         = { RailW, 0.0f, fit.m_w - RailW, fit.m_h - hint };
        l.m_page         = { RailW + 36.0f, 30.0f, fit.m_w - RailW - 72.0f, l.m_view.m_h - 30.0f };
        l.m_hint         = { RailW, fit.m_h - hint, fit.m_w - RailW, hint };
    }
    else
    {
        l.m_nav  = { 0.0f, fit.m_h - BarH, fit.m_w, BarH };
        l.m_view = { 0.0f, 0.0f, fit.m_w, fit.m_h - BarH };
        l.m_page = { 34.0f, 36.0f, fit.m_w - 68.0f, l.m_view.m_h - 36.0f };
        l.m_hint = { 0.0f, fit.m_h, fit.m_w, 0.0f };
    }
    return l;
}


/** The cards of a hand laid out as a fan (the free game's table and reservation). */
struct FanT
{
    float              m_w    = 0.0f; ///< a card's width
    float              m_h    = 0.0f; ///< a card's height
    float              m_step = 0.0f; ///< the distance from one card's left edge to the next one's
    std::vector<RectT> m_cards;       ///< the cards' boxes before they are turned, left to right
    std::vector<float> m_angles;      ///< how far each is turned, in degrees clockwise
};

/** @brief Lays a hand out as a fan: the cards as wide as their count allows, overlapping, the middle ones highest
 *         and the outer ones turned outwards a little; the whole fan in the middle of its area, the cards' feet on
 *         its bottom.
 *  @param[in] count the cards
 *  @param[in] area where the fan lies (its boxes stay inside; turned cards stick out by a few units at the sides)
 *  @param[in] widest a card's width up to six cards
 *  @param[in] narrowest its width at twelve cards (in between it shrinks evenly)
 *  @param[in] spread the outermost cards' angle in degrees (0: no turning)
 *  @param[in] arc how much lower the outermost cards lie than the middle ones
 *  @return the cards' boxes and angles
 */
inline FanT fanLayout( int count, RectT area, float widest, float narrowest, float spread = 6.0f, float arc = 12.0f )
{
    FanT fan;
    if ( count <= 0 )
        return fan;
    const float share = std::clamp( ( count - 6 ) / 6.0f, 0.0f, 1.0f );
    float       w     = widest - ( widest - narrowest ) * share;
    w                 = std::min( { w, ( area.m_h - arc ) / CardRatio, area.m_w } );
    fan.m_w           = std::max( 1.0f, w );
    fan.m_h           = fan.m_w * CardRatio;
    fan.m_step        = count > 1 ? std::min( fan.m_w * 0.78f, ( area.m_w - fan.m_w ) / ( count - 1 ) ) : 0.0f;
    const float total = fan.m_step * ( count - 1 ) + fan.m_w;
    const float left  = area.m_x + ( area.m_w - total ) * 0.5f;
    const float top   = area.m_y + area.m_h - fan.m_h - arc;
    const float turn  = spread * std::min( 1.0f, ( count - 1 ) / 6.0f );
    for ( int i = 0; i < count; ++i )
    {
        const float t = count > 1 ? 2.0f * i / ( count - 1 ) - 1.0f : 0.0f;
        fan.m_cards.push_back( { left + i * fan.m_step, top + arc * t * t, fan.m_w, fan.m_h } );
        fan.m_angles.push_back( turn * t );
    }
    return fan;
}

/** @brief The middle of a rectangle.
 *  @param[in] r the rectangle
 *  @return its middle
 */
inline Vector2 middleOf( RectT r )
{
    return { r.m_x + r.m_w * 0.5f, r.m_y + r.m_h * 0.5f };
}

constexpr int Seats = 4; ///< the seats at the table: you, left, opposite, right

/** The named rectangles of the free game's table (docs/PLAN_1.4.md section 4, the mockup's frame „Spieltisch“). */
struct TableLayoutT
{
    bool  m_wide = false;          ///< the landscape canvas
    RectT m_back;                  ///< the round back button
    RectT m_title;                 ///< the title and the line below it
    RectT m_chips;                 ///< the chips of the announcements and the kind of game (right-aligned in landscape)
    RectT m_seat[ Seats ];         ///< each opponent's medallion (seat 0: where the player's tricks go, under the hand)
    float m_medalR = 32.0f;        ///< a medallion's radius
    bool  m_nameBeside = false;    ///< the opposite seat's name stands right of its medallion (portrait)
    RectT m_trickCard[ Seats ];    ///< each seat's card of a trick, not turned
    float m_trickAngle[ Seats ] = {}; ///< and how far it is turned, in degrees
    RectT m_turn;                  ///< the line whose turn it is, above the hand
    RectT m_hand;                  ///< the hand's fan
    float m_widest    = 150.0f;    ///< a card of the hand up to six cards
    float m_narrowest = 128.0f;    ///< at twelve cards
    float m_raise     = 24.0f;     ///< how far a card of the hand rises (cursor, tip)
    RectT m_crib;                  ///< the Spickzettel (its top, left and width; the most height it may take)
    RectT m_call;                  ///< the announcement, the main action
    RectT m_tools[ 3 ];            ///< the round tools Tipp, Zettel, Zurück
    RectT m_tip;                   ///< the tip with its reason (the most height it may take)
    RectT m_ask;                   ///< the counting question's answer panel
    RectT m_hint;                  ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of the free game's table.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape: the table in the middle band, the Spickzettel left, the announcement, the tools and the tip
 *          right, the hand at the bottom; in portrait: the table on top, the hand, the tools, then the tip and the
 *          Spickzettel
 */
inline TableLayoutT tableLayout( const CanvasFitT &fit )
{
    TableLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        const float extra  = h - LandscapeMinH; // 0 on 16:9, 80 on 16:10
        const float bottom = h - HintH - 6.0f;
        l.m_hint           = { 0.0f, h - HintH, w, HintH };
        l.m_back           = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title          = { 88.0f, 18.0f, 420.0f, 56.0f };
        l.m_chips          = { 712.0f, 22.0f, w - 24.0f - 712.0f, 76.0f };
        const float side   = 236.0f;          // the columns at the left and right
        const float band   = w - 2.0f * ( 24.0f + side ); // the table and the hand between them
        const float left   = 24.0f + side;
        l.m_widest         = 150.0f;
        l.m_narrowest      = 128.0f;
        l.m_hand           = { left + 12.0f, bottom - l.m_widest * CardRatio - 12.0f, band - 24.0f,
                               l.m_widest * CardRatio + 12.0f };
        l.m_turn           = { left, l.m_hand.m_y - l.m_raise - 40.0f, band, 28.0f };
        // The trick between the opposite seat's name and the line above the hand.
        const float cardW  = 112.0f + extra * 0.1f;
        const float cardH  = cardW * CardRatio;
        const float top    = 124.0f + extra * 0.25f;
        const float foot   = l.m_turn.m_y - 12.0f;
        const float mid    = ( top + foot ) * 0.5f;
        const float cx     = w * 0.5f;
        l.m_trickCard[ 0 ] = { cx - cardW * 0.5f + 4.0f, foot - cardH, cardW, cardH };
        l.m_trickCard[ 1 ] = { cx - 104.0f - cardW * 0.5f, mid - cardH * 0.5f, cardW, cardH };
        l.m_trickCard[ 2 ] = { cx - cardW * 0.5f - 4.0f, top, cardW, cardH };
        l.m_trickCard[ 3 ] = { cx + 104.0f - cardW * 0.5f, mid - cardH * 0.5f, cardW, cardH };
        l.m_medalR         = 32.0f;
        const float r      = l.m_medalR;
        l.m_seat[ 0 ]      = { cx - r, h + 40.0f, 2.0f * r, 2.0f * r };
        l.m_seat[ 1 ]      = { 330.0f - r, mid - 20.0f - r, 2.0f * r, 2.0f * r };
        l.m_seat[ 2 ]      = { cx - r, 20.0f, 2.0f * r, 2.0f * r };
        l.m_seat[ 3 ]      = { w - 330.0f - r, mid - 20.0f - r, 2.0f * r, 2.0f * r };
        const float right  = w - 24.0f - side;
        l.m_crib           = { 24.0f, 96.0f, side, bottom - 96.0f };
        l.m_call           = { right, 96.0f, side, 52.0f };
        const float d      = 60.0f, gap = ( side - 3.0f * d ) * 0.5f;
        for ( int i = 0; i < 3; ++i )
            l.m_tools[ i ] = { right + i * ( d + gap ), 162.0f, d, d };
        l.m_tip            = { right, 262.0f, side, bottom - 262.0f };
        l.m_ask            = { right, 96.0f, side, bottom - 96.0f };
    }
    else
    {
        l.m_hint           = { 0.0f, h, w, 0.0f };
        l.m_back           = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title          = { 92.0f, 20.0f, w - 112.0f, 64.0f };
        l.m_chips          = { 20.0f, 94.0f, w - 40.0f, 80.0f };
        l.m_widest         = 112.0f;
        l.m_narrowest      = 100.0f;
        l.m_hand           = { 28.0f, 610.0f, w - 56.0f, l.m_widest * CardRatio + 12.0f };
        l.m_turn           = { 20.0f, 542.0f, w - 40.0f, 32.0f };
        const float cardW  = 104.0f, cardH = cardW * CardRatio;
        const float top = 258.0f, foot = 530.0f, mid = ( top + foot ) * 0.5f, cx = w * 0.5f;
        l.m_trickCard[ 0 ] = { cx - cardW * 0.5f + 4.0f, foot - cardH, cardW, cardH };
        l.m_trickCard[ 1 ] = { cx - 140.0f - cardW * 0.5f, mid - cardH * 0.5f, cardW, cardH };
        l.m_trickCard[ 2 ] = { cx - cardW * 0.5f - 4.0f, top, cardW, cardH };
        l.m_trickCard[ 3 ] = { cx + 140.0f - cardW * 0.5f, mid - cardH * 0.5f, cardW, cardH };
        l.m_medalR         = 32.0f;
        const float r      = l.m_medalR;
        l.m_nameBeside     = true;
        l.m_seat[ 0 ]      = { cx - r, h + 40.0f, 2.0f * r, 2.0f * r };
        l.m_seat[ 1 ]      = { 74.0f - r, mid - 40.0f - r, 2.0f * r, 2.0f * r };
        l.m_seat[ 2 ]      = { cx - 70.0f - r, 214.0f - r, 2.0f * r, 2.0f * r };
        l.m_seat[ 3 ]      = { w - 74.0f - r, mid - 40.0f - r, 2.0f * r, 2.0f * r };
        const float row    = l.m_hand.m_y + l.m_hand.m_h + 14.0f; // the tools' row
        const float d      = 64.0f;
        l.m_call           = { 20.0f, row, 300.0f, d };
        for ( int i = 0; i < 3; ++i )
            l.m_tools[ i ] = { 388.0f + i * ( d + 52.0f ), row, d, d };
        const float aids   = row + d + 34.0f;
        l.m_tip            = { 20.0f, aids, w - 40.0f, h - 16.0f - aids };
        l.m_crib           = l.m_tip;
        l.m_ask            = { 20.0f, 560.0f, w - 40.0f, h - 16.0f - 560.0f };
    }
    l.m_trickAngle[ 0 ] = 1.0f;
    l.m_trickAngle[ 1 ] = -7.0f;
    l.m_trickAngle[ 2 ] = -2.0f;
    l.m_trickAngle[ 3 ] = 6.0f;
    return l;
}

/** The named rectangles of the reservation (Vorbehalt) before a game of the free game. */
struct ReserveLayoutT
{
    bool  m_wide = false;  ///< the landscape canvas
    RectT m_back;          ///< the round back button
    RectT m_title;         ///< the title and the line below it
    RectT m_settings;      ///< the opponents' level and the kind of list (two rows of segmented controls)
    RectT m_seats;         ///< the panel of the figures at the table
    RectT m_seat[ Seats ]; ///< each figure's medallion (seat 0: the middle of the hand, where the deal goes)
    RectT m_handLabel;     ///< the line above the hand
    RectT m_hand;          ///< the hand's fan
    float m_widest    = 160.0f; ///< a card of the hand up to six cards
    float m_narrowest = 130.0f; ///< at twelve cards
    RectT m_ask;           ///< the counting question's setting (a segmented control and its label)
    RectT m_choice;        ///< the panel of the reservation: gesund, a wedding, the solos
    RectT m_hint;          ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of the reservation.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape three columns (figures, hand, choice), in portrait one below the other
 */
inline ReserveLayoutT reserveLayout( const CanvasFitT &fit )
{
    ReserveLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                    = { 0.0f, h - HintH, w, HintH };
        l.m_back                    = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                   = { 88.0f, 18.0f, w - 112.0f, 56.0f };
        const std::vector<RectT> c  = columns( { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f },
                                               { 290.0f, 562.0f, 340.0f }, 20.0f );
        l.m_seats                   = c[ 0 ];
        l.m_choice                  = c[ 2 ];
        RectT mid                   = c[ 1 ];
        l.m_settings                = takeTop( mid, 112.0f, 12.0f );
        l.m_ask                     = takeBottom( mid, 52.0f, 12.0f );
        // The hand in the middle of what is left, the line above it.
        const float handH           = std::min( mid.m_h - 34.0f, l.m_widest * CardRatio + 12.0f );
        const float handY           = mid.m_y + 34.0f + ( mid.m_h - 34.0f - handH ) * 0.5f;
        l.m_handLabel               = { mid.m_x, handY - 34.0f, mid.m_w, 28.0f };
        l.m_hand                    = { mid.m_x, handY, mid.m_w, handH };
        const float rowH            = l.m_seats.m_h / 3.0f;
        for ( int s = 1; s < Seats; ++s )
            l.m_seat[ s ] = { l.m_seats.m_x + 18.0f,
                              l.m_seats.m_y + ( s - 1 ) * rowH + std::max( 16.0f, ( rowH - 110.0f ) * 0.5f ), 60.0f,
                              60.0f };
    }
    else
    {
        l.m_hint      = { 0.0f, h, w, 0.0f };
        l.m_back      = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title     = { 92.0f, 20.0f, w - 112.0f, 64.0f };
        l.m_settings  = { 20.0f, 100.0f, w - 40.0f, 120.0f };
        l.m_seats     = { 20.0f, 230.0f, w - 40.0f, 220.0f };
        const float colW = l.m_seats.m_w / 3.0f;
        for ( int s = 1; s < Seats; ++s )
            l.m_seat[ s ] = { l.m_seats.m_x + colW * ( s - 0.5f ) - 30.0f, l.m_seats.m_y + 16.0f, 60.0f, 60.0f };
        l.m_widest    = 112.0f;
        l.m_narrowest = 100.0f;
        l.m_handLabel = { 20.0f, 460.0f, w - 40.0f, 30.0f };
        l.m_hand      = { 28.0f, 494.0f, w - 56.0f, l.m_widest * CardRatio + 12.0f };
        l.m_ask       = { 20.0f, l.m_hand.m_y + l.m_hand.m_h + 12.0f, w - 40.0f, 60.0f };
        const float y = l.m_ask.m_y + l.m_ask.m_h + 14.0f;
        l.m_choice    = { 20.0f, y, w - 40.0f, h - 16.0f - y };
    }
    l.m_seat[ 0 ] = { l.m_hand.m_x + l.m_hand.m_w * 0.5f - 30.0f, l.m_hand.m_y + l.m_hand.m_h * 0.5f - 30.0f, 60.0f,
                      60.0f };
    return l;
}

/** The named rectangles of a free game's result. */
struct ResultLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button
    RectT m_title;        ///< who has won and the kind of game
    RectT m_augen;        ///< the panel of the Augen bar
    RectT m_scoring;      ///< the panel of the scoring rows
    RectT m_list;         ///< the panel of the players and the list
    RectT m_actions;      ///< the actions: the next game, the review, the text, the statistics, back
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of a free game's result.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the Augen and the scoring left, the list in the middle, the actions right; in portrait one
 *          below the other
 */
inline ResultLayoutT resultLayout( const CanvasFitT &fit )
{
    ResultLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                  = { 88.0f, 14.0f, w - 112.0f, 64.0f };
        const std::vector<RectT> c = columns( { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f },
                                              { 480.0f, 420.0f, 252.0f }, 20.0f );
        RectT left                 = c[ 0 ];
        l.m_augen                  = takeTop( left, 176.0f, 14.0f );
        l.m_scoring                = left;
        l.m_list                   = c[ 1 ];
        l.m_actions                = c[ 2 ];
    }
    else
    {
        l.m_hint    = { 0.0f, h, w, 0.0f };
        l.m_back    = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title   = { 92.0f, 18.0f, w - 112.0f, 70.0f };
        l.m_augen   = { 20.0f, 104.0f, w - 40.0f, 176.0f };
        l.m_scoring = { 20.0f, 292.0f, w - 40.0f, 318.0f };
        l.m_list    = { 20.0f, 622.0f, w - 40.0f, 330.0f };
        l.m_actions = { 20.0f, 966.0f, w - 40.0f, h - 16.0f - 966.0f };
    }
    return l;
}

} // namespace app
