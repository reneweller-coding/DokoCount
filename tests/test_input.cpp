/** @file test_input.cpp
 *  @brief Tests of the pure parts of the input (Input.h): touch targets and the slop, momentum scrolling, the table's
 *         keys, the scripts of the automatic runs; the keys' and the shoulder buttons' focus (Focus.h); the safe area
 *         of a phone (Canvas.h); the sizes of the layouts' buttons for a finger (Layout.h).
 *  @author DokoCount
 */
#include "doctest.h"

#include "app/Input.h"
#include "app/Layout.h"

#include "raylib.h"

#include <cmath>

using namespace app;

namespace
{

/** The window sizes the layouts are checked in. */
constexpr float Windows[][ 2 ] = { { 720.0f, 1280.0f }, { 1280.0f, 720.0f }, { 1280.0f, 800.0f },
                                   { 1920.0f, 1080.0f }, { 2560.0f, 1080.0f } };

/** @brief Whether a box of the layouts is large enough for a finger (with the slop).
 *  @param[in] r the box
 *  @return true then
 */
bool finger( RectT r )
{
    return touchable( r.m_w, r.m_h );
}

} // namespace

/** @brief Test: the rule of the touch targets: 48 dp on a 360 dp phone are 96 units, the slop leaves 48 visible. */
TEST_CASE( "input: the size of a touch target" )
{
    CHECK( MinTouchUnits == doctest::Approx( 96.0f ) );
    CHECK( MinVisibleTarget == doctest::Approx( 48.0f ) );
    CHECK( touchable( 48.0f, 48.0f ) );
    CHECK( touchable( 56.0f, 300.0f ) );
    CHECK_FALSE( touchable( 40.0f, 100.0f ) );
    CHECK_FALSE( touchable( 100.0f, 44.0f ) );
}

/** @brief Test: a touch hits the box it lies in, else the nearest within the slop, else none. */
TEST_CASE( "input: a touch beside the boxes means the nearest within the slop" )
{
    const std::vector<FocusBoxT> boxes = { { 100, 100, 60, 60, false }, { 200, 100, 60, 60, false } };
    CHECK( touchTarget( boxes, 130, 130, TouchSlop ) == 0 );
    CHECK( touchTarget( boxes, 230, 130, TouchSlop ) == 1 );
    // Between the two, nearer the second.
    CHECK( touchTarget( boxes, 185, 130, TouchSlop ) == 1 );
    CHECK( touchTarget( boxes, 170, 130, TouchSlop ) == 0 );
    // Above, within the slop; and too far off.
    CHECK( touchTarget( boxes, 130, 80, TouchSlop ) == 0 );
    CHECK( touchTarget( boxes, 130, 60, TouchSlop ) == -1 );
    CHECK( touchTarget( {}, 0, 0, TouchSlop ) == -1 );
}

/** @brief Test: a list let go glides on, slows down and rests; past an end it springs back. */
TEST_CASE( "input: momentum scrolling glides, slows and springs back" )
{
    const float least = -1000.0f, dt = 1.0f / 60.0f;
    float       v = -1200.0f, offset = -100.0f;
    float       before = offset;
    for ( int i = 0; i < 30; ++i )
    {
        offset = glideScroll( offset, least, v, dt );
        CHECK( offset <= before ); // it goes on downwards
        before = offset;
    }
    CHECK( std::fabs( v ) < 1200.0f * 0.5f ); // and slows
    for ( int i = 0; i < 600 && v != 0.0f; ++i )
        offset = glideScroll( offset, least, v, dt );
    CHECK( v == 0.0f ); // it rests
    CHECK( offset >= least );
    // Past the top: it springs back to 0 and stays within the overshoot.
    float back = 0.0f;
    offset     = 60.0f;
    for ( int i = 0; i < 120; ++i )
    {
        offset = glideScroll( offset, least, back, dt );
        CHECK( offset <= Overshoot );
    }
    CHECK( offset == doctest::Approx( 0.0f ) );
    // A fast glide into the end is caught there.
    v      = 3000.0f;
    offset = -10.0f;
    for ( int i = 0; i < 240; ++i )
        offset = glideScroll( offset, least, v, dt );
    CHECK( offset == doctest::Approx( 0.0f ) );
}

