/** @file test_canvas.cpp
 *  @brief Tests of the canvases of 1.4 (their fit in windows of several sizes), the layouts' rectangles and the icon
 *         atlas' look-up.
 *  @author DokoCount
 */
#include "doctest.h"

#include <cmath>
#include <iterator>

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

namespace
{

/** The window sizes the layouts are checked in: phone, 16:9, the Steam Deck's 16:10, full HD, ultra wide. */
const float Sizes[][ 2 ] = {
    { 720.0f, 1280.0f }, { 1280.0f, 720.0f }, { 1280.0f, 800.0f }, { 1920.0f, 1080.0f }, { 2560.0f, 1080.0f }
};

/** @brief A rectangle grown upwards (a card of the hand raised).
 *  @param[in] r the rectangle
 *  @param[in] by how far
 *  @return the taller rectangle
 */
RectT raisedBy( RectT r, float by )
{
    return { r.m_x, r.m_y - by, r.m_w, r.m_h + by };
}

/** @brief The box around a rectangle turned about its middle.
 *  @param[in] r the rectangle
 *  @param[in] degrees the angle
 *  @return the upright box that holds it
 */
RectT turnedBox( RectT r, float degrees )
{
    const float a = std::fabs( degrees ) * 3.14159265f / 180.0f;
    const float w = r.m_w * std::cos( a ) + r.m_h * std::sin( a ), h = r.m_w * std::sin( a ) + r.m_h * std::cos( a );
    return { r.m_x + ( r.m_w - w ) * 0.5f, r.m_y + ( r.m_h - h ) * 0.5f, w, h };
}

} // namespace

/** @brief Test: the line above the hand lies clear of the trick and of a raised card of the hand. */
TEST_CASE( "canvas: the line above the hand lies clear of the trick and of a raised card of the hand" )
{
    for ( const auto &size : Sizes )
    {
        const TableLayoutT l = tableLayout( fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] ) );
        for ( int s = 0; s < Seats; ++s )
            CHECK( !overlap( turnedBox( l.m_trickCard[ s ], l.m_trickAngle[ s ] ), l.m_turn ) );
        for ( int n = 1; n <= 12; ++n )
        {
            const FanT fan = fanLayout( n, l.m_hand, l.m_widest, l.m_narrowest );
            for ( int i = 0; i < n; ++i )
            {
                // Raised (cursor, mouse, tip) with its gold rim of 3.
                RectT card = fan.m_cards[ i ];
                card.m_y -= std::min( l.m_raise, fan.m_w * 0.17f ) + 3.0f;
                card.m_h += 6.0f;
                CHECK( !overlap( turnedBox( card, fan.m_angles[ i ] ), l.m_turn ) );
            }
        }
    }
}

/** @brief Test: a fan of 1 to 12 cards stays in its area, in order, with a strip wide enough to tap. */
TEST_CASE( "canvas: a fan of 1 to 12 cards stays in its area, in order, with a strip wide enough to tap" )
{
    CHECK( fanLayout( 0, { 0.0f, 0.0f, 700.0f, 250.0f }, 150.0f, 128.0f ).m_cards.empty() );
    for ( const auto &size : Sizes )
    {
        const TableLayoutT l = tableLayout( fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] ) );
        for ( int n = 1; n <= 12; ++n )
        {
            const FanT fan = fanLayout( n, l.m_hand, l.m_widest, l.m_narrowest );
            REQUIRE( fan.m_cards.size() == static_cast<size_t>( n ) );
            REQUIRE( fan.m_angles.size() == static_cast<size_t>( n ) );
            CHECK( fan.m_w <= l.m_widest + 0.01f );
            CHECK( fan.m_w >= l.m_narrowest - 0.01f );
            CHECK( fan.m_h == doctest::Approx( fan.m_w * CardRatio ) );
            for ( int i = 0; i < n; ++i )
            {
                CHECK( inside( fan.m_cards[ i ], l.m_hand ) );
                CHECK( std::fabs( fan.m_angles[ i ] ) <= 6.01f );
                // Symmetric: the outer cards turn outwards alike, the middle stands highest.
                CHECK( fan.m_angles[ i ] == doctest::Approx( -fan.m_angles[ n - 1 - i ] ) );
                CHECK( fan.m_cards[ i ].m_y >= fan.m_cards[ n / 2 ].m_y - 0.01f );
                if ( i > 0 )
                    CHECK( fan.m_cards[ i ].m_x - fan.m_cards[ i - 1 ].m_x == doctest::Approx( fan.m_step ) );
            }
            // In the middle of the area.
            const float left = fan.m_cards.front().m_x - l.m_hand.m_x;
            const float right = l.m_hand.m_x + l.m_hand.m_w - ( fan.m_cards.back().m_x + fan.m_w );
            CHECK( left == doctest::Approx( right ).epsilon( 0.001 ) );
            // A strip to tap: at least 40 units of each covered card show (the index and a finger's width).
            if ( n > 1 )
                CHECK( fan.m_step >= 40.0f );
            // Few cards do not overlap more than a little.
            if ( n > 1 && n <= 6 )
                CHECK( fan.m_step >= fan.m_w * 0.7f );
        }
    }
}

