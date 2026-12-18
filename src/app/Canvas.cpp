/** @file Canvas.cpp
 *  @brief The canvases and the rectangles of the layouts.
 *  @author DokoCount
 */
#include "app/Canvas.h"

#include <algorithm>
#include <numeric>

namespace app
{

CanvasFitT fitCanvas( CanvasE wanted, float w, float h )
{
    CanvasFitT fit;
    w = std::max( w, 1.0f );
    h = std::max( h, 1.0f );
    if ( wanted == CanvasE::LANDSCAPE && isWide( w, h ) )
    {
        // The height follows the window from 16:9 to 16:10, so the canvas fills both.
        fit.m_layer = CanvasE::LANDSCAPE;
        fit.m_w = LandscapeW;
        fit.m_h = std::clamp( LandscapeW * h / w, LandscapeMinH, LandscapeMaxH );
    }
    else
    {
        fit.m_layer = CanvasE::PORTRAIT;
        fit.m_w = PortraitW;
        fit.m_h = PortraitH;
    }
    fit.m_scale = std::min( w / fit.m_w, h / fit.m_h );
    fit.m_x = ( w - fit.m_w * fit.m_scale ) * 0.5f;
    fit.m_y = ( h - fit.m_h * fit.m_scale ) * 0.5f;
    return fit;
}

CanvasFitT fitCanvas( CanvasE wanted, float w, float h, InsetsT safe )
{
    const float iw  = std::max( 1.0f, w - safe.m_left - safe.m_right );
    const float ih  = std::max( 1.0f, h - safe.m_top - safe.m_bottom );
    CanvasFitT  fit = fitCanvas( wanted, iw, ih );
    fit.m_x += safe.m_left;
    fit.m_y += safe.m_top;
    return fit;
}

InsetsT safeInsets( CanvasE wanted, float w, float h, InsetsT system, float share )
{
    // Where the canvas, fitted inside the system's margins, comes closer to an edge than the least margin, that edge
    // gets the least margin (a letterbox bar already keeps it clear).
    const float least = share * std::min( w, h );
    const CanvasFitT fit = fitCanvas( wanted, w, h, system );
    InsetsT          out = system;
    if ( fit.m_x < least )
        out.m_left = std::max( out.m_left, least );
    if ( w - ( fit.m_x + fit.m_w * fit.m_scale ) < least )
        out.m_right = std::max( out.m_right, least );
    if ( fit.m_y < least )
        out.m_top = std::max( out.m_top, least );
    if ( h - ( fit.m_y + fit.m_h * fit.m_scale ) < least )
        out.m_bottom = std::max( out.m_bottom, least );
    return out;
}

void toCanvas( const CanvasFitT &fit, float px, float py, float &x, float &y )
{
    x = ( px - fit.m_x ) / fit.m_scale;
    y = ( py - fit.m_y ) / fit.m_scale;
}

float detailOf( float scale, float w, float h, float limit )
{
    return std::max( 0.5f, std::min( 2.0f * scale, limit / std::max( w, h ) ) );
}

RectT inset( RectT r, float dx, float dy )
{
    return { r.m_x + dx, r.m_y + dy, std::max( 0.0f, r.m_w - 2.0f * dx ), std::max( 0.0f, r.m_h - 2.0f * dy ) };
}

RectT takeTop( RectT &area, float h, float gap )
{
    const RectT strip = { area.m_x, area.m_y, area.m_w, std::min( h, area.m_h ) };
    const float used = std::min( area.m_h, h + gap );
    area.m_y += used;
    area.m_h -= used;
    return strip;
}

RectT takeBottom( RectT &area, float h, float gap )
{
    const float high = std::min( h, area.m_h );
    const RectT strip = { area.m_x, area.m_y + area.m_h - high, area.m_w, high };
    area.m_h -= std::min( area.m_h, h + gap );
    return strip;
}

std::vector<RectT> columns( RectT area, const std::vector<float> &shares, float gap )
{
    std::vector<RectT> out;
    const float        total = std::accumulate( shares.begin(), shares.end(), 0.0f );
    if ( shares.empty() || total <= 0.0f ) return out;
    const float room = std::max( 0.0f, area.m_w - gap * ( shares.size() - 1 ) );
    float       x = area.m_x;
    for ( const float s : shares )
    {
        const float w = room * s / total;
        out.push_back( { x, area.m_y, w, area.m_h } );
        x += w + gap;
    }
    return out;
}

std::vector<RectT> rows( RectT area, const std::vector<float> &shares, float gap )
{
    std::vector<RectT> out;
    const float        total = std::accumulate( shares.begin(), shares.end(), 0.0f );
    if ( shares.empty() || total <= 0.0f ) return out;
    const float room = std::max( 0.0f, area.m_h - gap * ( shares.size() - 1 ) );
    float       y = area.m_y;
    for ( const float s : shares )
    {
        const float h = room * s / total;
        out.push_back( { area.m_x, y, area.m_w, h } );
        y += h + gap;
    }
    return out;
}

}   // namespace app