/** @brief Test: a drag moves a list by the finger's way, past an end only partly and never beyond the overshoot. */
TEST_CASE( "input: dragging a list, with resistance past its ends" )
{
    CHECK( dragScroll( -100.0f, -1000.0f, -50.0f ) == doctest::Approx( -150.0f ) );
    CHECK( dragScroll( 0.0f, -1000.0f, 40.0f ) == doctest::Approx( 40.0f * Rubber ) );
    float offset = 0.0f;
    for ( int i = 0; i < 100; ++i )
        offset = dragScroll( offset, -1000.0f, 30.0f );
    CHECK( offset == doctest::Approx( Overshoot ) );
    CHECK( dragVelocity( 0.0f, -10.0f, 1.0f / 60.0f ) < 0.0f );
    CHECK( dragVelocity( 100.0f, 0.0f, 0.0f ) == doctest::Approx( 100.0f ) );
}

/** @brief Test: the keys of the table: the cards by 1 to 0, Q, W; the letters of the tools. */
TEST_CASE( "input: the keys of the table" )
{
    CHECK( handKeyIndex( KEY_ONE ) == 0 );
    CHECK( handKeyIndex( KEY_NINE ) == 8 );
    CHECK( handKeyIndex( KEY_ZERO ) == 9 );
    CHECK( handKeyIndex( KEY_Q ) == 10 );
    CHECK( handKeyIndex( KEY_W ) == 11 );
    CHECK( handKeyIndex( KEY_KP_3 ) == 2 );
    CHECK( handKeyIndex( KEY_KP_0 ) == 9 );
    CHECK( handKeyIndex( KEY_E ) == -1 );
    CHECK( tableKey( KEY_T ) == TableKeyE::TIP );
    CHECK( tableKey( KEY_S ) == TableKeyE::CRIB );
    CHECK( tableKey( KEY_Z ) == TableKeyE::UNDO );
    CHECK( tableKey( KEY_Y ) == TableKeyE::UNDO ); // the German Z
    CHECK( tableKey( KEY_BACKSPACE ) == TableKeyE::UNDO );
    CHECK( tableKey( KEY_A ) == TableKeyE::CALL );
    CHECK( tableKey( KEY_N ) == TableKeyE::NEXT );
    CHECK( tableKey( KEY_ENTER ) == TableKeyE::NONE );
}

/** @brief Test: the gamepad's script knows its steps. */
TEST_CASE( "input: the gamepad's script" )
{
    for ( const char c : std::string( "udlr<>[]abxyvs." ) )
        CHECK( padStep( c ) );
    CHECK_FALSE( padStep( 'q' ) );
    CHECK_FALSE( padStep( ' ' ) );
}

/** @brief Test: the keyboard's script: keys, characters, modifiers, waits, and the first token not understood. */
TEST_CASE( "input: the keyboard's script" )
{
    std::vector<KeyStepT> steps;
    CHECK( parseKeyScript( "1, enter ctrl+3,shift+tab,alt+enter,.,t,esc,f11,bksp", steps ).empty() );
    REQUIRE( steps.size() == 10 );
    CHECK( steps[ 0 ].m_key == KEY_ONE );
    CHECK( steps[ 0 ].m_char == '1' );
    CHECK( steps[ 1 ].m_key == KEY_ENTER );
    CHECK( steps[ 1 ].m_char == 0 );
    CHECK( steps[ 2 ].m_key == KEY_THREE );
    CHECK( steps[ 2 ].m_ctrl );
    CHECK( steps[ 2 ].m_char == 0 ); // Ctrl types nothing
    CHECK( steps[ 3 ].m_key == KEY_TAB );
    CHECK( steps[ 3 ].m_shift );
    CHECK( steps[ 4 ].m_key == KEY_ENTER );
    CHECK( steps[ 4 ].m_alt );
    CHECK( steps[ 5 ].m_key == 0 ); // a wait
    CHECK( steps[ 6 ].m_key == KEY_T );
    CHECK( steps[ 6 ].m_char == 't' );
    CHECK( steps[ 7 ].m_key == KEY_ESCAPE );
    CHECK( steps[ 8 ].m_key == KEY_F11 );
    CHECK( steps[ 9 ].m_key == KEY_BACKSPACE );
    CHECK( parseKeyScript( "1,hello,2", steps ) == "hello" );
}

