/** @file Layout.h
 *  @brief Where things lie on the screens: the named rectangles of the screens of 1.4.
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

#include "app/Input.h"
#include "app/Ui.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace app
{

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
    RectT              m_area;        ///< the area it was laid out in (openFan() keeps to it)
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
    fan.m_area = area;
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

/** @brief The fan with one card picked by a first tap (touch: a second tap plays it): the picked card shows whole,
 *         the cards right of it move aside and the others lie a little closer where the area is full, so the picked
 *         card is as wide as a finger needs and every other card keeps its strip. The picked card stays where it was
 *         as far as the area allows.
 *  @param[in] fan the fan (fanLayout())
 *  @param[in] picked the picked card's place in the fan, -1 for none
 *  @return the fan as shown; unchanged without a pick and for the last card (it shows whole anyway)
 */
inline FanT openFan( const FanT &fan, int picked )
{
    const int n = static_cast<int>( fan.m_cards.size() );
    if ( picked < 0 || picked >= n - 1 || fan.m_step >= fan.m_w )
        return fan;
    FanT        out   = fan;
    const RectT area  = fan.m_area;
    const float step  = n > 2 ? std::clamp( ( area.m_w - 2.0f * fan.m_w ) / ( n - 2 ), 0.0f, fan.m_step ) : 0.0f;
    const float total = ( n - 2 ) * step + 2.0f * fan.m_w;
    const float least = area.m_x, most = std::max( least, area.m_x + area.m_w - total );
    const float left  = std::clamp( fan.m_cards[ picked ].m_x - picked * step, least, most );
    for ( int i = 0; i < n; ++i )
        out.m_cards[ i ].m_x = left + i * step + ( i > picked ? fan.m_w - step : 0.0f );
    out.m_step = step;
    return out;
}

/** @brief The boxes a tap on the hand hits: of a card overlapped by the next its visible strip, of the last card and
 *         of the picked one the whole card (the picked one from where it is raised down to its foot).
 *  @param[in] fan the fan as shown (openFan() when a card is picked)
 *  @param[in] picked the picked card's place, -1 for none
 *  @param[in] raise how far the picked card rises
 *  @return a box per card, left to right, side by side without overlapping
 */
inline std::vector<RectT> handStrips( const FanT &fan, int picked, float raise )
{
    std::vector<RectT> out;
    const size_t       n = fan.m_cards.size();
    for ( size_t i = 0; i < n; ++i )
    {
        RectT r = fan.m_cards[ i ];
        if ( i + 1 < n )
            r.m_w = std::max( 0.0f, std::min( r.m_w, fan.m_cards[ i + 1 ].m_x - r.m_x ) );
        if ( static_cast<int>( i ) == picked )
        {
            r.m_y -= raise;
            r.m_h += raise;
        }
        out.push_back( r );
    }
    return out;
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
        l.m_chips          = { 712.0f, 16.0f, w - 24.0f - 712.0f, 76.0f };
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
        l.m_hand           = { 20.0f, 610.0f, w - 40.0f, l.m_widest * CardRatio + 12.0f };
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

/** The named rectangles of a lesson's screens: the session, its intro and its result (docs/PLAN_1.4.md section 4,
 *  the mockup's frame „Lektion im Querformat“). */
struct LessonLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button
    RectT m_title;        ///< the lesson's title and its line
    RectT m_band;         ///< the progress band: one segment per task of the session
    RectT m_count;        ///< „Aufgabe 3 von 10“ and the test's chip (right-aligned)
    RectT m_stage;        ///< the cards, the tricks, the hand, the table view
    RectT m_panel;        ///< the answer panel: the question, the entry or the choices, the main action
    RectT m_intro;        ///< the intro's panel (the principle of the stage), and the result's panels side by side
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
    float m_handWidest    = 118.0f; ///< a card of the hand when the player plays himself, up to six cards
    float m_handNarrowest = 100.0f; ///< at twelve cards (as wide as a finger needs: a picked card is a whole card)
};

/** @brief The rectangles of a lesson's screens.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the stage in the left two thirds and the answer panel at the right, in portrait the stage on
 *          top and the panel below it
 */
