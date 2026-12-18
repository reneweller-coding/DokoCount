/** @file Canvas.h
 *  @brief The canvases the screens draw on and how they lie in the window, and rectangles for layouts; no raylib, so
 *         the tests can check it.
 *
 *  Two layers (docs/PLAN_1.4.md section 4):
 *  - PORTRAIT: 720 x 1280 as a whole, bars at the sides;
 *  - LANDSCAPE: 1280 wide and 720 to 800 high, so that the felt fills a window of 16:9 to 16:10; on a wider window the
 *    canvas stays 1280 x 720 in the middle (the felt is drawn over the whole window anyway).
 *
 *  The screens ask for LANDSCAPE; they get LANDSCAPE on a window wider than 1.1 times its height and PORTRAIT
 *  otherwise. The canvas is rendered at twice the window's pixels where the graphics memory
 *  allows (detail), so text and round edges are smoothed by the reduction when it is shown.
 *
 *  @author DokoCount
 */
#pragma once

#include <vector>

namespace app
{

/** Which canvas a frame is drawn on. */
enum class CanvasE
{
    PORTRAIT,   ///< 720 x 1280 as a whole
    LANDSCAPE   ///< 1280 x 720 to 800
};

constexpr float PortraitW = 720.0f;       ///< the portrait canvas' width
constexpr float PortraitH = 1280.0f;      ///< the portrait canvas' height
constexpr float LandscapeW = 1280.0f;     ///< the landscape canvas' width
constexpr float LandscapeMinH = 720.0f;   ///< the landscape canvas' height on 16:9 and wider
constexpr float LandscapeMaxH = 800.0f;   ///< the landscape canvas' height on 16:10 and taller
constexpr float WideFrom = 1.1f;          ///< width over height from which a window counts as landscape

/** A rectangle in canvas units (the raylib-free twin of Rectangle). */
struct RectT
{
    float m_x = 0.0f;   ///< the left edge
    float m_y = 0.0f;   ///< the top
    float m_w = 0.0f;   ///< the width
    float m_h = 0.0f;   ///< the height
};

/** How a canvas lies in the window. */
struct CanvasFitT
{
    CanvasE m_layer = CanvasE::PORTRAIT;   ///< the canvas
    float   m_w = PortraitW;               ///< its width in canvas units
    float   m_h = PortraitH;               ///< its height in canvas units
    float   m_scale = 1.0f;                ///< window pixels per canvas unit
    float   m_x = 0.0f;                    ///< where its left edge lies in the window
    float   m_y = 0.0f;                    ///< where its top lies in the window
};

/** @brief Whether a window counts as landscape.
 *  @param[in] w the window's width
 *  @param[in] h the window's height
 *  @return true when it is wider than WideFrom times its height
 */
inline bool isWide( float w, float h )
{
    return w > h * WideFrom;
}

/** @brief Fits a canvas into a window.
 *  @param[in] wanted LANDSCAPE (landscape on a wide window, else portrait) or PORTRAIT (always)
 *  @param[in] w the window's width in pixels
 *  @param[in] h the window's height in pixels
 *  @return the canvas and where it lies
 */
CanvasFitT fitCanvas( CanvasE wanted, float w, float h );

/** The margins of a window that the canvas keeps clear of (a phone's cutouts and round corners), in pixels. */
struct InsetsT
{
    float m_left   = 0.0f; ///< at the left edge
    float m_top    = 0.0f; ///< at the top
    float m_right  = 0.0f; ///< at the right edge
    float m_bottom = 0.0f; ///< at the bottom
};

/** @brief Fits a canvas into the part of a window inside its margins (the safe area of a phone).
 *  @param[in] wanted LANDSCAPE or PORTRAIT, as fitCanvas() takes it
 *  @param[in] w the window's width in pixels
 *  @param[in] h the window's height in pixels
 *  @param[in] safe the margins to keep clear
 *  @return the canvas and where it lies in the window
 */
CanvasFitT fitCanvas( CanvasE wanted, float w, float h, InsetsT safe );

/** @brief The margins a phone's window keeps clear: the system's (cutouts, bars), and at least a share of the short
 *         side at an edge where the canvas would reach it (round corners).
 *  @param[in] wanted LANDSCAPE or PORTRAIT
 *  @param[in] w the window's width in pixels
 *  @param[in] h the window's height in pixels
 *  @param[in] system the margins the system reports (zero when it reports none)
 *  @param[in] share the least margin as a share of the short side (0.025)
 *  @return the margins
 */
InsetsT safeInsets( CanvasE wanted, float w, float h, InsetsT system, float share );

/** @brief Maps a point of the window onto the canvas.
 *  @param[in] fit the canvas
 *  @param[in] px the point's x in the window
 *  @param[in] py the point's y in the window
 *  @param[out] x the canvas x
 *  @param[out] y the canvas y
 */
void toCanvas( const CanvasFitT &fit, float px, float py, float &x, float &y );

/** @brief The canvas texture's pixels per canvas unit: twice the window's pixels (smoothing by reduction), at most
 *         so much that the texture's longer side stays within a limit, at least 0.5.
 *  @param[in] scale window pixels per canvas unit
 *  @param[in] w the canvas' width in units
 *  @param[in] h the canvas' height in units
 *  @param[in] limit the longest side of the texture in pixels
 *  @return the detail
 */
float detailOf( float scale, float w, float h, float limit );

/** @brief A rectangle made smaller on every side.
 *  @param[in] r the rectangle
 *  @param[in] dx taken off left and right
 *  @param[in] dy taken off top and bottom
 *  @return the smaller rectangle
 */
RectT inset( RectT r, float dx, float dy );

/** @brief Cuts a strip off the top of an area.
 *  @param[in,out] area the area; afterwards what is below the strip and the gap
 *  @param[in] h the strip's height
 *  @param[in] gap the space below it
 *  @return the strip
 */
RectT takeTop( RectT &area, float h, float gap = 0.0f );

/** @brief Cuts a strip off the bottom of an area.
 *  @param[in,out] area the area; afterwards what is above the strip and the gap
 *  @param[in] h the strip's height
 *  @param[in] gap the space above it
 *  @return the strip
 */
RectT takeBottom( RectT &area, float h, float gap = 0.0f );

/** @brief Divides an area into columns of given shares.
 *  @param[in] area the area
 *  @param[in] shares the columns' shares of the width (any positive numbers)
 *  @param[in] gap the space between two columns
 *  @return the columns, left to right
 */
std::vector<RectT> columns( RectT area, const std::vector<float> &shares, float gap );

/** @brief Divides an area into rows of given shares.
 *  @param[in] area the area
 *  @param[in] shares the rows' shares of the height (any positive numbers)
 *  @param[in] gap the space between two rows
 *  @return the rows, top to bottom
 */
std::vector<RectT> rows( RectT area, const std::vector<float> &shares, float gap );

}   // namespace app