/** @brief Test: the table's rectangles stay on the canvas and apart in every size. */
TEST_CASE( "canvas: the table's rectangles stay on the canvas and apart in every size" )
{
    for ( const auto &size : Sizes )
    {
        const CanvasFitT   fit    = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        const RectT        canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        const TableLayoutT l      = tableLayout( fit );
        const RectT        hand   = raisedBy( l.m_hand, l.m_raise );
        const RectT        fixed[] = { l.m_back, l.m_title, l.m_chips, l.m_turn, hand, l.m_crib, l.m_call, l.m_tip,
                                       l.m_ask, l.m_tools[ 0 ], l.m_tools[ 1 ], l.m_tools[ 2 ] };
        for ( const RectT &r : fixed )
            CHECK( inside( r, canvas ) );
        for ( int s = 1; s < Seats; ++s )
            CHECK( inside( l.m_seat[ s ], canvas ) );
        // The hand clear of the line above it, the tools, the panels and the hint line.
        CHECK( !overlap( hand, l.m_turn ) );
        CHECK( !overlap( hand, l.m_hint ) );
        CHECK( !overlap( hand, l.m_call ) );
        for ( const RectT &t : l.m_tools )
        {
            CHECK( !overlap( hand, t ) );
            CHECK( !overlap( t, l.m_call ) );
            CHECK( !overlap( t, l.m_tip ) );
        }
        CHECK( !overlap( l.m_tools[ 0 ], l.m_tools[ 1 ] ) );
        CHECK( !overlap( l.m_tools[ 1 ], l.m_tools[ 2 ] ) );
        if ( l.m_wide )
        {
            CHECK( !overlap( hand, l.m_crib ) );
            CHECK( !overlap( hand, l.m_tip ) );
            CHECK( !overlap( hand, l.m_ask ) );
            CHECK( !overlap( l.m_crib, l.m_tip ) );
            CHECK( l.m_hint.m_h == doctest::Approx( HintH ) );
        }
        // The trick between the head and the line above the hand, clear of the medallions and the side columns.
        for ( int s = 0; s < Seats; ++s )
        {
            const RectT card = l.m_trickCard[ s ];
            CHECK( inside( card, canvas ) );
            CHECK( !overlap( card, l.m_turn ) );
            CHECK( !overlap( card, hand ) );
            CHECK( !overlap( card, l.m_title ) );
            CHECK( !overlap( card, l.m_chips ) );
            for ( int m = 1; m < Seats; ++m )
                CHECK( !overlap( card, l.m_seat[ m ] ) );
            if ( l.m_wide )
            {
                CHECK( !overlap( card, l.m_crib ) );
                CHECK( !overlap( card, l.m_call ) );
                CHECK( !overlap( card, l.m_tip ) );
            }
        }
        for ( int s = 1; s < Seats; ++s )
        {
            CHECK( !overlap( l.m_seat[ s ], l.m_chips ) );
            CHECK( !overlap( l.m_seat[ s ], l.m_title ) );
            CHECK( !overlap( l.m_seat[ s ], hand ) );
            if ( l.m_wide )
            {
                CHECK( !overlap( l.m_seat[ s ], l.m_crib ) );
                CHECK( !overlap( l.m_seat[ s ], l.m_tip ) );
            }
        }
    }
}