inline LessonLayoutT lessonLayout( const CanvasFitT &fit )
{
    LessonLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint    = { 0.0f, h - HintH, w, HintH };
        l.m_back    = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title   = { 88.0f, 16.0f, 340.0f, 58.0f };
        l.m_band    = { 448.0f, 37.0f, 392.0f, 8.0f };
        l.m_panel   = { w - 28.0f - 372.0f, 96.0f, 372.0f, h - 96.0f - HintH - 20.0f };
        l.m_count   = { l.m_panel.m_x, 24.0f, l.m_panel.m_w, 34.0f };
        l.m_stage   = { 24.0f, 92.0f, l.m_panel.m_x - 24.0f - 24.0f, h - 92.0f - HintH - 12.0f };
        l.m_intro   = { 24.0f, 96.0f, w - 48.0f, h - 96.0f - HintH - 20.0f };
        l.m_handWidest    = 118.0f;
        l.m_handNarrowest = 100.0f;
    }
    else
    {
        l.m_hint    = { 0.0f, h, w, 0.0f };
        l.m_back    = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title   = { 92.0f, 20.0f, w - 112.0f, 64.0f };
        l.m_count   = { w - 20.0f - 200.0f, 90.0f, 200.0f, 34.0f };
        l.m_band    = { 20.0f, 102.0f, w - 40.0f - 216.0f, 10.0f };
        l.m_stage   = { 20.0f, 132.0f, w - 40.0f, 472.0f };
        l.m_panel   = { 20.0f, 616.0f, w - 40.0f, h - 616.0f - 18.0f };
        l.m_intro   = { 20.0f, 132.0f, w - 40.0f, h - 132.0f - 18.0f };
        l.m_handWidest    = 106.0f;
        l.m_handNarrowest = 96.0f;
    }
    return l;
}

/** The four cards of a trick laid out around the middle of an area, as at the table: you at the bottom, left,
 *  opposite at the top, right; each with the place of its seat's name. */
struct CrossT
{
    RectT   m_card[ Seats ];           ///< each seat's card, not turned
    float   m_angle[ Seats ] = {};     ///< and how far it is turned, in degrees
    Vector2 m_label[ Seats ] = {};     ///< where the seat's name goes: its anchor (see m_align) at the name's top
    AlignE  m_align[ Seats ] = {};     ///< how the anchor is meant: left of the card (you), above it, right of it
};

/** @brief Lays a trick out around the middle of an area: the cards as wide as the area's height allows, at most
 *         widest; the side seats' names above their cards, yours left of your card, the opposite's right of its card.
 *  @param[in] area where the trick lies (the cards stay inside, the names too where the area is wide enough)
 *  @param[in] widest a card's width at most
 *  @return the cards and the names' places
 */
inline CrossT crossLayout( RectT area, float widest )
{
    CrossT      c;
    const float h  = std::max( 10.0f, std::min( widest * CardRatio, area.m_h / 2.02f ) );
    const float w  = h / CardRatio;
    const float cx = area.m_x + area.m_w * 0.5f;
    const float top = area.m_y + ( area.m_h - 2.02f * h ) * 0.5f;
    const float mid = top + 1.01f * h;
    const float dx  = std::min( w + 30.0f, ( area.m_w - w ) * 0.5f );
    c.m_card[ 0 ] = { cx - w * 0.5f + 4.0f, top + 1.02f * h, w, h };
    c.m_card[ 1 ] = { cx - dx - w * 0.5f, mid - h * 0.5f, w, h };
    c.m_card[ 2 ] = { cx - w * 0.5f - 4.0f, top, w, h };
    c.m_card[ 3 ] = { cx + dx - w * 0.5f, mid - h * 0.5f, w, h };
    c.m_angle[ 0 ] = 1.0f;
    c.m_angle[ 1 ] = -7.0f;
    c.m_angle[ 2 ] = -2.0f;
    c.m_angle[ 3 ] = 6.0f;
    c.m_label[ 0 ] = { c.m_card[ 0 ].m_x - 16.0f, c.m_card[ 0 ].m_y + h - 44.0f };
    c.m_align[ 0 ] = AlignE::RIGHT;
    c.m_label[ 2 ] = { c.m_card[ 2 ].m_x + w + 16.0f, c.m_card[ 2 ].m_y + 6.0f };
    c.m_align[ 2 ] = AlignE::LEFT;
    if ( 0.51f * h - 48.0f >= 54.0f )
    {
        // The side seats' names above their cards, clear of the opposite's name.
        c.m_label[ 1 ] = { c.m_card[ 1 ].m_x + w * 0.5f, c.m_card[ 1 ].m_y - 48.0f };
        c.m_align[ 1 ] = AlignE::CENTRE;
        c.m_label[ 3 ] = { c.m_card[ 3 ].m_x + w * 0.5f, c.m_card[ 3 ].m_y - 48.0f };
        c.m_align[ 3 ] = AlignE::CENTRE;
    }
    else
    {
        // Small cards: there is no room above them, the names go beside them, outside.
        c.m_label[ 1 ] = { c.m_card[ 1 ].m_x - 12.0f, mid - 20.0f };
        c.m_align[ 1 ] = AlignE::RIGHT;
        c.m_label[ 3 ] = { c.m_card[ 3 ].m_x + w + 12.0f, mid - 20.0f };
        c.m_align[ 3 ] = AlignE::LEFT;
    }
    return c;
}

