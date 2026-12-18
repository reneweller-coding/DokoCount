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

#include <utility>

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

} // namespace app