/** @brief Test: the pointer's script: its steps, their length and the pointer in each frame. */
TEST_CASE( "input: the pointer's script" )
{
    std::vector<PointerStepT> steps;
    bool                      mouse = true;
    CHECK( parsePointerScript( "t:100,200;p:5 d:0,0,0,100,10;h:50,50,30;w:10,20,-3;r:5,5", steps, mouse ).empty() );
    CHECK_FALSE( mouse );
    REQUIRE( steps.size() == 6 );
    CHECK( pointerScriptLength( steps ) == 3 + 5 + 12 + 31 + 2 + 2 );
    // The tap: down two frames at its point, up in the third.
    CHECK( pointerAt( steps, 0 ).m_down );
    CHECK( pointerAt( steps, 0 ).m_x == doctest::Approx( 100.0f ) );
    CHECK( pointerAt( steps, 1 ).m_down );
    CHECK_FALSE( pointerAt( steps, 2 ).m_down );
    CHECK( pointerAt( steps, 2 ).m_active );
    // The wait keeps the pointer where the tap left it.
    CHECK_FALSE( pointerAt( steps, 4 ).m_down );
    CHECK( pointerAt( steps, 4 ).m_y == doctest::Approx( 200.0f ) );
    // The drag: from its start along the way to its end, then up.
    const long drag = 8;
    CHECK( pointerAt( steps, drag ).m_down );
    CHECK( pointerAt( steps, drag ).m_y == doctest::Approx( 0.0f ) );
    CHECK( pointerAt( steps, drag + 5 ).m_y == doctest::Approx( 50.0f ) );
    CHECK( pointerAt( steps, drag + 10 ).m_y == doctest::Approx( 100.0f ) );
    CHECK( pointerAt( steps, drag + 10 ).m_down );
    CHECK_FALSE( pointerAt( steps, drag + 11 ).m_down );
    // The hold: down for its frames.
    const long hold = drag + 12;
    CHECK( pointerAt( steps, hold + 29 ).m_down );
    CHECK_FALSE( pointerAt( steps, hold + 30 ).m_down );
    // The wheel and the right click for one frame.
    const long wheel = hold + 31;
    CHECK( pointerAt( steps, wheel ).m_wheel == doctest::Approx( -3.0f ) );
    CHECK( pointerAt( steps, wheel + 1 ).m_wheel == doctest::Approx( 0.0f ) );
    CHECK( pointerAt( steps, wheel + 2 ).m_right );
    // Before and after the script it is not active.
    CHECK_FALSE( pointerAt( steps, -1 ).m_active );
    CHECK_FALSE( pointerAt( steps, pointerScriptLength( steps ) ).m_active );
    // The mouse, and steps not understood.
    CHECK( parsePointerScript( "mouse;t:1,2", steps, mouse ).empty() );
    CHECK( mouse );
    CHECK( parsePointerScript( "t:1,2;x:3", steps, mouse ) == "x:3" );
    CHECK( parsePointerScript( "d:1,2,3", steps, mouse ) == "d:1,2,3" );
}

/** @brief Test: Tab goes round the boxes in reading order, Shift+Tab back; down from a button reaches the hand. */
TEST_CASE( "input: Tab, Shift+Tab and down into the hand" )
{
    // 0 1     (a row of buttons)
    //   2     (a button below the right one)
    // 3 4 5   (a hand of cards, far below at the left)
    const std::vector<FocusBoxT> boxes = { { 100, 100, 80, 50, false }, { 600, 100, 80, 50, false },
                                           { 1000, 300, 80, 50, false }, { 100, 600, 50, 150, true },
                                           { 150, 600, 50, 150, true }, { 200, 600, 50, 150, true } };
    CHECK( tabFocus( boxes, -1, 1 ) == 0 );
    CHECK( tabFocus( boxes, -1, -1 ) == 5 );
    CHECK( tabFocus( boxes, 0, 1 ) == 1 );
    CHECK( tabFocus( boxes, 1, 1 ) == 2 );
    CHECK( tabFocus( boxes, 2, 1 ) == 3 );
    CHECK( tabFocus( boxes, 5, 1 ) == 0 );
    CHECK( tabFocus( boxes, 0, -1 ) == 5 );
    CHECK( tabFocus( {}, 0, 1 ) == -1 );
    // The button at the far right has nothing below it: down goes into the hand, to the card nearest beside it.
    CHECK( nextFocus( boxes, 2, 0, 1 ) == 5 );
    // From the hand up leaves it.
    CHECK( !boxes[ nextFocus( boxes, 4, 0, -1 ) ].m_card );
}