/** @brief Test: the reservation's and the result's rectangles stay on the canvas and apart in every size. */
TEST_CASE( "canvas: the reservation's and the result's rectangles stay on the canvas and apart in every size" )
{
    for ( const auto &size : Sizes )
    {
        const CanvasFitT     fit    = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        const RectT          canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        const ReserveLayoutT r      = reserveLayout( fit );
        const RectT          hand   = raisedBy( r.m_hand, 30.0f );
        const RectT parts[] = { r.m_settings, r.m_seats, r.m_handLabel, r.m_hand, r.m_ask, r.m_choice, r.m_title };
        for ( const RectT &p : parts )
            CHECK( inside( p, canvas ) );
        CHECK( !overlap( r.m_hand, r.m_handLabel ) );
        const RectT apart[] = { r.m_settings, r.m_seats, hand, r.m_ask, r.m_choice, r.m_title };
        for ( size_t i = 0; i < std::size( apart ); ++i )
            for ( size_t j = i + 1; j < std::size( apart ); ++j )
                CHECK( !overlap( apart[ i ], apart[ j ] ) );
        for ( int s = 1; s < Seats; ++s )
            CHECK( inside( r.m_seat[ s ], r.m_seats ) );
        CHECK( r.m_choice.m_h >= 440.0f );
        CHECK( r.m_hand.m_h >= r.m_narrowest * CardRatio );

        const ResultLayoutT o = resultLayout( fit );
        const RectT panels[] = { o.m_title, o.m_augen, o.m_scoring, o.m_list, o.m_actions };
        for ( size_t i = 0; i < std::size( panels ); ++i )
        {
            CHECK( inside( panels[ i ], canvas ) );
            CHECK( !overlap( panels[ i ], o.m_hint ) );
            for ( size_t j = i + 1; j < std::size( panels ); ++j )
                CHECK( !overlap( panels[ i ], panels[ j ] ) );
        }
        // Room for six actions of 56 (landscape) or one of 74 and two rows of 68 (portrait).
        CHECK( o.m_actions.m_h >= ( o.m_wide ? 6 * 56.0f + 5 * 12.0f : 74.0f + 2 * 68.0f + 2 * 12.0f ) );
    }
}

/** @brief Test: a lesson's rectangles stay on the canvas and apart in every size; the stage takes the left two thirds
 *         in landscape, the panel is wide enough for four number keys of 72 and high enough for the pad. */
TEST_CASE( "canvas: a lesson's rectangles stay on the canvas and apart in every size" )
{
    for ( const auto &size : Sizes )
    {
        const CanvasFitT    fit    = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        const RectT         canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        const LessonLayoutT l      = lessonLayout( fit );
        const RectT         parts[] = { l.m_back, l.m_title, l.m_band, l.m_count, l.m_stage, l.m_panel };
        for ( size_t i = 0; i < std::size( parts ); ++i )
        {
            CHECK( inside( parts[ i ], canvas ) );
            if ( l.m_wide )
                CHECK( !overlap( parts[ i ], l.m_hint ) );
            for ( size_t j = i + 1; j < std::size( parts ); ++j )
                CHECK( !overlap( parts[ i ], parts[ j ] ) );
        }
        CHECK( inside( l.m_intro, canvas ) );
        CHECK( !overlap( l.m_intro, l.m_title ) );
        CHECK( !overlap( l.m_intro, l.m_band ) );
        if ( l.m_wide )
        {
            CHECK( !overlap( l.m_intro, l.m_hint ) );
            CHECK( l.m_stage.m_w >= 0.6f * fit.m_w );
            CHECK( l.m_panel.m_w >= 4 * 72.0f + 3 * 8.0f + 44.0f );
        }
        else
            CHECK( l.m_stage.m_y + l.m_stage.m_h <= l.m_panel.m_y );
        // The number pad, the field and the main action fit the panel with two lines of the question.
        CHECK( l.m_panel.m_h >= 62.0f + 14.0f + keypadHeight( 54.0f ) + 18.0f + 56.0f + 2 * 22.0f + 80.0f );
    }
}