/** @brief Lays cards out in a row in the middle of an area: as wide as allowed and side by side with a gap, or
 *         overlapping when the row would not fit (then the visible strip of each card is what a tap hits).
 *  @param[in] count the cards
 *  @param[in] area where the row lies (the cards stay inside; vertically in its middle)
 *  @param[in] widest a card's width at most
 *  @param[in] gap the space between two cards side by side
 *  @return the cards' boxes (no angles; m_step is the distance from one card's left edge to the next one's)
 */
inline FanT rowLayout( int count, RectT area, float widest, float gap )
{
    FanT fan;
    if ( count <= 0 )
        return fan;
    float w = std::max( 1.0f, std::min( { widest, area.m_h / CardRatio, area.m_w } ) );
    // Side by side when they fit; else overlapping, but each strip at least half a card (smaller cards then).
    if ( count > 1 && count * w + ( count - 1 ) * gap > area.m_w )
        w = std::min( w, area.m_w / ( 1.0f + 0.5f * ( count - 1 ) ) );
    fan.m_w           = w;
    fan.m_h           = w * CardRatio;
    fan.m_step        = count > 1 ? std::min( w + gap, ( area.m_w - w ) / ( count - 1 ) ) : 0.0f;
    const float total = fan.m_step * ( count - 1 ) + w;
    const float left  = area.m_x + ( area.m_w - total ) * 0.5f;
    const float top   = area.m_y + ( area.m_h - fan.m_h ) * 0.5f;
    for ( int i = 0; i < count; ++i )
    {
        fan.m_cards.push_back( { left + i * fan.m_step, top, w, fan.m_h } );
        fan.m_angles.push_back( 0.0f );
    }
    return fan;
}

/** @brief Lays cards out in rows in the middle of an area: one row up to perRow cards, else as many rows as needed,
 *         the cards evenly spread over them and each row in its middle.
 *  @param[in] count the cards
 *  @param[in] area where the rows lie
 *  @param[in] widest a card's width at most
 *  @param[in] perRow the most cards in a row
 *  @param[in] gap the space between two cards and between two rows
 *  @return the cards' boxes, row by row, left to right
 */
inline std::vector<RectT> gridLayout( int count, RectT area, float widest, int perRow, float gap )
{
    std::vector<RectT> boxes;
    if ( count <= 0 || perRow <= 0 )
        return boxes;
    const int   lines = ( count + perRow - 1 ) / perRow;
    const int   each  = ( count + lines - 1 ) / lines;
    const float rowH  = ( area.m_h - gap * ( lines - 1 ) ) / lines;
    float       w     = std::min( { widest, rowH / CardRatio, ( area.m_w - gap * ( each - 1 ) ) / each } );
    w                 = std::max( 1.0f, w );
    const float top   = area.m_y + ( area.m_h - lines * w * CardRatio - ( lines - 1 ) * gap ) * 0.5f;
    for ( int line = 0, at = 0; line < lines; ++line )
    {
        const int   n    = std::min( each, count - at );
        const float left = area.m_x + ( area.m_w - n * w - ( n - 1 ) * gap ) * 0.5f;
        for ( int i = 0; i < n; ++i, ++at )
            boxes.push_back( { left + i * ( w + gap ), top + line * ( w * CardRatio + gap ), w, w * CardRatio } );
    }
    return boxes;
}

/** The keys of the number pad in the answer panel: four columns, three rows (1 2 3 rubber / 4 5 6 0 / 7 8 9 OK). */
struct KeypadT
{
    float   m_d = 0.0f;        ///< a key's diameter
    Vector2 m_key[ 12 ] = {};  ///< each key's middle, row by row
};

/** @brief Lays the number pad out: four keys a row as large as the width allows (at most widest), the rows as close
 *         as the keys allow, the whole pad in the middle of its width and at the top of the area.
 *  @param[in] area where the pad lies (its height: the most it may take)
 *  @param[in] widest a key's diameter at most
 *  @return the keys
 */
inline KeypadT keypadLayout( RectT area, float widest )
{
    KeypadT     k;
    const float gapX = std::max( 8.0f, std::min( 24.0f, ( area.m_w - 4.0f * widest ) / 3.0f ) );
    k.m_d            = std::max( 30.0f, std::min( { widest, ( area.m_w - 3.0f * gapX ) / 4.0f,
                                                     ( area.m_h - 2.0f * 10.0f ) / 3.0f } ) );
    const float gapY = std::min( 12.0f, std::max( 6.0f, ( area.m_h - 3.0f * k.m_d ) / 2.0f ) );
    const float left = area.m_x + ( area.m_w - 4.0f * k.m_d - 3.0f * gapX ) * 0.5f;
    for ( int i = 0; i < 12; ++i )
        k.m_key[ i ] = { left + k.m_d * 0.5f + ( i % 4 ) * ( k.m_d + gapX ),
                         area.m_y + k.m_d * 0.5f + ( i / 4 ) * ( k.m_d + gapY ) };
    return k;
}