/** @brief Test: the safe area of a phone: the system's margins, and a margin where the canvas reaches an edge. */
TEST_CASE( "input: the safe area keeps the canvas off a phone's edges" )
{
    // A 9:16 phone (the canvas fills it): every edge gets the margin, the canvas shrinks a little and stays inside.
    const InsetsT    none;
    const InsetsT    safe = safeInsets( CanvasE::LANDSCAPE, 1080.0f, 1920.0f, none, 0.025f );
    const CanvasFitT fit  = fitCanvas( CanvasE::LANDSCAPE, 1080.0f, 1920.0f, safe );
    CHECK( safe.m_left == doctest::Approx( 27.0f ) );
    CHECK( fit.m_x >= 27.0f - 0.01f );
    CHECK( fit.m_x + fit.m_w * fit.m_scale <= 1080.0f - 27.0f + 0.01f );
    CHECK( fit.m_layer == CanvasE::PORTRAIT );
    // A 20:9 phone: the letterbox keeps the top and the bottom clear, so only the sides get the margin.
    const InsetsT tall = safeInsets( CanvasE::LANDSCAPE, 1080.0f, 2400.0f, none, 0.025f );
    CHECK( tall.m_top == doctest::Approx( 0.0f ) );
    CHECK( tall.m_left == doctest::Approx( 27.0f ) );
    // A cutout reported by the system stays clear.
    InsetsT cut;
    cut.m_top             = 100.0f;
    const CanvasFitT down = fitCanvas( CanvasE::LANDSCAPE, 1080.0f, 2400.0f, safeInsets( CanvasE::LANDSCAPE, 1080.0f,
                                                                                         2400.0f, cut, 0.025f ) );
    CHECK( down.m_y >= 100.0f );
}

/** @brief Test: the buttons of the layouts are large enough for a finger in every size (with the slop). */
TEST_CASE( "input: the layouts' buttons are large enough for a finger" )
{
    for ( const auto &size : Windows )
    {
        const CanvasFitT fit = fitCanvas( CanvasE::LANDSCAPE, size[ 0 ], size[ 1 ] );
        CAPTURE( size[ 0 ] );
        CAPTURE( size[ 1 ] );
        const TableLayoutT t = tableLayout( fit );
        CHECK( finger( t.m_back ) );
        CHECK( finger( t.m_call ) );
        for ( const RectT &r : t.m_tools )
            CHECK( finger( r ) );
        CHECK( finger( reserveLayout( fit ).m_back ) );
        CHECK( finger( resultLayout( fit ).m_back ) );
        CHECK( finger( lessonLayout( fit ).m_back ) );
        const ReviewLayoutT r = reviewLayout( fit );
        CHECK( finger( r.m_back ) );
        CHECK( finger( r.m_replay ) );
        CHECK( r.m_tools.m_h + 2.0f * TouchSlop >= MinTouchUnits );
        const HandEntryLayoutT h = handEntryLayout( fit );
        CHECK( finger( h.m_back ) );
        CHECK( h.m_actions.m_h + 2.0f * TouchSlop >= MinTouchUnits );
        CHECK( finger( logLayout( fit ).m_back ) );
        CHECK( finger( introLayout( fit ).m_back ) );
        // The navigation: the rail's or the bar's items.
        const AreaLayoutT a = areaLayout( fit, false );
        if ( fit.m_layer == CanvasE::LANDSCAPE )
            CHECK( a.m_nav.m_w - 24.0f >= MinVisibleTarget );
        else
            CHECK( touchable( a.m_nav.m_w / 5.0f, a.m_nav.m_h ) );
        // The number pad of a lesson at its least size (Lesson.cpp: 54 landscape, 66 portrait).
        const KeypadT k = keypadLayout( { 0, 0, fit.m_layer == CanvasE::LANDSCAPE ? 328.0f : 664.0f, 400.0f },
                                        fit.m_layer == CanvasE::LANDSCAPE ? 54.0f : 66.0f );
        CHECK( touchable( k.m_d, k.m_d ) );
        // A hand of twelve cards: the strips are narrow, but a card is played also by dragging it or by its key,
        // and a long press shows it large; the strip is at least 40 wide and a whole card high.
        const FanT fan = fanLayout( 12, t.m_hand, t.m_widest, t.m_narrowest );
        CHECK( fan.m_step >= 40.0f );
        CHECK( fan.m_h + 2.0f * TouchSlop >= MinTouchUnits );
    }
}
