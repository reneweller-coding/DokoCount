/** @file Screens.cpp
 *  @brief The screens around the lessons: the title, the first start (three pages) and the evening log, in the
 *         look of 1.4 on the canvas of the frame (Layout.h: introLayout(), logLayout()).
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <sstream>

#if defined( __ANDROID__ )
#include <android_native_app_glue.h>
extern "C" struct android_app *GetAndroidApp( void );
#endif

namespace app
{

namespace
{
std::string g_exportFolder; ///< automatic runs: the folder of the profile instead of the user's documents
} // namespace

void App::setExportFolder( const std::string &folder )
{
    g_exportFolder = folder;
}

std::string App::exportFolder()
{
    if ( !g_exportFolder.empty() )
        return g_exportFolder;
#if defined( __ANDROID__ )
    const char *dir = GetAndroidApp()->activity->externalDataPath;
    return std::string( dir ? dir : "." );
#else
    const char *home = std::getenv( "USERPROFILE" );
    if ( !home )
        home = std::getenv( "HOME" );
    return std::string( home ? home : "." ) + "/Documents";
#endif
}

void App::title()
{
    if ( m_titleArt.id == 0 )
    {
        m_titleArt  = LoadTexture( "title/title_art.jpg" );
        m_titleLogo = LoadTexture( "title/logo.png" );
        SetTextureFilter( m_titleArt, TEXTURE_FILTER_BILINEAR );
        SetTextureFilter( m_titleLogo, TEXTURE_FILTER_BILINEAR );
    }
    const float w = m_ui.canvasWidth(), h = m_ui.canvasHeight();
    const bool  wide = m_ui.layer() == CanvasE::LANDSCAPE;
    // The picture: in landscape the left part at full height, melting into the felt to the right; in portrait the top
    // part, melting into the felt below. Then the logo, the line and the main action on the felt.
    const float     aw  = static_cast<float>( m_titleArt.width ), ah = static_cast<float>( m_titleArt.height );
    const Rectangle all = { 0.0f, 0.0f, aw, ah };
    float           cx = w * 0.5f, top = 0.0f, logoW = 0.0f;
    // The last part of the picture is drawn in strips of falling opacity, so that the felt shows through; the first
    // part too when the canvas does not reach the window's edge (a window wider than 16:9).
    auto fade = [&]( Rectangle source, Rectangle dest, bool across, float length, float lead )
    {
        const float full = across ? dest.width : dest.height, cut = full - length;
        const float k    = ( across ? source.width : source.height ) / full;
        auto part = [&]( float from, float to, float alpha )
        {
            const Rectangle s = across ? Rectangle{ source.x + from * k, source.y, ( to - from ) * k, source.height }
                                       : Rectangle{ source.x, source.y + from * k, source.width, ( to - from ) * k };
            const Rectangle d = across ? Rectangle{ dest.x + from, dest.y, to - from, dest.height }
                                       : Rectangle{ dest.x, dest.y + from, dest.width, to - from };
            DrawTexturePro( m_titleArt, s, d, { 0, 0 }, 0.0f, Fade( WHITE, alpha ) );
        };
        part( lead, cut, 1.0f );
        const int strips = 48;
        for ( int i = 0; i < strips; ++i )
        {
            const float t = ( i + 0.5f ) / strips, a = 1.0f - t * t * ( 3.0f - 2.0f * t );
            part( cut + length * i / strips, cut + length * ( i + 1 ) / strips, a );
            if ( lead > 0.0f )
                part( lead * ( strips - 1 - i ) / strips, lead * ( strips - i ) / strips, a );
        }
    };
    if ( wide )
    {
        const float artW = std::min( h * aw / ah, w * 0.62f );
        fade( { 0.0f, 0.0f, std::min( aw, artW * ah / h ), ah }, { 0.0f, 0.0f, artW, h }, true, 260.0f,
              m_ui.fit().m_x > 1.0f ? 140.0f : 0.0f );
        cx    = artW + ( w - artW ) * 0.5f;
        top   = h * 0.5f - 170.0f;
        logoW = std::min( 460.0f, w - artW - 80.0f );
    }
    else
    {
        const float artH = 760.0f, artW = artH * aw / ah;
        fade( all, { ( w - artW ) * 0.5f, 0.0f, artW, artH }, false, 220.0f, 0.0f );
        top   = artH - 10.0f;
        logoW = w - 120.0f;
    }
    float y = top;
    if ( m_titleLogo.id != 0 )
    {
        const float lh = logoW * static_cast<float>( m_titleLogo.height ) / static_cast<float>( m_titleLogo.width );
        DrawTexturePro( m_titleLogo, { 0.0f, 0.0f, static_cast<float>( m_titleLogo.width ),
                                       static_cast<float>( m_titleLogo.height ) },
                        { cx - logoW * 0.5f, y, logoW, lh }, { 0, 0 }, 0.0f, WHITE );
        y += lh + 22.0f;
    }
    else
    {
        m_ui.draw( m_ui.text( "app.title" ), cx, y, 72.0f, theme::TitleGold, AlignE::CENTRE, FontE::TITLE );
        y += 96.0f;
    }
    m_ui.draw( m_ui.text( "title.tagline" ), cx, y, wide ? 24.0f : 32.0f, theme::Soft, AlignE::CENTRE );
    const float     pillW = wide ? 300.0f : w - 160.0f, pillH = wide ? 64.0f : 88.0f;
    const Rectangle go    = { cx - pillW * 0.5f, wide ? y + 90.0f : h - 200.0f, pillW, pillH };
    const bool      hit   = m_ui.pill( go, m_ui.text( "title.go" ), PillE::PRIMARY, IconE::PLAYER_PLAY, true,
                                       wide ? 24.0f : 32.0f );
    m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.start" ) },
                     { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.quit" ) } } );
    // Enter, the space bar and A tap „Los geht's“ (the main action; Alt+Enter is the fullscreen and starts nothing), a
    // tap anywhere starts too.
    if ( hit || ( m_ui.released() && !m_ui.dragged() && !m_options.m_autoplay ) )
    {
        UnloadTexture( m_titleArt );
        UnloadTexture( m_titleLogo );
        m_titleArt  = {};
        m_titleLogo = {};
        m_screen    = m_afterTitle;
    }
}

void App::intro()
{
    const IntroLayoutT l    = introLayout( m_ui.fit() );
    const bool         wide = l.m_wide;
    const int          page = std::clamp( m_introPage, 0, 2 );
    if ( page > 0 && m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        --m_introPage;
        return;
    }
    const std::string key = "intro." + std::to_string( page + 1 );

    // The picture: on the first page a taste of the cards as a fan, then a ring with the page's sign and its chips.
    const RectT v = l.m_visual;
    if ( page == 0 )
    {
        const float cw   = wide ? 150.0f : 150.0f;
        const float fanH = cw * CardRatio + 40.0f;
        const RectT area = { v.m_x, v.m_y + ( v.m_h - fanH ) * 0.5f, v.m_w, fanH };
        const FanT  fan  = fanLayout( 4, area, cw, cw, 12.0f, 18.0f );
        const char *show[] = { "CQ", "HT", "DA", "CJ" };
        for ( int i = 0; i < 4; ++i )
        {
            const Rectangle box = rectOf( fan.m_cards[ i ] );
            m_ui.shadow( box, 10.0f, 18.0f, 0.35f, 6.0f );
            drawCardTurned( m_ui, *doko::parseCard( show[ i ] ), box, fan.m_angles[ i ], WHITE, 0.0f, 0.0f );
        }
    }
    else
    {
        const float   r = wide ? 104.0f : 112.0f;
        const Vector2 c = { v.m_x + v.m_w * 0.5f, v.m_y + v.m_h * 0.5f - ( wide ? 36.0f : 30.0f ) };
        m_ui.progressRing( c, r, page == 1 ? 0.6f : 1.0f, "" );
        m_ui.icon( page == 1 ? IconE::HAND_FINGER : IconE::TARGET_ARROW, c, r * 0.9f, theme::GoldText );
        const int   chips = page == 1 ? 3 : 1;
        const float h     = wide ? 36.0f : 42.0f;
        float       total = 0.0f;
        for ( int i = 0; i < chips; ++i )
            total += m_ui.chipWidth( m_ui.text( "intro.chip." + std::to_string( page ) + std::to_string( i ) ),
                                     IconE::NONE, h ) +
                     ( i > 0 ? 10.0f : 0.0f );
        float x = c.x - total * 0.5f;
        for ( int i = 0; i < chips; ++i )
        {
            const std::string chip = m_ui.text( "intro.chip." + std::to_string( page ) + std::to_string( i ) );
            x += m_ui.chip( x, c.y + r + 26.0f, chip, IconE::NONE, i == 0 ? ChipE::GOLDEN : ChipE::NEUTRAL,
                            AlignE::LEFT, h ) +
                 10.0f;
        }
    }

    // The title and the text; on the first page the rules in short below.
    const RectT t     = l.m_text;
    const float title = wide ? 44.0f : 52.0f, body = wide ? 22.0f : 26.0f, small = wide ? 19.0f : 22.0f;
    float       y     = t.m_y + ( wide ? std::max( 0.0f, t.m_h * 0.12f ) : 0.0f );
    m_ui.heading( m_ui.text( "intro.step", { std::to_string( page + 1 ) } ), t.m_x, y, wide ? 16.0f : 20.0f,
                  theme::GoldText );
    y += ( wide ? 16.0f : 20.0f ) + 12.0f;
    const std::string heading = m_ui.text( key + ".title" );
    m_ui.draw( heading, t.m_x, y, m_ui.fitted( heading, title, t.m_w, FontE::TITLE ), theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    y += title * 1.3f;
    y += m_ui.drawWrapped( m_ui.text( key + ".text" ), t.m_x, y, t.m_w, body, theme::Cream ) + 16.0f;
    if ( page == 0 )
        m_ui.drawWrapped( m_ui.text( "intro.basics" ), t.m_x, y, t.m_w, small, theme::Soft );

    // Where in the three pages the player is, the dots on a faint line; a tap on a dot's box (a finger's width,
    // Layout.h) goes to its page, for the pointer only (the gamepad has „Weiter“ and B).
    DrawLineEx( middleOf( l.m_dot[ 0 ] ), middleOf( l.m_dot[ 2 ] ), 2.0f, Fade( theme::Soft, 0.16f ) );
    for ( int i = 0; i < 3; ++i )
    {
        const Vector2 c = middleOf( l.m_dot[ i ] );
        if ( i == page )
            DrawRectangleRounded( { c.x - 12.0f, c.y - 6.0f, 24.0f, 12.0f }, 1.0f, 12, theme::Gold );
        else
            DrawCircleV( c, 6.0f, Fade( theme::Soft, 0.4f ) );
        if ( i != page && m_ui.tapped( rectOf( l.m_dot[ i ] ), TargetE::NONE ) )
            m_introPage = i;
    }
    // A drag sideways over the picture, the text or the dots turns the page (Input.h: swipeOf()); the last page's
    // choices stay a tap.
    if ( m_ui.pointerReleased() && m_ui.dragged() )
    {
        const Vector2 from = m_ui.pressPoint(), to = m_ui.pointer();
        const bool    over = CheckCollisionPointRec( from, rectOf( l.m_visual ) ) ||
                          CheckCollisionPointRec( from, rectOf( l.m_text ) ) ||
                          CheckCollisionPointRec( from, rectOf( l.m_dots ) );
        const int turn = over ? swipeOf( to.x - from.x, to.y - from.y ) : 0;
        if ( turn != 0 && page + turn >= 0 && page + turn <= 2 )
            m_introPage = page + turn;
    }

    // The actions: „Weiter“, on the last page the placement (the main action), the first lesson or the Einstieg.
    const RectT a     = l.m_actions;
    const float pillH = wide ? 60.0f : 80.0f, size = wide ? 0.0f : 28.0f;
    const Rectangle top    = { a.m_x, a.m_y, wide ? std::min( a.m_w, 420.0f ) : a.m_w, pillH };
    const Rectangle middle = { a.m_x, a.m_y + ( a.m_h - pillH ) * 0.5f, top.width, pillH };
    const Rectangle bottom = { a.m_x, a.m_y + a.m_h - pillH, top.width, pillH };
    m_ui.preferFocus();
    if ( page < 2 )
    {
        if ( m_ui.pill( bottom, m_ui.text( "ui.continue" ), PillE::PRIMARY, IconE::CHEVRON_RIGHT, true, size ) )
            ++m_introPage;
    }
    else
    {
        if ( m_ui.pill( top, m_ui.text( "intro.placement" ), PillE::PRIMARY, IconE::TARGET_ARROW, true, size ) )
            startSession( "A0" );
        if ( m_ui.pill( middle, m_ui.text( "intro.start" ), PillE::SECONDARY, IconE::PLAYER_PLAY, true, size ) )
            startSession( "A1" );
        // Who does not know the game yet: the course Einstieg first; „Weiter lernen“ keeps to it until it is through.
        if ( m_ui.pill( bottom, m_ui.text( "intro.novice" ), PillE::SECONDARY, IconE::FLOWER, true, size ) )
        {
            m_progress.m_choices[ "beginner" ] = "1";
            save();
            startSession( "E1" );
        }
    }
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.press" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) },
                           m_ui.text( page > 0 ? "hint.back" : "intro.skip" ) } },
                       l.m_hint.m_x );
}

void App::logScreen()
{
    const LogLayoutT l    = logLayout( m_ui.fit() );
    const bool       wide = l.m_wide;
    if ( m_ui.toolButton( middleOf( l.m_back ), IconE::CHEVRON_LEFT, "", false, l.m_back.m_w ) )
    {
        m_screen = ScreenE::HOME; // back to „Mehr“
        return;
    }
    const float title = wide ? 30.0f : 36.0f, small = wide ? 17.0f : 20.0f, label = wide ? 20.0f : 24.0f;
    m_ui.draw( m_ui.text( "log.title" ), l.m_title.m_x, l.m_title.m_y - 2.0f, title, theme::TitleGold, AlignE::LEFT,
               FontE::TITLE );
    m_ui.draw( m_ui.text( "log.about" ), l.m_title.m_x, l.m_title.m_y + title * 1.25f,
               m_ui.fitted( m_ui.text( "log.about" ), small, l.m_title.m_w ), theme::Soft );

    // The entries, the newest first, each with its verdict as a chip: exact in mint, else how far off in amber.
    const auto &log = m_progress.m_log;
    {
        const Rectangle box   = rectOf( l.m_list );
        int             exact = 0;
        for ( const trainer::LogEntryT &e : log )
            exact += e.m_own == e.m_actual ? 1 : 0;
        float top = m_ui.panel( box, m_ui.text( "log.list" ) ) + 4.0f;
        if ( !log.empty() )
        {
            m_ui.chip( box.x + box.width - 20.0f, box.y + 12.0f,
                       m_ui.text( "log.summary", { std::to_string( exact ), std::to_string( log.size() ) } ),
                       IconE::CHECK, ChipE::MINT, AlignE::RIGHT, wide ? 32.0f : 36.0f );
        }
        const RectT view = { box.x + 12.0f, top, box.width - 24.0f, box.y + box.height - 12.0f - top };
        m_ui.beginScroll( rectOf( view ), m_logHeight, m_logScroll );
        const float rowH  = wide ? 58.0f : 68.0f;
        const float start = view.m_y + m_logScroll;
        float       y     = start;
        if ( log.empty() )
            y += m_ui.drawWrapped( m_ui.text( "log.empty" ), view.m_x + 8.0f, y + 6.0f, view.m_w - 16.0f, label,
                                   theme::Soft ) +
                 12.0f;
        for ( size_t k = log.size(); k-- > 0; )
        {
            const trainer::LogEntryT &e = log[ k ];
            const Rectangle           row = { view.m_x, y, view.m_w, rowH - 6.0f };
            DrawRectangleRounded( row, 2.0f * 14.0f / row.height, 10, theme::Glass );
            m_ui.draw( dateOf( e.m_day ), row.x + 14.0f, row.y + ( row.height - small ) * 0.5f - 1.0f, small,
                       theme::Mute, AlignE::LEFT, FontE::MEDIUM );
            const std::string text =
                m_ui.text( "log.row", { std::to_string( e.m_own ), std::to_string( e.m_actual ) } );
            const int         off  = e.m_own - e.m_actual;
            const std::string verdict = off == 0 ? m_ui.text( "log.exact" )
                                                 : m_ui.text( "log.off", { ( off > 0 ? "+" : "−" ) +
                                                                           std::to_string( std::abs( off ) ) } );
            const float chipH = wide ? 32.0f : 36.0f;
            const float chipW = m_ui.chip( row.x + row.width - 12.0f, row.y + ( row.height - chipH ) * 0.5f, verdict,
                                           off == 0 ? IconE::CHECK : IconE::NONE, off == 0 ? ChipE::MINT : ChipE::AMBER,
                                           AlignE::RIGHT, chipH );
            const float tx = row.x + 14.0f + ( wide ? 74.0f : 84.0f );
            m_ui.draw( text, tx, row.y + ( row.height - label ) * 0.5f - 1.0f,
                       m_ui.fitted( text, label, row.x + row.width - 24.0f - chipW - tx ), theme::Cream );
            y += rowH;
        }
        m_logHeight = y - start;
        m_ui.endScroll( m_logScroll );
    }

    // The new entry: the two fields (a tap chooses one), the number pad, „Eintragen“ and „Letzten löschen“.
    {
        const Rectangle box   = rectOf( l.m_entry );
        const float     pad   = 20.0f;
        float           y     = m_ui.panel( box, m_ui.text( "log.new" ) ) + 6.0f;
        const float     w     = box.width - 2.0f * pad;
        const float     fh    = wide ? 72.0f : 88.0f, pillH = wide ? 56.0f : 72.0f;
        const float     colW  = ( w - 16.0f ) * 0.5f;
        for ( int f = 0; f < 2; ++f )
        {
            const bool      on    = m_logActualField == ( f == 1 );
            const float     fx    = box.x + pad + f * ( colW + 16.0f );
            m_ui.heading( m_ui.text( f == 0 ? "log.own" : "log.actual" ), fx + 4.0f, y, small, theme::Mute );
            const Rectangle field = { fx, y + small + 8.0f, colW, fh };
            DrawRectangleRounded( field, 0.36f, 12, Fade( theme::FeltDark, 0.55f ) );
            DrawRectangleRoundedLinesEx( field, 0.36f, 12, on ? 2.5f : 1.0f, on ? theme::Gold : theme::Line );
            const std::string &v      = f == 0 ? m_logOwn : m_logActual;
            const float        digits = wide ? 38.0f : 46.0f;
            const float        tw     = m_ui.width( v, digits, FontE::MEDIUM );
            m_ui.draw( v, field.x + field.width * 0.5f, field.y + ( fh - digits ) * 0.5f - 2.0f, digits, theme::Cream,
                       AlignE::CENTRE, FontE::MEDIUM );
            if ( on && std::fmod( m_now, 1.0 ) < 0.6 )
                DrawRectangleRec( { field.x + field.width * 0.5f + tw * 0.5f + 4.0f, field.y + fh * 0.22f, 3.0f,
                                    fh * 0.56f },
                                  theme::Gold );
            if ( m_ui.tapped( field ) )
                m_logActualField = f == 1;
        }
        y += small + 8.0f + fh + 16.0f;
        std::string &entry = m_logActualField ? m_logActual : m_logOwn;
        const bool   ready = !m_logOwn.empty() && !m_logActual.empty();
        bool         add   = false;
        // The keys: 1 2 3 rubber / 4 5 6 0 / 7 8 9 tick (to the next field, or „Eintragen“ when both are filled).
        const float  room  = box.y + box.height - pad - pillH - 16.0f - y;
        float        d     = wide ? 72.0f : 92.0f;
        while ( d > 44.0f && keypadHeight( d ) > room )
            d -= 2.0f;
        const float   ky   = y + std::max( 0.0f, ( room - keypadHeight( d ) ) * 0.4f );
        const KeypadT keys = keypadLayout( { box.x + pad, ky, w, keypadHeight( d ) }, d );
        static const char *const digitsOf[ 12 ] = { "1", "2", "3", "", "4", "5", "6", "0", "7", "8", "9", "" };
        for ( int i = 0; i < 12; ++i )
        {
            if ( i == 3 )
            {
                if ( m_ui.numberKey( keys.m_key[ i ], "", IconE::BACKSPACE, false, keys.m_d, !entry.empty() ) )
                    entry.pop_back();
            }
            else if ( i == 11 )
            {
                // Enter taps the tick while „Eintragen“ cannot yet (to the next field).
                if ( !ready && !entry.empty() )
                    m_ui.markPrimary();
                if ( m_ui.numberKey( keys.m_key[ i ], "", IconE::CHECK, true, keys.m_d, !entry.empty() ) )
                {
                    if ( ready )
                        add = true;
                    else
                        m_logActualField = !m_logActualField;
                }
            }
            else
            {
                if ( i == 0 )
                    m_ui.preferFocus();
                if ( m_ui.numberKey( keys.m_key[ i ], digitsOf[ i ], IconE::NONE, false, keys.m_d ) &&
                     entry.size() < 3 )
                    entry += digitsOf[ i ];
            }
        }
        // The keyboard: digits, the rubber (X on the gamepad); Enter taps the tick or „Eintragen“ (the main action),
        // Tab goes round the fields and keys like the arrows.
        for ( const char c : m_ui.typed() )
            if ( c >= '0' && c <= '9' && entry.size() < 3 )
                entry += c;
        if ( ( m_ui.key( KEY_BACKSPACE ) || m_ui.padPressed( PadE::X ) ) && !entry.empty() )
            entry.pop_back();
        const float     py   = box.y + box.height - pad - pillH;
        const float     main = ( w - 12.0f ) * 0.58f;
        add = m_ui.pill( { box.x + pad, py, main, pillH }, m_ui.text( "log.add" ), PillE::PRIMARY, IconE::PLUS,
                         ready ) ||
              add;
        if ( add && ready )
        {
            m_progress.m_log.push_back( { today(), std::stoi( m_logOwn ), std::stoi( m_logActual ) } );
            if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
                m_progress.m_days.push_back( today() );
            m_logOwn.clear();
            m_logActual.clear();
            m_logActualField = false;
            m_logScroll      = 0.0f;
            save();
        }
        if ( m_ui.pill( { box.x + pad + main + 12.0f, py, w - main - 12.0f, pillH }, m_ui.text( "log.delete" ),
                        PillE::SECONDARY, IconE::TRASH, !log.empty() ) )
        {
            m_progress.m_log.pop_back();
            save();
        }
    }
    if ( wide && m_ui.hintsShown() )
        m_ui.hintLine( { { { PadE::A }, { m_ui.text( "key.digits" ) }, m_ui.text( "hint.digit" ) },
                         { { PadE::X }, { m_ui.text( "key.bksp" ) }, m_ui.text( "hint.delete" ) },
                         { {}, { m_ui.text( "key.enter" ) }, m_ui.text( "log.add" ) },
                         { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
                         { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( "hint.back" ) } },
                       l.m_hint.m_x );
}

} // namespace app