/** @brief The height the number pad takes for a diameter.
 *  @param[in] d a key's diameter
 *  @return the height of its three rows
 */
inline float keypadHeight( float d )
{
    return 3.0f * d + 2.0f * std::min( 12.0f, d * 0.16f );
}

/** @brief Boxes of equal size in a row from the left of an area: as wide as allowed, the gap between them kept.
 *  @param[in] count the boxes
 *  @param[in] area where they lie (their height is the area's)
 *  @param[in] widest a box's width at most
 *  @param[in] gap the space between two boxes
 *  @return the boxes, left to right (none for no count)
 */
inline std::vector<RectT> tileRow( int count, RectT area, float widest, float gap )
{
    std::vector<RectT> out;
    if ( count <= 0 )
        return out;
    const float w = std::max( 1.0f, std::min( widest, ( area.m_w - gap * ( count - 1 ) ) / count ) );
    for ( int i = 0; i < count; ++i )
        out.push_back( { area.m_x + i * ( w + gap ), area.m_y, w, area.m_h } );
    return out;
}

/** @brief Lays cards out in rows with as many to a row as gives the largest cards (gridLayout() with the best count
 *         per row between least and most).
 *  @param[in] count the cards
 *  @param[in] area where the rows lie
 *  @param[in] widest a card's width at most
 *  @param[in] gap the space between two cards and between two rows
 *  @param[in] least the fewest cards in a row
 *  @param[in] most the most cards in a row
 *  @return the cards' boxes, row by row, left to right
 */
inline std::vector<RectT> bestGrid( int count, RectT area, float widest, float gap, int least = 3, int most = 12 )
{
    std::vector<RectT> best;
    for ( int perRow = std::max( 1, least ); perRow <= std::max( least, most ); ++perRow )
    {
        std::vector<RectT> boxes = gridLayout( count, area, widest, perRow, gap );
        if ( best.empty() || ( !boxes.empty() && boxes[ 0 ].m_w > best[ 0 ].m_w + 0.01f ) )
            best = std::move( boxes );
    }
    return best;
}

/** The parts of a chart in a box: the plot, the labels of the y axis at its left, those of the x axis below it. */
struct ChartT
{
    RectT m_plot;  ///< where the values are drawn
    RectT m_yAxis; ///< the column of the y axis' labels (right-aligned against the plot)
    RectT m_xAxis; ///< the row of the x axis' labels
};

/** @brief Divides a chart's box into the plot and its axes' labels.
 *  @param[in] box the chart
 *  @param[in] yLabels the width of the y axis' labels
 *  @param[in] xLabels the height of the x axis' labels
 *  @return the parts (the plot keeps half a label's height free at the top for the highest label)
 */
inline ChartT chartLayout( RectT box, float yLabels, float xLabels )
{
    ChartT      c;
    const float top = std::min( 12.0f, box.m_h * 0.1f );
    c.m_yAxis       = { box.m_x, box.m_y, yLabels, box.m_h - xLabels };
    c.m_plot        = { box.m_x + yLabels + 8.0f, box.m_y + top, std::max( 1.0f, box.m_w - yLabels - 8.0f ),
                        std::max( 1.0f, box.m_h - xLabels - top ) };
    c.m_xAxis       = { c.m_plot.m_x, c.m_plot.m_y + c.m_plot.m_h, c.m_plot.m_w, xLabels };
    return c;
}

/** @brief The middle of the i-th of count equal slots across an area (the bars or points of a chart).
 *  @param[in] area the area
 *  @param[in] count the slots
 *  @param[in] i which, 0 to count - 1
 *  @return the x of its middle
 */
inline float slotMiddle( RectT area, int count, int i )
{
    return area.m_x + area.m_w * ( i + 0.5f ) / std::max( 1, count );
}

/** The named rectangles of the review of a game (Auswertung; docs/PLAN_1.4.md section 4): in landscape the list of
 *  the costly cards at the left and the position („Stelle“) of the one chosen beside it at the same time; in
 *  portrait the list as a page, and the position as a page of its own. */
