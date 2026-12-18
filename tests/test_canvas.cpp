/** @file test_canvas.cpp
 *  @brief Tests of the canvases of 1.4 (their fit in windows of several sizes), the layouts' rectangles and the icon
 *         atlas' look-up.
 *  @author DokoCount
 */
#include "doctest.h"

#include "app/IconAtlas.h"
#include "app/Layout.h"

using namespace app;

namespace
{

/** @brief Whether a rectangle lies inside another.
 *  @param[in] inner the rectangle
 *  @param[in] outer the one around
 *  @return true when inner does not stick out of outer (to within a hundredth)
 */
bool inside( RectT inner, RectT outer )
{
    const float e = 0.01f;
    return inner.m_x >= outer.m_x - e && inner.m_y >= outer.m_y - e &&
           inner.m_x + inner.m_w <= outer.m_x + outer.m_w + e && inner.m_y + inner.m_h <= outer.m_y + outer.m_h + e;
}

/** @brief Whether two rectangles overlap.
 *  @param[in] a one
 *  @param[in] b the other
 *  @return true when they share more than an edge
 */
bool overlap( RectT a, RectT b )
{
    return a.m_x < b.m_x + b.m_w - 0.01f && b.m_x < a.m_x + a.m_w - 0.01f && a.m_y < b.m_y + b.m_h - 0.01f &&
           b.m_y < a.m_y + a.m_h - 0.01f;
}

}   // namespace

/** @brief Test: the landscape canvas fills 16:9 and 16:10 and sits in the middle of wider windows. */
TEST_CASE( "canvas: the landscape canvas fills 16:9 and 16:10 and sits in the middle of wider windows" )
{
    const CanvasFitT hd = fitCanvas( CanvasE::LANDSCAPE, 1920.0f, 1080.0f );
    CHECK( hd.m_layer == CanvasE::LANDSCAPE );
    CHECK( hd.m_w == doctest::Approx( 1280.0f ) );
    CHECK( hd.m_h == doctest::Approx( 720.0f ) );
    CHECK( hd.m_scale == doctest::Approx( 1.5f ) );
    CHECK( hd.m_x == doctest::Approx( 0.0f ) );
    CHECK( hd.m_y == doctest::Approx( 0.0f ) );

    const CanvasFitT deck = fitCanvas( CanvasE::LANDSCAPE, 1280.0f, 800.0f );
    CHECK( deck.m_h == doctest::Approx( 800.0f ) );
    CHECK( deck.m_scale == doctest::Approx( 1.0f ) );
    CHECK( deck.m_y == doctest::Approx( 0.0f ) );

    const CanvasFitT ultra = fitCanvas( CanvasE::LANDSCAPE, 2560.0f, 1080.0f );
    CHECK( ultra.m_h == doctest::Approx( 720.0f ) );
    CHECK( ultra.m_scale == doctest::Approx( 1.5f ) );
    CHECK( ultra.m_x == doctest::Approx( 320.0f ) );

    // Taller than 16:10 (4:3): the height stops at 800, bars above and below.
    const CanvasFitT four = fitCanvas( CanvasE::LANDSCAPE, 1600.0f, 1200.0f );
    CHECK( four.m_h == doctest::Approx( 800.0f ) );
    CHECK( four.m_scale == doctest::Approx( 1.25f ) );
    CHECK( four.m_y == doctest::Approx( 100.0f ) );
}

/** @brief Test: a narrow window gets the portrait canvas, and PORTRAIT is always portrait. */
TEST_CASE( "canvas: a narrow window gets the portrait canvas, and PORTRAIT is always portrait" )
{
    const CanvasFitT phone = fitCanvas( CanvasE::LANDSCAPE, 720.0f, 1280.0f );
    CHECK( phone.m_layer == CanvasE::PORTRAIT );
    CHECK( phone.m_w == doctest::Approx( 720.0f ) );
    CHECK( phone.m_h == doctest::Approx( 1280.0f ) );
    CHECK( phone.m_scale == doctest::Approx( 1.0f ) );

    const CanvasFitT small = fitCanvas( CanvasE::LANDSCAPE, 540.0f, 960.0f );
    CHECK( small.m_scale == doctest::Approx( 0.75f ) );

    // Square: not wide enough for landscape (1.1).
    CHECK( fitCanvas( CanvasE::LANDSCAPE, 1000.0f, 1000.0f ).m_layer == CanvasE::PORTRAIT );
    CHECK( fitCanvas( CanvasE::PORTRAIT, 1920.0f, 1080.0f ).m_layer == CanvasE::PORTRAIT );
    CHECK( fitCanvas( CanvasE::PORTRAIT, 1920.0f, 1080.0f ).m_x == doctest::Approx( ( 1920.0f - 607.5f ) * 0.5f ) );
}

/** @brief Test: the pointer maps back onto the canvas. */
TEST_CASE( "canvas: the pointer maps back onto the canvas" )
{
    const CanvasFitT ultra = fitCanvas( CanvasE::LANDSCAPE, 2560.0f, 1080.0f );
    float            x = 0.0f, y = 0.0f;
    toCanvas( ultra, 320.0f, 0.0f, x, y );
    CHECK( x == doctest::Approx( 0.0f ) );
    CHECK( y == doctest::Approx( 0.0f ) );
    toCanvas( ultra, 1280.0f, 540.0f, x, y );
    CHECK( x == doctest::Approx( 640.0f ) );
    CHECK( y == doctest::Approx( 360.0f ) );
}