/** @brief Test: a trick around the seats stays in its area, its cards apart from left to right where there is room,
 *         and the opposite's name clear of the side seats' names. */
TEST_CASE( "canvas: a trick around the seats stays in its area" )
{
    const RectT areas[] = { { 24.0f, 92.0f, 832.0f, 576.0f }, { 24.0f, 140.0f, 832.0f, 300.0f },
                            { 20.0f, 180.0f, 680.0f, 290.0f }, { 20.0f, 132.0f, 680.0f, 472.0f } };
    for ( const RectT &area : areas )
    {
        const CrossT c = crossLayout( area, 150.0f );
        for ( int s = 0; s < Seats; ++s )
        {
            CHECK( inside( c.m_card[ s ], area ) );
            CHECK( c.m_card[ s ].m_w <= 150.0f + 0.01f );
        }
        CHECK( !overlap( c.m_card[ 1 ], c.m_card[ 2 ] ) );
        CHECK( !overlap( c.m_card[ 1 ], c.m_card[ 0 ] ) );
        CHECK( !overlap( c.m_card[ 3 ], c.m_card[ 2 ] ) );
        CHECK( c.m_card[ 1 ].m_x < c.m_card[ 2 ].m_x );
        CHECK( c.m_card[ 2 ].m_x < c.m_card[ 3 ].m_x );
        CHECK( c.m_card[ 2 ].m_y < c.m_card[ 0 ].m_y );
        // The names: the opposite's tag (about 42 high) above the side seats' tags or beside them.
        if ( c.m_align[ 1 ] == AlignE::CENTRE )
            CHECK( c.m_label[ 1 ].y >= c.m_label[ 2 ].y + 46.0f );
        else
            CHECK( c.m_label[ 1 ].x <= c.m_card[ 1 ].m_x );
    }
}

/** @brief Test: a row of cards and a grid of cards stay in their area, in order, as wide as allowed. */
TEST_CASE( "canvas: rows and grids of cards stay in their area" )
{
    const RectT area = { 24.0f, 140.0f, 832.0f, 400.0f };
    for ( int n = 1; n <= 12; ++n )
    {
        const FanT row = rowLayout( n, area, 166.0f, 28.0f );
        CHECK( static_cast<int>( row.m_cards.size() ) == n );
        for ( int i = 0; i < n; ++i )
        {
            CHECK( inside( row.m_cards[ i ], area ) );
            if ( i > 0 )
                CHECK( row.m_cards[ i ].m_x > row.m_cards[ i - 1 ].m_x );
        }
        // Side by side when they fit; else each strip at least half a card.
        if ( n > 1 )
            CHECK( row.m_step >= row.m_w * 0.5f - 0.01f );
        if ( n <= 4 )
            CHECK( row.m_w == doctest::Approx( 166.0f ) );
        const std::vector<RectT> grid = gridLayout( n, area, 130.0f, n <= 6 ? n : ( n + 1 ) / 2, 16.0f );
        CHECK( static_cast<int>( grid.size() ) == n );
        for ( int i = 0; i < n; ++i )
        {
            CHECK( inside( grid[ i ], area ) );
            for ( int j = i + 1; j < n; ++j )
                CHECK( !overlap( grid[ i ], grid[ j ] ) );
        }
    }
    // The number pad: twelve keys apart, inside its area.
    const RectT   pad  = { 900.0f, 300.0f, 328.0f, keypadHeight( 72.0f ) };
    const KeypadT keys = keypadLayout( pad, 72.0f );
    CHECK( keys.m_d == doctest::Approx( 72.0f ) );
    for ( int i = 0; i < 12; ++i )
    {
        const float h   = keys.m_d * 0.5f;
        const RectT key = { keys.m_key[ i ].x - h, keys.m_key[ i ].y - h, keys.m_d, keys.m_d };
        CHECK( inside( key, pad ) );
        if ( i > 0 && i % 4 != 0 )
            CHECK( keys.m_key[ i ].x - keys.m_key[ i - 1 ].x >= keys.m_d + 8.0f - 0.01f );
    }
}