struct ReviewLayoutT
{
    bool  m_wide = false;    ///< the landscape canvas
    RectT m_back;            ///< the round back button
    RectT m_title;           ///< the title and the summary line
    RectT m_whole;           ///< everything below the head (the waiting state, a clean game)
    RectT m_list;            ///< the list of the costly cards (portrait: the list's page)
    RectT m_where;           ///< the line over the position: which trick is shown
    RectT m_table;           ///< the table: the opponents' medallions and the trick
    RectT m_seat[ Seats ];   ///< each opponent's medallion (seat 0 unused)
    float m_medalR = 24.0f;  ///< a medallion's radius
    RectT m_trick;           ///< where the trick lies (crossLayout())
    float m_trickW = 110.0f; ///< a card of the trick at most
    RectT m_hand;            ///< the hand's fan, room for the raised cards included
    float m_widest    = 100.0f; ///< a card of the hand up to six cards
    float m_narrowest = 84.0f;  ///< at twelve cards
    RectT m_info;            ///< the panel of the decision: the card played, the better ones, the cost, the reason
    RectT m_tools;           ///< „Stich zurück“ and „Stich weiter“ side by side
    RectT m_replay;          ///< „Von hier neu spielen“, the main action
    RectT m_hint;            ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of the review.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape three columns (list, table and hand, the decision with its actions); in portrait the list's
 *          page and the position's page (table, hand, decision, actions one below the other)
 */
inline ReviewLayoutT reviewLayout( const CanvasFitT &fit )
{
    ReviewLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                  = { 88.0f, 14.0f, w - 112.0f, 64.0f };
        l.m_whole                  = { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f };
        const std::vector<RectT> c = columns( l.m_whole, { 360.0f, 532.0f, 300.0f }, 20.0f );
        l.m_list                   = c[ 0 ];
        RectT stage                = c[ 1 ];
        l.m_where                  = takeTop( stage, 30.0f, 6.0f );
        l.m_widest                 = 100.0f;
        l.m_narrowest              = 84.0f;
        l.m_hand                   = takeBottom( stage, l.m_widest * CardRatio + 12.0f + 26.0f, 8.0f );
        l.m_table                  = stage;
        l.m_medalR                 = 24.0f;
        l.m_trickW                 = 110.0f;
        RectT side                 = c[ 2 ];
        l.m_replay                 = takeBottom( side, 56.0f, 12.0f );
        l.m_tools                  = takeBottom( side, 56.0f, 12.0f );
        l.m_info                   = side;
    }
    else
    {
        l.m_hint      = { 0.0f, h, w, 0.0f };
        l.m_back      = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title     = { 92.0f, 18.0f, w - 112.0f, 70.0f };
        l.m_whole     = { 20.0f, 106.0f, w - 40.0f, h - 106.0f - 18.0f };
        l.m_list      = l.m_whole;
        l.m_where     = { 20.0f, 104.0f, w - 40.0f, 34.0f };
        l.m_table     = { 20.0f, 146.0f, w - 40.0f, 440.0f };
        l.m_medalR    = 30.0f;
        l.m_trickW    = 120.0f;
        l.m_widest    = 112.0f;
        l.m_narrowest = 100.0f;
        l.m_hand      = { 28.0f, 596.0f, w - 56.0f, l.m_widest * CardRatio + 12.0f + 26.0f };
        l.m_replay    = { 20.0f, h - 18.0f - 76.0f, w - 40.0f, 76.0f };
        l.m_tools     = { 20.0f, l.m_replay.m_y - 12.0f - 68.0f, w - 40.0f, 68.0f };
        const float y = l.m_hand.m_y + l.m_hand.m_h + 12.0f;
        l.m_info      = { 20.0f, y, w - 40.0f, l.m_tools.m_y - 12.0f - y };
    }
    // The opposite seat's medallion at the top of the table, the side seats' at its sides with room below for the
    // name and the party; the trick between them.
    const RectT t  = l.m_table;
    const float r  = l.m_medalR, cx = t.m_x + t.m_w * 0.5f, side = l.m_wide ? 96.0f : 110.0f;
    l.m_seat[ 2 ]  = { cx - r, t.m_y, 2.0f * r, 2.0f * r };
    l.m_trick      = { t.m_x + side, t.m_y + 2.0f * r + 8.0f, t.m_w - 2.0f * side, t.m_h - 2.0f * r - 8.0f };
    const float my = l.m_trick.m_y + l.m_trick.m_h * 0.5f - 16.0f;
    l.m_seat[ 1 ]  = { t.m_x + side * 0.5f - r, my - r, 2.0f * r, 2.0f * r };
    l.m_seat[ 3 ]  = { t.m_x + t.m_w - side * 0.5f - r, my - r, 2.0f * r, 2.0f * r };
    l.m_seat[ 0 ]  = { cx - r, l.m_hand.m_y + l.m_hand.m_h - 2.0f * r, 2.0f * r, 2.0f * r };
    return l;
}