/** @brief Test: the canvas texture has twice the window's pixels within its limit. */
TEST_CASE( "canvas: the canvas texture has twice the window's pixels within its limit" )
{
    CHECK( detailOf( 1.0f, 1280.0f, 800.0f, 4096.0f ) == doctest::Approx( 2.0f ) );
    CHECK( detailOf( 1.5f, 1280.0f, 720.0f, 4096.0f ) == doctest::Approx( 3.0f ) );
    CHECK( detailOf( 3.0f, 1280.0f, 720.0f, 4096.0f ) == doctest::Approx( 3.2f ) );
    CHECK( detailOf( 1.5f, 720.0f, 1280.0f, 2560.0f ) == doctest::Approx( 2.0f ) );
    CHECK( detailOf( 0.1f, 720.0f, 1280.0f, 4096.0f ) == doctest::Approx( 0.5f ) );
}

/** @brief Test: the layout helpers cut and divide. */
TEST_CASE( "canvas: the layout helpers cut and divide" )
{
    RectT       area = { 0.0f, 0.0f, 100.0f, 200.0f };
    const RectT top = takeTop( area, 50.0f, 10.0f );
    CHECK( top.m_h == doctest::Approx( 50.0f ) );
    CHECK( area.m_y == doctest::Approx( 60.0f ) );
    CHECK( area.m_h == doctest::Approx( 140.0f ) );
    const RectT bottom = takeBottom( area, 40.0f, 10.0f );
    CHECK( bottom.m_y == doctest::Approx( 160.0f ) );
    CHECK( area.m_h == doctest::Approx( 90.0f ) );

    const std::vector<RectT> cols = columns( { 0.0f, 0.0f, 320.0f, 10.0f }, { 1.0f, 2.0f, 1.0f }, 20.0f );
    REQUIRE( cols.size() == 3 );
    CHECK( cols[0].m_w == doctest::Approx( 70.0f ) );
    CHECK( cols[1].m_x == doctest::Approx( 90.0f ) );
    CHECK( cols[1].m_w == doctest::Approx( 140.0f ) );
    CHECK( cols[2].m_x + cols[2].m_w == doctest::Approx( 320.0f ) );

    const std::vector<RectT> parts = rows( { 0.0f, 10.0f, 5.0f, 110.0f }, { 1.0f, 1.0f }, 10.0f );
    REQUIRE( parts.size() == 2 );
    CHECK( parts[1].m_y == doctest::Approx( 70.0f ) );
    CHECK( rows( area, {}, 4.0f ).empty() );

    const RectT small = inset( { 0.0f, 0.0f, 10.0f, 10.0f }, 8.0f, 1.0f );
    CHECK( small.m_w == doctest::Approx( 0.0f ) );
    CHECK( small.m_h == doctest::Approx( 8.0f ) );
}

/** @brief Test: the sample screen's rectangles stay on the canvas and apart in every size. */
TEST_CASE( "canvas: the sample screen's rectangles stay on the canvas and apart in every size" )
{
    const float sizes[][2] = {
        { 720.0f, 1280.0f }, { 1280.0f, 720.0f }, { 1280.0f, 800.0f }, { 1920.0f, 1080.0f }, { 2560.0f, 1080.0f }
    };
    for ( const auto &size : sizes )
    {
        const CanvasFitT       fit = fitCanvas( CanvasE::LANDSCAPE, size[0], size[1] );
        const RectT            canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        const BausteineLayoutT l = bausteineLayout( fit );
        const RectT all[] = { l.m_back, l.m_title, l.m_chips, l.m_colours, l.m_buttons, l.m_progress, l.m_hint };
        for ( const RectT &r : all ) CHECK( inside( r, canvas ) );
        const RectT panels[] = { l.m_colours, l.m_buttons, l.m_progress };
        for ( int i = 0; i < 3; ++i )
        {
            CHECK( !overlap( panels[i], l.m_hint ) );
            CHECK( !overlap( panels[i], l.m_title ) );
            CHECK( !overlap( panels[i], l.m_chips ) );
            CHECK( panels[i].m_h >= 290.0f );
            for ( int j = i + 1; j < 3; ++j ) CHECK( !overlap( panels[i], panels[j] ) );
        }
        CHECK( !overlap( l.m_back, l.m_title ) );
    }
}

/** @brief Test: icons are found by their names. */
TEST_CASE( "canvas: icons are found by their names" )
{
    CHECK( findIcon( "chevron-left" ) == IconE::CHEVRON_LEFT );
    CHECK( findIcon( "school" ) == IconE::SCHOOL );
    CHECK( findIcon( "x" ) == IconE::X );
    CHECK( findIcon( "no-such-icon" ) == IconE::NONE );
    // Every icon has its own cell inside the atlas.
    for ( int i = 0; i < static_cast<int>( IconE::COUNT ); ++i )
    {
        CHECK( findIcon( IconPlaces[i].m_name ) == static_cast<IconE>( i ) );
        CHECK( IconPlaces[i].m_x + IconPixels <= IconAtlasSide );
        CHECK( IconPlaces[i].m_y + IconPixels <= IconAtlasSide );
        for ( int j = 0; j < i; ++j )
            CHECK( ( IconPlaces[i].m_x != IconPlaces[j].m_x || IconPlaces[i].m_y != IconPlaces[j].m_y ) );
    }
}