/** @brief Test: a row of tiles stays in its area with its gaps, and the best grid gives cards at least as large as
 *         any count per row. */
TEST_CASE( "canvas: rows of tiles and the best grid of cards" )
{
    const RectT area = { 40.0f, 100.0f, 612.0f, 62.0f };
    for ( int n = 1; n <= 11; ++n )
    {
        const std::vector<RectT> row = tileRow( n, area, 84.0f, 8.0f );
        CHECK( static_cast<int>( row.size() ) == n );
        for ( int i = 0; i < n; ++i )
        {
            CHECK( inside( row[ i ], area ) );
            CHECK( row[ i ].m_w <= 84.0f + 0.01f );
            if ( i > 0 )
                CHECK( row[ i ].m_x - ( row[ i - 1 ].m_x + row[ i - 1 ].m_w ) == doctest::Approx( 8.0f ) );
        }
    }
    CHECK( tileRow( 0, area, 84.0f, 8.0f ).empty() );
    // The cards of „Blatt eingeben“: 20 or 24 kinds, as large as any count per row allows, apart and inside.
    const RectT grid = { 40.0f, 108.0f, 728.0f, 544.0f };
    for ( const int kinds : { 20, 24 } )
    {
        const std::vector<RectT> best = bestGrid( kinds, grid, 130.0f, 10.0f );
        CHECK( static_cast<int>( best.size() ) == kinds );
        for ( int perRow = 3; perRow <= 12; ++perRow )
            CHECK( best[ 0 ].m_w >= gridLayout( kinds, grid, 130.0f, perRow, 10.0f )[ 0 ].m_w - 0.01f );
        CHECK( best[ 0 ].m_w >= 80.0f );
        for ( int i = 0; i < kinds; ++i )
        {
            CHECK( inside( best[ i ], grid ) );
            for ( int j = i + 1; j < kinds; ++j )
                CHECK( !overlap( best[ i ], best[ j ] ) );
        }
    }
    // A chart: the plot right of the y axis' labels and above the x axis' ones, all in the box.
    const RectT  box = { 20.0f, 300.0f, 506.0f, 220.0f };
    const ChartT c   = chartLayout( box, 52.0f, 26.0f );
    CHECK( inside( c.m_plot, box ) );
    CHECK( inside( c.m_yAxis, box ) );
    CHECK( inside( c.m_xAxis, box ) );
    CHECK( !overlap( c.m_plot, c.m_yAxis ) );
    CHECK( !overlap( c.m_plot, c.m_xAxis ) );
    CHECK( slotMiddle( c.m_plot, 10, 0 ) > c.m_plot.m_x );
    CHECK( slotMiddle( c.m_plot, 10, 9 ) < c.m_plot.m_x + c.m_plot.m_w );
}

/** @brief Test: the review's rectangles stay on the canvas and apart in every size: in landscape the list, the table
 *         with the hand and the decision side by side; in portrait the position's page one below the other. */