/** The named rectangles of „Blatt eingeben“ (a hand from the real table, judged against the bots). */
struct HandEntryLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button
    RectT m_title;        ///< the title and the line how many cards are in
    RectT m_grid;         ///< the panel of the cards to tap
    RectT m_leader;       ///< who leads to the first trick: its label and the segmented control
    RectT m_actions;      ///< „Auswerten“ (the main action) and „Leeren“
    RectT m_verdict;      ///< the panel of the verdict (or what the screen is for, or the busy state)
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of „Blatt eingeben“.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the cards at the left and the lead, the actions and the verdict at the right; in portrait one
 *          below the other
 */
inline HandEntryLayoutT handEntryLayout( const CanvasFitT &fit )
{
    HandEntryLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                  = { 88.0f, 14.0f, w - 112.0f, 64.0f };
        const std::vector<RectT> c = columns( { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f },
                                              { 760.0f, 452.0f }, 20.0f );
        l.m_grid                   = c[ 0 ];
        RectT side                 = c[ 1 ];
        l.m_leader                 = takeTop( side, 86.0f, 12.0f );
        l.m_actions                = takeTop( side, 56.0f, 14.0f );
        l.m_verdict                = side;
    }
    else
    {
        l.m_hint    = { 0.0f, h, w, 0.0f };
        l.m_back    = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title   = { 92.0f, 18.0f, w - 112.0f, 70.0f };
        l.m_grid    = { 20.0f, 106.0f, w - 40.0f, 490.0f };
        l.m_leader  = { 20.0f, 608.0f, w - 40.0f, 100.0f };
        l.m_actions = { 20.0f, 720.0f, w - 40.0f, 72.0f };
        l.m_verdict = { 20.0f, 806.0f, w - 40.0f, h - 806.0f - 18.0f };
    }
    return l;
}

/** The named rectangles of „Code eingeben“ (a game somebody shares). */
struct CodeLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button
    RectT m_title;        ///< the title and its line
    RectT m_code;         ///< the panel of the twenty signs
    RectT m_info;         ///< the panel of what the code holds
    RectT m_keys;         ///< the keys, eight in a row
    RectT m_actions;      ///< paste and take back, below them the start
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of „Code eingeben“.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the code and what it holds at the left, the keys and the actions at the right; in portrait
 *          one below the other
 */
inline CodeLayoutT codeLayout( const CanvasFitT &fit )
{
    CodeLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                  = { 88.0f, 14.0f, w - 112.0f, 64.0f };
        const std::vector<RectT> c = columns( { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f },
                                              { 520.0f, 660.0f }, 20.0f );
        RectT left                 = c[ 0 ];
        l.m_code                   = takeTop( left, 170.0f, 14.0f );
        l.m_info                   = left;
        RectT right                = c[ 1 ];
        l.m_actions                = takeBottom( right, 2.0f * 56.0f + 12.0f, 16.0f );
        l.m_keys                   = right;
    }
    else
    {
        l.m_hint    = { 0.0f, h, w, 0.0f };
        l.m_back    = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title   = { 92.0f, 18.0f, w - 112.0f, 70.0f };
        l.m_code    = { 20.0f, 106.0f, w - 40.0f, 96.0f };
        l.m_actions = { 20.0f, h - 18.0f - 2.0f * 72.0f - 12.0f, w - 40.0f, 2.0f * 72.0f + 12.0f };
        l.m_keys    = { 20.0f, l.m_actions.m_y - 16.0f - 4.0f * 84.0f - 24.0f, w - 40.0f, 4.0f * 84.0f + 24.0f };
        l.m_info    = { 20.0f, 216.0f, w - 40.0f, l.m_keys.m_y - 16.0f - 216.0f };
    }
    return l;
}

/** The named rectangles of the evening log (Abendprotokoll). */
struct LogLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button
    RectT m_title;        ///< the title and the line what it is for
    RectT m_list;         ///< the panel of the entries (it scrolls)
    RectT m_entry;        ///< the panel of the new entry: the two fields, the number pad, the actions
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of the evening log.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the entries at the left and the new entry at the right; in portrait one below the other
 */
inline LogLayoutT logLayout( const CanvasFitT &fit )
{
    LogLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        l.m_title                  = { 88.0f, 14.0f, w - 112.0f, 64.0f };
        const std::vector<RectT> c = columns( { 24.0f, 92.0f, w - 48.0f, h - HintH - 12.0f - 92.0f },
                                              { 1.0f, 1.0f }, 20.0f );
        l.m_list                   = c[ 0 ];
        l.m_entry                  = c[ 1 ];
    }
    else
    {
        l.m_hint  = { 0.0f, h, w, 0.0f };
        l.m_back  = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_title = { 92.0f, 18.0f, w - 112.0f, 70.0f };
        l.m_list  = { 20.0f, 106.0f, w - 40.0f, 440.0f };
        l.m_entry = { 20.0f, 560.0f, w - 40.0f, h - 560.0f - 18.0f };
    }
    return l;
}