TEST_CASE( "canvas: the review's rectangles stay on the canvas and apart in every size" )
{
    for ( const auto &size : Sizes )
    {
        const CanvasFitT    fit    = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        const RectT         canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        const ReviewLayoutT l      = reviewLayout( fit );
        std::vector<RectT>  parts  = { l.m_back, l.m_title, l.m_where, l.m_table, l.m_hand, l.m_info, l.m_tools,
                                       l.m_replay };
        if ( l.m_wide )
            parts.push_back( l.m_list );
        for ( size_t i = 0; i < parts.size(); ++i )
        {
            CHECK( inside( parts[ i ], canvas ) );
            if ( l.m_wide )
                CHECK( !overlap( parts[ i ], l.m_hint ) );
            for ( size_t j = i + 1; j < parts.size(); ++j )
                CHECK( !overlap( parts[ i ], parts[ j ] ) );
        }
        CHECK( inside( l.m_list, canvas ) );
        CHECK( !overlap( l.m_list, l.m_title ) );
        CHECK( inside( l.m_whole, canvas ) );
        for ( int s = 1; s < Seats; ++s )
        {
            CHECK( inside( l.m_seat[ s ], l.m_table ) );
            CHECK( !overlap( l.m_seat[ s ], l.m_trick ) );
        }
        CHECK( inside( l.m_trick, l.m_table ) );
        // The hand's cards up to twelve with the better ones raised; a trick's cards of at least 90.
        CHECK( l.m_hand.m_h >= l.m_widest * CardRatio + 12.0f + 24.0f );
        const CrossT cross = crossLayout( l.m_trick, l.m_trickW );
        CHECK( cross.m_card[ 0 ].m_w >= 90.0f );
        for ( int s = 0; s < Seats; ++s )
            CHECK( inside( cross.m_card[ s ], l.m_trick ) );
        CHECK( l.m_info.m_h >= ( l.m_wide ? 300.0f : 200.0f ) );
    }
}

/** @brief Test: the rectangles of „Blatt eingeben“, the evening log and the first start stay on the canvas and apart
 *         in every size. */
TEST_CASE( "canvas: the hand entry's, the log's and the intro's rectangles stay on the canvas and apart" )
{
    for ( const auto &size : Sizes )
    {
        const CanvasFitT fit    = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        const RectT      canvas = { 0.0f, 0.0f, fit.m_w, fit.m_h };
        auto             apart  = [&]( const std::vector<RectT> &parts, RectT hint )
        {
            for ( size_t i = 0; i < parts.size(); ++i )
            {
                CHECK( inside( parts[ i ], canvas ) );
                CHECK( !overlap( parts[ i ], hint ) );
                for ( size_t j = i + 1; j < parts.size(); ++j )
                    CHECK( !overlap( parts[ i ], parts[ j ] ) );
            }
        };
        const HandEntryLayoutT e = handEntryLayout( fit );
        apart( { e.m_back, e.m_title, e.m_grid, e.m_leader, e.m_actions, e.m_verdict }, e.m_hint );
        CHECK( e.m_verdict.m_h >= 300.0f );
        // The 24 cards of a deck with nines at least 78 wide in landscape, 70 in portrait (its panel's margins of 16
        // taken off).
        const float least = e.m_wide ? 78.0f : 70.0f;
        CHECK( bestGrid( 24, inset( e.m_grid, 16.0f, 16.0f ), 130.0f, 10.0f )[ 0 ].m_w >= least );
        const CodeLayoutT c = codeLayout( fit );
        apart( { c.m_back, c.m_title, c.m_code, c.m_info, c.m_keys, c.m_actions }, c.m_hint );
        CHECK( c.m_info.m_h >= 280.0f );
        CHECK( ( c.m_keys.m_w - 7.0f * 8.0f ) / 8.0f >= 64.0f ); // a key as wide as a finger
        CHECK( ( c.m_keys.m_h - 3.0f * 8.0f ) / 4.0f >= 64.0f );
        const LogLayoutT g = logLayout( fit );
        apart( { g.m_back, g.m_title, g.m_list, g.m_entry }, g.m_hint );
        // Two fields, the number pad with keys of 64 and a row of actions fit the entry's panel.
        CHECK( g.m_entry.m_h >= 2 * 20.0f + 106.0f + 14.0f + keypadHeight( 64.0f ) + 14.0f + 56.0f );
        const IntroLayoutT n = introLayout( fit );
        apart( { n.m_back, n.m_visual, n.m_text, n.m_dots, n.m_actions }, n.m_hint );
        CHECK( n.m_text.m_h >= 240.0f );
        CHECK( n.m_actions.m_h >= 3 * 56.0f + 2 * 12.0f ); // the placement, the Kartenwerte, the Einstieg
    }
}