/** The named rectangles of the first start's pages (Willkommen). */
struct IntroLayoutT
{
    bool  m_wide = false; ///< the landscape canvas
    RectT m_back;         ///< the round back button (from the second page on)
    RectT m_visual;       ///< the picture of the page: cards, or a ring with a sign
    RectT m_text;         ///< the title and the text
    RectT m_dots;         ///< the row of the pages' dots
    RectT m_dot[ 3 ];     ///< where a tap goes to each page: a finger's width, its dot in the middle
    RectT m_actions;      ///< the actions: room for three pills, the main one on top
    RectT m_hint;         ///< the hint line at the bottom (empty in portrait)
};

/** @brief The rectangles of the first start's pages.
 *  @param[in] fit the canvas of the frame
 *  @return in landscape the picture at the left and the text with the actions at the right; in portrait the picture
 *          on top
 */
inline IntroLayoutT introLayout( const CanvasFitT &fit )
{
    IntroLayoutT l;
    l.m_wide      = fit.m_layer == CanvasE::LANDSCAPE;
    const float w = fit.m_w, h = fit.m_h;
    if ( l.m_wide )
    {
        l.m_hint                   = { 0.0f, h - HintH, w, HintH };
        l.m_back                   = { 24.0f, 18.0f, 50.0f, 50.0f };
        const std::vector<RectT> c = columns( { 96.0f, 60.0f, w - 160.0f, h - HintH - 24.0f - 60.0f },
                                              { 1.0f, 1.15f }, 48.0f );
        l.m_visual                 = c[ 0 ];
        RectT side                 = c[ 1 ];
        l.m_actions                = takeBottom( side, 3.0f * 60.0f + 2.0f * 12.0f, 16.0f );
        l.m_dots                   = takeBottom( side, MinTouchUnits, 8.0f );
        l.m_text                   = side;
    }
    else
    {
        l.m_hint    = { 0.0f, h, w, 0.0f };
        l.m_back    = { 20.0f, 24.0f, 56.0f, 56.0f };
        l.m_visual  = { 20.0f, 96.0f, w - 40.0f, 400.0f };
        l.m_actions = { 40.0f, h - 24.0f - 3.0f * 80.0f - 2.0f * 14.0f, w - 80.0f, 3.0f * 80.0f + 2.0f * 14.0f };
        l.m_dots    = { 40.0f, l.m_actions.m_y - 16.0f - MinTouchUnits, w - 80.0f, MinTouchUnits };
        l.m_text    = { 40.0f, 516.0f, w - 80.0f, l.m_dots.m_y - 8.0f - 516.0f };
    }
    // The dots a finger's width apart and as high (Input.h: they are no buttons, so there is no slop round them); in
    // landscape the first one under the text's left edge, in portrait the three in the middle.
    for ( int i = 0; i < 3; ++i )
    {
        const float cx = l.m_wide ? l.m_dots.m_x + 8.0f + i * MinTouchUnits
                                  : l.m_dots.m_x + l.m_dots.m_w * 0.5f + ( i - 1 ) * MinTouchUnits;
        l.m_dot[ i ]   = { cx - MinTouchUnits * 0.5f, l.m_dots.m_y, MinTouchUnits, l.m_dots.m_h };
    }
    return l;
}


/** The tiles of a course's lessons on the Kladde (Notebook.cpp). */
struct CourseTilesT
{
    std::vector<RectT> m_tiles;    ///< a tile per lesson, row by row, left to right
    float              m_h = 0.0f; ///< the height of their rows
};

constexpr int CourseTilesPortrait = 6; ///< the most tiles of a course in a row on the portrait canvas

/** @brief Lays out the tiles of a course's lessons on the Kladde: in landscape all in one row beside the course's
 *         name, in portrait at most CourseTilesPortrait to a row below it, so that a tile with its gaps is as wide and
 *         as high as a finger needs (Input.h); all tiles of a course alike, left-aligned.
 *  @param[in] count the course's lessons
 *  @param[in] x the rows' left
 *  @param[in] y their top
 *  @param[in] w their width
 *  @param[in] wide the landscape canvas
 *  @return the tiles and the height of their rows
 */
inline CourseTilesT courseTiles( int count, float x, float y, float w, bool wide )
{
    CourseTilesT out;
    if ( count <= 0 )
        return out;
    const float tileH  = wide ? 60.0f : 70.0f, gap = 8.0f, rowGap = 14.0f;
    const int   perRow = wide ? count : std::min( count, CourseTilesPortrait );
    const int   rows   = ( count + perRow - 1 ) / perRow;
    const float tw = std::max( 1.0f, std::min( wide ? 78.0f : 120.0f, ( w - gap * ( perRow - 1 ) ) / perRow ) );
    for ( int i = 0; i < count; ++i )
        out.m_tiles.push_back(
            { x + ( i % perRow ) * ( tw + gap ), y + static_cast<float>( i / perRow ) * ( tileH + rowGap ), tw,
              tileH } );
    out.m_h = rows * tileH + ( rows - 1 ) * rowGap;
    return out;
}

/** @brief The height of a technique's widget below its name (Widgets.cpp); „Umstecken“ is a switch without a name.
 *  @param[in] kind the widget: zaehlwerk, fehlt, porzellan, waage or umstecken
 *  @param[in] width its width
 *  @param[in] wide the landscape canvas
 *  @return the height of its body (of the whole switch for umstecken), 0 for an unknown kind
 */
inline float widgetBody( const std::string &kind, float width, bool wide )
{
    if ( kind == "zaehlwerk" )
        return width < 400.0f ? 2.0f * 88.0f + 8.0f : 112.0f;
    if ( kind == "fehlt" )
        return wide ? 88.0f : 96.0f;
    if ( kind == "porzellan" )
        return width < 560.0f ? 2.0f * 96.0f : 96.0f;
    if ( kind == "waage" )
        return 84.0f + ( wide ? 54.0f : 66.0f );
    if ( kind == "umstecken" )
        return wide ? 56.0f : 68.0f;
    return 0.0f;
}

/** @brief Where a tap hits a technique's widget (Widgets.cpp draws into the same boxes), each as large as a finger
 *         needs (Input.h): Zählwerk a tile per key card (five to a row, three where the panel is narrow, the short row
 *         in the middle), Was fehlt mir a column per plain suit, Porzellanladen a cell per piece (six to a row, three
 *         where narrow), Waage its four round keys a finger's width apart (in the narrow landscape panel they reach a
 *         little into its margin), Umstecken the switch.
 *  @param[in] kind the widget: zaehlwerk, fehlt, porzellan, waage or umstecken
 *  @param[in] body its body below its name (widgetBody() high; for umstecken the whole switch)
 *  @param[in] count the tiles of the Zählwerk (its key cards)
 *  @param[in] wide the landscape canvas
 *  @return the boxes, row by row and left to right; none for an unknown kind
 */
inline std::vector<RectT> widgetCells( const std::string &kind, RectT body, int count, bool wide )
{
    std::vector<RectT> out;
    if ( kind == "zaehlwerk" && count > 0 )
    {
        const int   perRow = std::min( count, body.m_w < 400.0f ? 3 : 5 );
        const int   rows   = ( count + perRow - 1 ) / perRow;
        const float gap    = 8.0f;
        const float tw     = ( body.m_w - ( perRow - 1 ) * gap ) / perRow;
        const float th     = ( body.m_h - ( rows - 1 ) * gap ) / rows;
        for ( int i = 0; i < count; ++i )
        {
            const int   row   = i / perRow;
            const int   inRow = std::min( perRow, count - row * perRow );
            const float shift = ( perRow - inRow ) * ( tw + gap ) * 0.5f;
            out.push_back(
                { body.m_x + shift + ( i % perRow ) * ( tw + gap ), body.m_y + row * ( th + gap ), tw, th } );
        }
    }
    else if ( kind == "fehlt" )
    {
        const float gap = 8.0f, cw = ( body.m_w - 2.0f * gap ) / 3.0f;
        for ( int i = 0; i < 3; ++i )
            out.push_back( { body.m_x + i * ( cw + gap ), body.m_y, cw, body.m_h } );
    }
    else if ( kind == "porzellan" )
    {
        const int   perRow = body.m_w < 560.0f ? 3 : 6;
        const float cellW = body.m_w / perRow, cellH = body.m_h / static_cast<float>( 6 / perRow );
        for ( int i = 0; i < 6; ++i )
            out.push_back( { body.m_x + ( i % perRow ) * cellW, body.m_y + static_cast<float>( i / perRow ) * cellH,
                             cellW, cellH } );
    }
    else if ( kind == "waage" )
    {
        const float d = wide ? 54.0f : 66.0f, pitch = std::max( MinTouchUnits, d + 12.0f );
        const float x0 = body.m_x + body.m_w * 0.5f - 1.5f * pitch - d * 0.5f;
        for ( int i = 0; i < 4; ++i )
            out.push_back( { x0 + i * pitch, body.m_y + 84.0f, d, d } );
    }
    else if ( kind == "umstecken" )
        out.push_back( body );
    return out;
}

} // namespace app
