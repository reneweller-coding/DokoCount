/** @file Notebook.cpp
 *  @brief The pages „Kladde“ and „Statistik“ of the home screen (docs/PLAN_1.4.md sections 3 and 4): glass panels in
 *         one column in portrait, in rows and columns in landscape; the page scrolls (wheel, dragging, the gamepad's
 *         focus), nothing is cut off.
 *
 *  Kladde: the hit rate of every lesson as a small tile in a row per course (its tint and bar the share right, gold
 *  rimmed when mastered; a tap opens the course's lessons), the overview (the most common mistake, the probes, the
 *  real table), the charts of the estimates of the course „Blatt“ and of the games of the day, and the twelve badges
 *  as medals (earned ones gold, the others dim; a tap or the focus shows what earns them).
 *
 *  Statistik: the rating with the games and tournaments, the share of right counts per week as a curve with its grid
 *  and axes, the error profile with every reason and its advice, the Bilanz gegen die Figuren (all eight) and the
 *  games by rules and opponents.
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <functional>

namespace app
{

namespace
{

/** All badges in the order of the notebook. */
const char *const Badges[] = { "fuchs", "doppelkopf", "karlchen", "schwarz", "serie7", "augen",
                               "karten", "partner", "blatt",     "probe",   "tag",    "spiel" };

constexpr int   BadgeCount = static_cast<int>( sizeof( Badges ) / sizeof( Badges[ 0 ] ) ); ///< the badges
constexpr char  Courses[]  = { 'E', 'A', 'K', 'P', 'B', 'S', 'T' }; ///< the courses in the order of the rows
constexpr int   CourseRows = static_cast<int>( sizeof( Courses ) ); ///< the rows of the hit rates
constexpr float PanelFoot  = 20.0f; ///< the space below a panel's content
constexpr float PanelPad   = 20.0f; ///< the space at a panel's sides

/** The sizes of the two pages in one orientation. */
struct NoteLookT
{
    float m_title;  ///< the page's title (Fraunces)
    float m_sub;    ///< the line below it
    float m_label;  ///< names and titles of entries
    float m_body;   ///< running text
    float m_small;  ///< secondary text, axis labels
    float m_value;  ///< a number in a small tile
    float m_gap;    ///< between two panels
};

/** @brief The sizes for an orientation.
 *  @param[in] wide the landscape canvas
 *  @return the sizes: landscape nothing under 16, portrait a fifth or so larger (the canvas is 720 wide)
 */
NoteLookT noteLook( bool wide )
{
    if ( wide )
        return { 40.0f, 20.0f, 20.0f, 19.0f, 16.0f, 24.0f, 18.0f };
    return { 48.0f, 24.0f, 24.0f, 22.0f, 20.0f, 28.0f, 18.0f };
}

/** @brief The roundness raylib wants for a corner radius on a box.
 *  @param[in] box the box
 *  @param[in] radius the corner radius
 *  @return the roundness, 0 to 1
 */
float roundOf( Rectangle box, float radius )
{
    return std::clamp( 2.0f * radius / std::max( 1.0f, std::min( box.width, box.height ) ), 0.0f, 1.0f );
}

/** @brief Draws a badge as a medal: earned a gold disc with ribbons and its emblem, not yet earned a faint ring
 *         with the emblem as a shadow.
 *  @param[in] ui the shared parts (font, pips)
 *  @param[in] badge the index in Badges
 *  @param[in] c the centre
 *  @param[in] r the radius
 *  @param[in] earned whether it has been earned
 */
void drawMedal( const Ui &ui, int badge, Vector2 c, float r, bool earned )
{
    const Color ribbons[] = { { 176, 64, 52, 255 }, { 52, 96, 160, 255 }, { 60, 130, 80, 255 } };
    const Color ink       = earned ? Color{ 110, 72, 18, 255 } : Fade( theme::Soft, 0.32f );
    if ( earned )
    {
        // Two ribbon tails behind, a shadow, the rim and the face.
        const Color band = ribbons[ badge % 3 ];
        DrawTriangle( { c.x - 0.15f * r, c.y + 0.4f * r }, { c.x - 0.7f * r, c.y + 1.25f * r },
                      { c.x - 0.25f * r, c.y + 1.1f * r }, band );
        DrawTriangle( { c.x + 0.15f * r, c.y + 0.4f * r }, { c.x + 0.25f * r, c.y + 1.1f * r },
                      { c.x + 0.7f * r, c.y + 1.25f * r }, band );
        DrawCircleV( { c.x + 2.0f, c.y + 4.0f }, r, Fade( BLACK, 0.3f ) );
        DrawCircleV( c, r, Color{ 196, 146, 52, 255 } );
        DrawCircleV( c, r * 0.86f, theme::Gold );
        DrawRing( c, r * 0.70f, r * 0.74f, 0.0f, 360.0f, 36, Fade( Color{ 150, 100, 30, 255 }, 0.6f ) );
        DrawCircleV( { c.x - 0.3f * r, c.y - 0.35f * r }, r * 0.22f, Fade( WHITE, 0.25f ) ); // a glint
    }
    else
    {
        DrawCircleV( c, r, Fade( BLACK, 0.12f ) );
        DrawRing( c, r - 2.5f, r, 0.0f, 360.0f, 40, Fade( theme::Soft, 0.35f ) );
    }
    const float s = r * 0.55f; // the emblem's scale
    switch ( badge )
    {
    case 0: // Fuchs: a fox's head, a broad triangle with two ears.
        DrawTriangle( { c.x - s, c.y - 0.45f * s }, { c.x, c.y + 0.85f * s }, { c.x + s, c.y - 0.45f * s }, ink );
        DrawTriangle( { c.x - s, c.y - 0.45f * s }, { c.x - 0.45f * s, c.y - 0.45f * s }, { c.x - 0.8f * s, c.y - s },
                      ink );
        DrawTriangle( { c.x + 0.45f * s, c.y - 0.45f * s }, { c.x + s, c.y - 0.45f * s }, { c.x + 0.8f * s, c.y - s },
                      ink );
        break;
    case 1: // Doppelkopf: the 40 of a big trick.
        ui.draw( "40", c.x, c.y - 0.85f * s, 1.7f * s, ink, AlignE::CENTRE, FontE::SEMIBOLD );
        break;
    case 2: // Karlchen: the Kreuz of the Kreuz-Bube.
        ui.drawPip( PipE::CLUBS, c, 1.8f * s, ink );
        break;
    case 3: // Schwarz: every trick, a full dark disc.
        DrawCircleV( c, 0.75f * s, earned ? Color{ 40, 32, 24, 255 } : ink );
        break;
    case 4: // Eine Woche: seven dots in an arc.
        for ( int i = 0; i < 7; ++i )
        {
            const float a = 3.14159f * ( 1.1f + 0.8f * i / 6.0f );
            DrawCircleV( { c.x + std::cos( a ) * 0.85f * s, c.y + 0.3f * s + std::sin( a ) * 0.85f * s }, 0.16f * s,
                         ink );
        }
        break;
    case 5: // Augenzähler: an eye.
        DrawEllipse( static_cast<int>( c.x ), static_cast<int>( c.y ), 1.0f * s, 0.55f * s, ink );
        DrawCircleV( c, 0.38f * s, earned ? theme::Gold : Fade( BLACK, 0.3f ) );
        DrawCircleV( c, 0.2f * s, ink );
        break;
    case 6: // Kartengedächtnis: three cards fanned.
        for ( int i = -1; i <= 1; ++i )
            DrawRectanglePro( { c.x, c.y + 0.7f * s, 0.75f * s, 1.15f * s }, { 0.375f * s, 1.25f * s }, 18.0f * i,
                              i == 0 ? ink : Fade( ink, 0.75f ) );
        break;
    case 7: // Menschenkenner: two heads side by side.
        for ( int i = -1; i <= 1; i += 2 )
        {
            DrawCircleV( { c.x + i * 0.42f * s, c.y - 0.3f * s }, 0.3f * s, ink );
            DrawCircleSector( { c.x + i * 0.42f * s, c.y + 0.75f * s }, 0.55f * s, 180.0f, 360.0f, 16, ink );
        }
        break;
    case 8: // Blattleser: a card with a Herz.
        DrawRectangleRounded( { c.x - 0.55f * s, c.y - 0.8f * s, 1.1f * s, 1.6f * s }, 0.25f, 6, ink );
        ui.drawPip( PipE::HEARTS, c, 0.9f * s, earned ? theme::Gold : Fade( BLACK, 0.3f ) );
        break;
    case 9: // Probe bestanden: a tick.
        DrawLineEx( { c.x - 0.7f * s, c.y }, { c.x - 0.15f * s, c.y + 0.55f * s }, 0.28f * s, ink );
        DrawLineEx( { c.x - 0.15f * s, c.y + 0.55f * s }, { c.x + 0.8f * s, c.y - 0.6f * s }, 0.28f * s, ink );
        break;
    case 11: // Spielführer: a trick, four small cards in a cross.
        for ( int i = 0; i < 4; ++i )
        {
            const float a = 3.14159f * 0.5f * i;
            DrawRectanglePro( { c.x + std::cos( a ) * 0.5f * s, c.y + std::sin( a ) * 0.5f * s, 0.5f * s, 0.75f * s },
                              { 0.25f * s, 0.375f * s }, 90.0f * i, i == 0 ? ink : Fade( ink, 0.8f ) );
        }
        break;
    default: // Tagesspiel: a sun.
        DrawCircleV( c, 0.42f * s, ink );
        for ( int i = 0; i < 8; ++i )
        {
            const float a = 3.14159f * i / 4.0f;
            DrawLineEx( { c.x + std::cos( a ) * 0.6f * s, c.y + std::sin( a ) * 0.6f * s },
                        { c.x + std::cos( a ) * 0.95f * s, c.y + std::sin( a ) * 0.95f * s }, 0.14f * s, ink );
        }
        break;
    }
}

/** @brief A number with one decimal, the German way.
 *  @param[in] value the number
 *  @return "3,8"
 */
std::string oneDecimal( double value )
{
    const long tenths = std::lround( std::fabs( value ) * 10.0 );
    return ( value < 0.0 && tenths > 0 ? "-" : "" ) + std::to_string( tenths / 10 ) + "," +
           std::to_string( tenths % 10 );
}

/** @brief A legend's entry: a small disc in a colour and a word.
 *  @param[in] ui the drawing
 *  @param[in] x the left edge
 *  @param[in] y the top
 *  @param[in] colour the disc's colour
 *  @param[in] word the word
 *  @param[in] size the word's height
 *  @return the width taken, with the space after it
 */
float legend( const Ui &ui, float x, float y, Color colour, const std::string &word, float size )
{
    DrawCircleV( { x + 6.0f, y + size * 0.55f }, 6.0f, colour );
    ui.draw( word, x + 18.0f, y, size, theme::Soft );
    return 18.0f + ui.width( word, size ) + 24.0f;
}

} // namespace

std::string dateOf( int day )
{
    const std::time_t when = static_cast<std::time_t>( day ) * 86400 + 43200;
    char              text[ 16 ];
    std::strftime( text, sizeof( text ), "%d.%m.", std::gmtime( &when ) );
    return text;
}

float App::kladdePage( RectT page, bool wide )
{
    const NoteLookT k = noteLook( wide );
    const float     x = page.m_x, w = page.m_w, top = page.m_y;
    m_ui.draw( m_ui.text( "kladde.title" ), x, top, k.m_title, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    m_ui.draw( m_ui.text( "kladde.sub" ), x, top + ( wide ? 50.0f : 58.0f ), k.m_sub, theme::Soft );
    float y = top + ( wide ? 96.0f : 110.0f );

    // The lessons: a row per course, a tile per lesson (in portrait six to a row, Layout.h: courseTiles()); its tint
    // and its bar the share right, gold rimmed when mastered. A tap opens the course's lessons.
    {
        std::vector<const trainer::LessonT *> lists[ CourseRows ];
        const float tilesX = wide ? x + 196.0f : x + PanelPad;
        const float tilesW = wide ? w - 196.0f - PanelPad : w - 2.0f * PanelPad;
        float       rowsH  = 0.0f;
        for ( int c = 0; c < CourseRows; ++c )
        {
            for ( const trainer::LessonT &l : trainer::lessons() )
                if ( l.m_course == Courses[ c ] )
                    lists[ c ].push_back( &l );
            const float tilesH = courseTiles( static_cast<int>( lists[ c ].size() ), 0.0f, 0.0f, tilesW, wide ).m_h;
            rowsH += wide ? tilesH + 10.0f : 38.0f + tilesH + 8.0f;
        }
        const float h  = 64.0f + rowsH - 10.0f + PanelFoot;
        float       ry = m_ui.panel( { x, y, w, h }, m_ui.text( "kladde.lessons" ) ) + 6.0f;
        for ( int c = 0; c < CourseRows; ++c )
        {
            const char                                   course = Courses[ c ];
            const std::vector<const trainer::LessonT *> &list   = lists[ c ];
            int                                          done   = 0;
            for ( const trainer::LessonT *l : list )
                done += m_course.mastered( l->m_id ) ? 1 : 0;
            const float tileTop = wide ? ry : ry + 38.0f;
            const CourseTilesT tiles = courseTiles( static_cast<int>( list.size() ), tilesX, tileTop, tilesW, wide );
            const float tileH = tiles.m_tiles.empty() ? 0.0f : tiles.m_tiles[ 0 ].m_h;
            const std::string name  = m_ui.text( std::string( "course." ) + course );
            const std::string count = m_ui.text( "kladde.course_done",
                                                 { std::to_string( done ), std::to_string( list.size() ) } );
            if ( wide )
            {
                m_ui.icon( courseIcon( course ), { x + PanelPad + 16.0f, ry + tileH * 0.5f }, 28.0f,
                           theme::GoldText );
                m_ui.draw( name, x + 66.0f, ry + 7.0f, m_ui.fitted( name, k.m_label, 118.0f, FontE::SEMIBOLD ),
                           theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
                m_ui.draw( count, x + 66.0f, ry + 33.0f, m_ui.fitted( count, k.m_small, 122.0f ), theme::Soft );
            }
            else
            {
                m_ui.icon( courseIcon( course ), { x + PanelPad + 14.0f, ry + 16.0f }, 28.0f, theme::GoldText );
                m_ui.draw( name, x + 62.0f, ry + 2.0f, k.m_label, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
                m_ui.draw( count, x + w - PanelPad, ry + 5.0f, k.m_small, theme::Soft, AlignE::RIGHT );
            }
            ry += wide ? tiles.m_h + 10.0f : 38.0f + tiles.m_h + 8.0f;
            for ( size_t i = 0; i < list.size(); ++i )
            {
                const std::string          &id    = list[ i ]->m_id;
                const trainer::LessonStateT s     = m_course.state( id );
                const Rectangle             b     = rectOf( tiles.m_tiles[ i ] );
                const float                 share = s.m_tasks > 0 ? static_cast<float>( s.m_right ) / s.m_tasks : 0.0f;
                const bool                  hit   = m_ui.card( b, 12.0f, GlassE::PLAIN );
                if ( s.m_tasks > 0 )
                    DrawRectangleRounded( b, roundOf( b, 12.0f ), 10, Fade( theme::Mint, 0.06f + 0.30f * share ) );
                if ( s.m_mastered )
                    DrawRectangleRoundedLinesEx( b, roundOf( b, 12.0f ), 10, 2.5f, theme::Gold );
                const float idSize = wide ? 18.0f : 20.0f, pctSize = wide ? 16.0f : 18.0f;
                const Color idInk  = s.m_mastered ? theme::TitleGold : s.m_tasks > 0 ? theme::Cream : theme::Mute;
                m_ui.draw( id, b.x + b.width * 0.5f, b.y + 6.0f,
                           m_ui.fitted( id, idSize, b.width - 6.0f, FontE::SEMIBOLD ),
                           idInk, AlignE::CENTRE, FontE::SEMIBOLD );
                const float py = b.y + 8.0f + idSize;
                if ( s.m_tasks > 0 )
                    m_ui.draw( std::to_string( static_cast<int>( 100.0f * share + 0.5f ) ) + " %", b.x + b.width * 0.5f,
                               py, m_ui.fitted( "100 %", pctSize, b.width - 6.0f ), theme::Soft, AlignE::CENTRE,
                               FontE::MEDIUM );
                else if ( !m_course.unlocked( id ) )
                    m_ui.icon( IconE::LOCK, { b.x + b.width * 0.5f, py + pctSize * 0.6f }, pctSize + 4.0f,
                               theme::Mute );
                else
                    m_ui.draw( "–", b.x + b.width * 0.5f, py, pctSize, theme::Mute, AlignE::CENTRE );
                if ( s.m_tasks > 0 )
                    m_ui.progressBar( { b.x + 8.0f, b.y + b.height - 11.0f, b.width - 16.0f, 5.0f }, share,
                                      s.m_mastered ? theme::Gold : theme::Mint );
                if ( hit )
                {
                    m_area       = AreaE::LEARN;
                    m_courseOpen = course;
                    m_pageScroll = 0.0f;
                }
            }
        }
        y += h + k.m_gap;
    }

    // The overview, the estimates and the games of the day: three panels side by side in landscape (as high as the
    // highest), one below the other in portrait. Each is measured first (draw false), then drawn.
    const int dailyShown = 12; // the games of the day in the chart at most
    auto      overview   = [&]( RectT in, bool draw )
    {
        std::string error = m_ui.text( "kladde.none" );
        int         most  = 0;
        for ( const auto &[ kind, count ] : m_progress.m_errors )
            if ( count > most && kind != "none" )
            {
                most  = count;
                error = m_ui.text( "errname." + kind ) + " · " +
                        m_ui.text( "kladde.ov.times", { std::to_string( count ) } );
            }
        std::string probes;
        const auto &p = m_progress.m_probes;
        for ( size_t i = p.size() > 5 ? p.size() - 5 : 0; i < p.size(); ++i )
            probes += ( probes.empty() ? "" : " · " ) + dateOf( p[ i ].m_day ) + " " +
                      std::to_string( p[ i ].m_right ) + "/" + std::to_string( p[ i ].m_total );
        int exact = 0;
        for ( const trainer::LogEntryT &e : m_progress.m_log )
            exact += e.m_own == e.m_actual ? 1 : 0;
        int appRight = 0, appTasks = 0;
        for ( const auto &[ id, s ] : m_progress.m_lessons )
        {
            appRight += s.m_right;
            appTasks += s.m_tasks;
        }
        const std::string table =
            m_progress.m_log.empty()
                ? m_ui.text( "kladde.ov.table_none" )
                : m_ui.text( "kladde.ov.table_value",
                             { std::to_string( exact ), std::to_string( m_progress.m_log.size() ),
                               std::to_string( appTasks ? 100 * appRight / appTasks : 0 ) } );
        const IconE       icons[]  = { IconE::TARGET_ARROW, IconE::CHECK, IconE::NOTE };
        const std::string labels[] = { m_ui.text( "kladde.ov.errors" ), m_ui.text( "kladde.ov.probes" ),
                                       m_ui.text( "kladde.ov.table" ) };
        const std::string values[] = { error, probes.empty() ? m_ui.text( "kladde.none" ) : probes, table };
        float             yy       = in.m_y;
        for ( int i = 0; i < 3; ++i )
        {
            const float tx = in.m_x + 40.0f, tw = in.m_w - 40.0f;
            if ( draw )
            {
                m_ui.icon( icons[ i ], { in.m_x + 13.0f, yy + 12.0f }, 26.0f, theme::GoldText );
                m_ui.heading( labels[ i ], tx, yy + 2.0f, k.m_small, theme::Mute );
                m_ui.drawWrapped( values[ i ], tx, yy + k.m_small + 10.0f, tw, k.m_body, theme::Cream );
            }
            yy += k.m_small + 10.0f + m_ui.measureWrapped( values[ i ], tw, k.m_body ) + ( i < 2 ? 18.0f : 0.0f );
        }
        return yy - in.m_y;
    };
    auto calibration = [&]( RectT in, bool draw )
    {
        if ( m_progress.m_calibration.empty() )
        {
            if ( draw )
                m_ui.drawWrapped( m_ui.text( "kladde.calibration.none" ), in.m_x, in.m_y, in.m_w, k.m_body,
                                  theme::Soft );
            return m_ui.measureWrapped( m_ui.text( "kladde.calibration.none" ), in.m_w, k.m_body );
        }
        // A row per chance chosen: how often the bots won with such hands, as a bar; the grid at 0, 50 and 100 %.
        const float rowH = wide ? 34.0f : 42.0f, labelW = wide ? 104.0f : 128.0f, valueW = wide ? 74.0f : 92.0f;
        const float bx = in.m_x + labelW, bw = in.m_w - labelW - valueW;
        if ( draw )
        {
            for ( int g = 0; g <= 2; ++g )
            {
                const float gx = bx + bw * g * 0.5f;
                DrawRectangleRec( { gx, in.m_y, 1.0f, 5 * rowH }, Fade( theme::Soft, g == 1 ? 0.22f : 0.14f ) );
                m_ui.draw( std::to_string( 50 * g ) + " %", gx, in.m_y + 5 * rowH + 4.0f, k.m_small, theme::Mute,
                           AlignE::CENTRE );
            }
            for ( int level = 0; level < 5; ++level )
            {
                int count = 0, sum = 0;
                for ( const auto &c : m_progress.m_calibration )
                    if ( c[ 0 ] == level )
                    {
                        ++count;
                        sum += c[ 1 ];
                    }
                const float ry = in.m_y + level * rowH;
                const std::string chance = m_ui.text( "chance." + std::to_string( level ) );
                m_ui.draw( chance, in.m_x, ry + ( rowH - k.m_small ) * 0.5f - 2.0f,
                           m_ui.fitted( chance, k.m_small, labelW - 8.0f ), theme::Soft );
                const float barH = wide ? 12.0f : 14.0f;
                m_ui.progressBar( { bx, ry + ( rowH - barH ) * 0.5f, bw, barH },
                                  count > 0 ? sum / static_cast<float>( count ) / 100.0f : 0.0f, theme::Gold );
                m_ui.draw( count ? std::to_string( sum / count ) + " % (" + std::to_string( count ) + ")" : "–",
                           in.m_x + in.m_w, ry + ( rowH - k.m_small ) * 0.5f - 2.0f,
                           m_ui.fitted( "100 % (99)", k.m_small, valueW - 6.0f ), theme::Cream, AlignE::RIGHT );
            }
            m_ui.drawWrapped( m_ui.text( "kladde.calibration.note" ), in.m_x, in.m_y + 5 * rowH + k.m_small + 16.0f,
                              in.m_w, k.m_small, theme::Soft );
        }
        return 5 * rowH + k.m_small + 16.0f + m_ui.measureWrapped( m_ui.text( "kladde.calibration.note" ), in.m_w,
                                                                    k.m_small );
    };
    auto daily = [&]( RectT in, bool draw )
    {
        const auto &log = m_progress.m_dailyLog;
        if ( log.empty() )
        {
            if ( draw )
                m_ui.drawWrapped( m_ui.text( "kladde.daily.none" ), in.m_x, in.m_y, in.m_w, k.m_body, theme::Soft );
            return m_ui.measureWrapped( m_ui.text( "kladde.daily.none" ), in.m_w, k.m_body );
        }
        // The last games: the counts right (0 to 2) as gold bars, the seconds as light dots (the slowest at the top).
        const float  chartH = wide ? 150.0f : 190.0f;
        const ChartT c      = chartLayout( { in.m_x, in.m_y, in.m_w, chartH }, 22.0f, k.m_small + 10.0f );
        const int    n      = std::min( { static_cast<int>( log.size() ), dailyShown,
                                          std::max( 1, static_cast<int>( c.m_plot.m_w / 26.0f ) ) } );
        const size_t first  = log.size() - n;
        if ( draw )
        {
            int slow = 1;
            for ( size_t i = first; i < log.size(); ++i )
                slow = std::max( slow, log[ i ][ 2 ] );
            for ( int g = 0; g <= 2; ++g )
            {
                const float gy = c.m_plot.m_y + c.m_plot.m_h * ( 1.0f - g * 0.5f );
                DrawRectangleRec( { c.m_plot.m_x, gy, c.m_plot.m_w, g == 0 ? 2.0f : 1.0f },
                                  Fade( theme::Soft, g == 0 ? 0.45f : 0.16f ) );
                m_ui.draw( std::to_string( g ), c.m_yAxis.m_x + c.m_yAxis.m_w, gy - k.m_small * 0.6f, k.m_small,
                           theme::Mute, AlignE::RIGHT );
            }
            const float slot = c.m_plot.m_w / n, barW = std::min( 26.0f, slot * 0.6f );
            for ( int i = 0; i < n; ++i )
            {
                const auto &e  = log[ first + i ];
                const float cx = slotMiddle( c.m_plot, n, i );
                const float bh = c.m_plot.m_h * e[ 1 ] / 2.0f;
                if ( bh > 0.0f )
                    DrawRectangleRounded( { cx - barW * 0.5f, c.m_plot.m_y + c.m_plot.m_h - bh, barW, bh }, 0.3f, 6,
                                          theme::Gold );
                DrawCircleV( { cx, c.m_plot.m_y + c.m_plot.m_h * ( 1.0f - static_cast<float>( e[ 2 ] ) / slow ) },
                             5.0f, theme::Cream );
                if ( i == 0 || i == n - 1 )
                    m_ui.draw( dateOf( e[ 0 ] ), cx, c.m_xAxis.m_y + 6.0f, k.m_small, theme::Mute,
                               i == 0 && n > 1 ? AlignE::LEFT : AlignE::CENTRE );
            }
            float lx = in.m_x;
            lx += legend( m_ui, lx, in.m_y + chartH + 10.0f, theme::Gold, m_ui.text( "kladde.daily.right" ),
                          k.m_small );
            legend( m_ui, lx, in.m_y + chartH + 10.0f, theme::Cream, m_ui.text( "kladde.daily.seconds" ), k.m_small );
        }
        return chartH + 10.0f + k.m_small + 6.0f;
    };
    {
        using BodyT = std::function<float( RectT, bool )>;
        const BodyT       bodies[] = { overview, calibration, daily };
        const std::string heads[]  = { m_ui.text( "kladde.overview" ), m_ui.text( "kladde.calibration.title" ),
                                       m_ui.text( "kladde.daily.title" ) };
        const std::vector<RectT> cols = wide ? columns( { x, y, w, 0.0f }, { 1.0f, 1.0f, 1.0f }, k.m_gap )
                                             : std::vector<RectT>( 3, RectT{ x, y, w, 0.0f } );
        float rowH = 0.0f; // landscape: the highest of the three
        for ( int i = 0; i < 3 && wide; ++i )
        {
            const RectT in = { cols[ i ].m_x + PanelPad, 0.0f, cols[ i ].m_w - 2.0f * PanelPad, 0.0f };
            rowH           = std::max( rowH, bodies[ i ]( in, false ) );
        }
        for ( int i = 0; i < 3; ++i )
        {
            const RectT col = cols[ i ];
            const RectT in0 = { col.m_x + PanelPad, 0.0f, col.m_w - 2.0f * PanelPad, 0.0f };
            const float ih  = wide ? rowH : bodies[ i ]( in0, false );
            const float h   = 64.0f + ih + PanelFoot;
            const float in  = m_ui.panel( { col.m_x, y, col.m_w, h }, heads[ i ] ) + 6.0f;
            bodies[ i ]( { col.m_x + PanelPad, in, col.m_w - 2.0f * PanelPad, ih }, true );
            if ( !wide )
                y += h + k.m_gap;
            else if ( i == 2 )
                y += h + k.m_gap;
        }
    }

    // The badges as medals with their names; the earned ones gold. A tap (or the gamepad's focus) shows what earns
    // one above the medals.
    {
        const int   per   = wide ? 6 : 3;
        const int   lines = ( BadgeCount + per - 1 ) / per;
        const float cellH = wide ? 122.0f : 138.0f, infoH = wide ? 62.0f : 84.0f;
        const float h     = 64.0f + lines * cellH + infoH + PanelFoot;
        int         have  = 0;
        for ( const char *b : Badges )
            have += std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), b ) !=
                            m_progress.m_badges.end()
                        ? 1
                        : 0;
        const float in = m_ui.panel( { x, y, w, h }, m_ui.text( "kladde.badges", { std::to_string( have ),
                                                                                   std::to_string( BadgeCount ) } ) ) +
                         6.0f;
        const float cw   = ( w - 2.0f * PanelPad ) / per;
        const float r    = wide ? 28.0f : 32.0f, name = wide ? 17.0f : 20.0f;
        int         seen = m_badgeShown;
        for ( int i = 0; i < BadgeCount; ++i )
        {
            const bool      has  = std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), Badges[ i ] ) !=
                                   m_progress.m_badges.end();
            const Rectangle cell = { x + PanelPad + ( i % per ) * cw + 4.0f, in + infoH + ( i / per ) * cellH,
                                     cw - 8.0f, cellH - 8.0f };
            if ( i == m_badgeShown )
                DrawRectangleRounded( cell, roundOf( cell, 16.0f ), 10, theme::GlassHigh );
            const Vector2 c = { cell.x + cell.width * 0.5f, cell.y + r + 10.0f };
            drawMedal( m_ui, i, c, r, has );
            const std::string label = m_ui.text( std::string( "badge." ) + Badges[ i ] );
            m_ui.draw( label, c.x, c.y + r + ( wide ? 20.0f : 24.0f ), m_ui.fitted( label, name, cell.width - 10.0f ),
                       has ? theme::Cream : theme::Mute, AlignE::CENTRE, has ? FontE::MEDIUM : FontE::TEXT );
            if ( m_ui.tapped( cell ) )
                m_badgeShown = i;
            if ( m_ui.focused() )
                seen = i;
        }
        // What the badge shown is for, above the medals (so it shows while the focus is on the last row).
        const float iy = in - 6.0f;
        DrawRectangleRec( { x + PanelPad, in + infoH - 10.0f, w - 2.0f * PanelPad, 1.0f }, theme::Line );
        if ( seen >= 0 && seen < BadgeCount )
        {
            const bool has = std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), Badges[ seen ] ) !=
                             m_progress.m_badges.end();
            const std::string label = m_ui.text( std::string( "badge." ) + Badges[ seen ] );
            const float chipW = m_ui.chip( x + w - PanelPad, iy + 10.0f,
                                           m_ui.text( has ? "kladde.badge.earned" : "kladde.badge.open" ),
                                           has ? IconE::CHECK : IconE::LOCK, has ? ChipE::GOLDEN : ChipE::NEUTRAL,
                                           AlignE::RIGHT, wide ? 32.0f : 38.0f );
            m_ui.draw( label, x + PanelPad, iy + 8.0f, k.m_label, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
            drawLines( m_ui, m_ui.text( std::string( "badge." ) + Badges[ seen ] + ".about" ), x + PanelPad,
                       iy + 12.0f + k.m_label * 1.2f, w - 2.0f * PanelPad - chipW - 16.0f, k.m_body, theme::Soft, 2 );
        }
        else
            drawLines( m_ui, m_ui.text( "kladde.badge.tap" ), x + PanelPad, iy + 14.0f, w - 2.0f * PanelPad, k.m_body,
                       theme::Soft, 2 );
        y += h;
    }
    return y - top;
}

float App::statsPage( RectT page, bool wide )
{
    const NoteLookT k = noteLook( wide );
    const float     x = page.m_x, w = page.m_w, top = page.m_y;
    float           tx = x;
    if ( m_statsBack == ScreenE::FREE )
    {
        // Opened from a game's result: the round back button leads to it.
        if ( m_ui.toolButton( { x + 26.0f, top + 26.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
        {
            m_statsBack = ScreenE::HOME;
            m_screen    = ScreenE::FREE;
        }
        tx += 72.0f;
    }
    m_ui.draw( m_ui.text( "stats.title" ), tx, top, k.m_title, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    m_ui.draw( m_ui.text( "stats.sub" ), tx, top + ( wide ? 50.0f : 58.0f ), k.m_sub, theme::Soft );
    const float              start = top + ( wide ? 96.0f : 110.0f );
    const std::vector<RectT> cols  = wide ? columns( { x, start, w, 0.0f }, { 1.0f, 1.0f }, 20.0f )
                                          : std::vector<RectT>( 2, RectT{ x, start, w, 0.0f } );
    float ys[ 2 ] = { start, start };
    // A panel at the foot of a column (portrait: of the one column): measured, its glass and heading, then drawn. A
    // panel without entries of its own is a place for the gamepad's focus as a whole (the page scrolls with the focus;
    // the entries of the long panels are places of their own).
    auto panel = [&]( int which, const std::string &heading, const std::function<float( RectT, bool )> &body,
                      bool whole = false )
    {
        const int   c     = wide ? which : 0;
        const RectT col   = cols[ c ];
        const float inner = body( { col.m_x + PanelPad, 0.0f, col.m_w - 2.0f * PanelPad, 0.0f }, false );
        const float h     = ( heading.empty() ? PanelFoot : 64.0f ) + inner + PanelFoot;
        const Rectangle box = { col.m_x, ys[ c ], col.m_w, h };
        float           in  = box.y + PanelFoot;
        if ( heading.empty() )
            m_ui.panel( box );
        else
            in = m_ui.panel( box, heading ) + 6.0f;
        body( { col.m_x + PanelPad, in, col.m_w - 2.0f * PanelPad, inner }, true );
        if ( whole )
            m_ui.tapped( box );
        ys[ c ] += h + k.m_gap;
    };
    auto percent = []( int part, int all ) { return std::to_string( all > 0 ? ( 100 * part + all / 2 ) / all : 0 ); };

    // The rating, large, and four small numbers: the games, the tournaments, the best and the last place.
    panel( 0, "",
           [&]( RectT in, bool draw )
           {
               const float h = wide ? 128.0f : 150.0f;
               if ( !draw )
                   return h;
               const float left = wide ? 150.0f : 176.0f;
               m_ui.heading( m_ui.text( "stats.rating.label" ), in.m_x, in.m_y + 4.0f, k.m_small, theme::Mute );
               m_ui.draw( std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ), in.m_x,
                          in.m_y + k.m_small + 14.0f, wide ? 54.0f : 62.0f, theme::TitleGold, AlignE::LEFT,
                          FontE::TITLE );
               m_ui.draw( m_ui.text( "stats.rating.note" ), in.m_x, in.m_y + h - k.m_small - 4.0f,
                          m_ui.fitted( m_ui.text( "stats.rating.note" ), k.m_small, left - 8.0f ), theme::Soft );
               int games = 0;
               for ( const auto &[ key, g ] : m_progress.m_gameStats )
                   games += g.m_games;
               std::string best = "–", last = "–";
               if ( !m_progress.m_tournaments.empty() )
               {
                   int place = 4;
                   for ( const trainer::TournamentT &t : m_progress.m_tournaments )
                       place = std::min( place, t.m_place );
                   best                         = std::to_string( place );
                   const trainer::TournamentT &t = m_progress.m_tournaments.back();
                   last = m_ui.text( "stats.tile.last_value",
                                     { std::to_string( t.m_place ), std::to_string( t.m_total ) } );
               }
               const std::string labels[] = { m_ui.text( "stats.tile.games" ), m_ui.text( "stats.tile.tournaments" ),
                                              m_ui.text( "stats.tile.best" ), m_ui.text( "stats.tile.last" ) };
               const std::string values[] = { std::to_string( games ),
                                              std::to_string( m_progress.m_tournaments.size() ), best, last };
               const float       cw       = ( in.m_w - left ) * 0.5f, ch = h * 0.5f;
               for ( int i = 0; i < 4; ++i )
               {
                   const Rectangle cell = { in.m_x + left + ( i % 2 ) * cw, in.m_y + ( i / 2 ) * ch, cw - 8.0f,
                                            ch - 8.0f };
                   DrawRectangleRounded( cell, roundOf( cell, 14.0f ), 10, theme::Glass );
                   m_ui.heading( labels[ i ], cell.x + 14.0f, cell.y + 8.0f, k.m_small, theme::Mute );
                   m_ui.draw( values[ i ], cell.x + 14.0f, cell.y + cell.height - k.m_value - 8.0f,
                              m_ui.fitted( values[ i ], k.m_value, cell.width - 24.0f, FontE::SEMIBOLD ), theme::Cream,
                              AlignE::LEFT, FontE::SEMIBOLD );
               }
               return h;
           },
           true );

    // The counting curve: the share right per week, the last ten weeks; gold the lessons, light the free games.
    panel( 0, m_ui.text( "stats.curve" ),
           [&]( RectT in, bool draw )
           {
               const float chartH = wide ? 196.0f : 236.0f;
               const float h      = chartH + 12.0f + k.m_small + 6.0f;
               if ( !draw )
                   return h;
               const int                          week = today() / 7;
               std::array<std::array<int, 4>, 10> weeks{};
               bool                               any = false;
               for ( const auto &[ day, c ] : m_progress.m_countDays )
               {
                   const int ago = week - day / 7;
                   if ( ago >= 0 && ago < 10 )
                       for ( int i = 0; i < 4; ++i )
                       {
                           weeks[ 9 - ago ][ i ] += c[ i ];
                           any = any || ( i % 2 == 0 && c[ i ] > 0 );
                       }
               }
               const ChartT c = chartLayout( { in.m_x, in.m_y, in.m_w, chartH }, wide ? 50.0f : 62.0f,
                                             k.m_small + 12.0f );
               for ( int g = 0; g <= 4; ++g )
               {
                   const float gy = c.m_plot.m_y + c.m_plot.m_h * ( 1.0f - g * 0.25f );
                   DrawRectangleRec( { c.m_plot.m_x, gy, c.m_plot.m_w, g == 0 ? 2.0f : 1.0f },
                                     Fade( theme::Soft, g == 0 ? 0.45f : 0.15f ) );
                   m_ui.draw( std::to_string( 25 * g ) + " %", c.m_yAxis.m_x + c.m_yAxis.m_w, gy - k.m_small * 0.6f,
                              k.m_small, theme::Mute, AlignE::RIGHT );
               }
               // Every second week its first day under the axis (the last week is this one).
               for ( int i = 1; i < 10; i += 2 )
                   m_ui.draw( dateOf( ( week - 9 + i ) * 7 ), slotMiddle( c.m_plot, 10, i ), c.m_xAxis.m_y + 6.0f,
                              k.m_small, theme::Mute, AlignE::CENTRE );
               if ( !any )
               {
                   const std::string empty = m_ui.text( "stats.curve.empty" );
                   const float       es    = m_ui.fitted( empty, k.m_body, c.m_plot.m_w - 48.0f );
                   const float       ew    = m_ui.width( empty, es ) + 32.0f;
                   const Rectangle   eb    = { c.m_plot.m_x + ( c.m_plot.m_w - ew ) * 0.5f,
                                               c.m_plot.m_y + c.m_plot.m_h * 0.5f - es * 0.6f - 12.0f, ew,
                                               es * 1.2f + 24.0f };
                   DrawRectangleRounded( eb, 1.0f, 16, Fade( theme::FeltDark, 0.85f ) );
                   m_ui.draw( empty, eb.x + ew * 0.5f, eb.y + 12.0f, es, theme::Soft, AlignE::CENTRE );
               }
               // The two curves: lines between the weeks that have answers, a dot on each.
               for ( int kind = 1; kind >= 0; --kind )
               {
                   const Color colour = kind == 0 ? theme::Gold : theme::Cream;
                   Vector2     last   = { -1.0f, -1.0f };
                   for ( int i = 0; i < 10; ++i )
                   {
                       const int asked = weeks[ i ][ 2 * kind ];
                       if ( asked == 0 )
                           continue;
                       const float   share = static_cast<float>( weeks[ i ][ 2 * kind + 1 ] ) / asked;
                       const Vector2 p     = { slotMiddle( c.m_plot, 10, i ),
                                               c.m_plot.m_y + c.m_plot.m_h * ( 1.0f - share ) };
                       if ( last.x >= 0.0f )
                           DrawLineEx( last, p, 3.0f, Fade( colour, 0.85f ) );
                       last = p;
                   }
                   for ( int i = 0; i < 10; ++i )
                   {
                       const int asked = weeks[ i ][ 2 * kind ];
                       if ( asked == 0 )
                           continue;
                       const float share = static_cast<float>( weeks[ i ][ 2 * kind + 1 ] ) / asked;
                       const Vector2 p   = { slotMiddle( c.m_plot, 10, i ),
                                             c.m_plot.m_y + c.m_plot.m_h * ( 1.0f - share ) };
                       DrawCircleV( p, 6.5f, theme::FeltDark );
                       DrawCircleV( p, 5.0f, colour );
                   }
               }
               float lx = in.m_x;
               lx += legend( m_ui, lx, in.m_y + chartH + 12.0f, theme::Gold, m_ui.text( "stats.legend.lessons" ),
                             k.m_small );
               legend( m_ui, lx, in.m_y + chartH + 12.0f, theme::Cream, m_ui.text( "stats.legend.games" ), k.m_small );
               return h;
           },
           true );

    // The error profile: the reasons of the costly cards in the reviewed games, the most costly first, all of them.
    const size_t pending = m_progress.m_profilePending.size();
    panel( 0, m_ui.text( "stats.profile", { std::to_string( m_progress.m_profileGames ) } ),
           [&]( RectT in, bool draw )
           {
               const auto ranking = trainer::profileRanking( m_progress );
               float      yy      = in.m_y;
               auto       para    = [&]( const std::string &text, float px, float width, float size, Color colour,
                                  FontE font )
               {
                   if ( draw )
                       m_ui.drawWrapped( text, px, yy, width, size, colour, AlignE::LEFT, font );
                   return m_ui.measureWrapped( text, width, size, font );
               };
               if ( pending > 0 )
                   yy += para( m_ui.text( "stats.profile_wait", { std::to_string( pending ) } ), in.m_x, in.m_w,
                               k.m_body, theme::GoldText, FontE::TEXT ) +
                         10.0f;
               if ( ranking.empty() && pending == 0 )
                   yy += para( m_ui.text( "stats.profile_none" ), in.m_x, in.m_w, k.m_body, theme::Soft, FontE::TEXT );
               for ( size_t i = 0; i < ranking.size(); ++i )
               {
                   const auto &[ key, e ]   = ranking[ i ];
                   const std::string reason = key == "other" ? "review.other" : key;
                   const std::string chip   = m_ui.text( "stats.profile_chip", { std::to_string( e.m_count ),
                                                                                 oneDecimal( e.m_loss ) } );
                   const float chipH = wide ? 32.0f : 36.0f, chipW = m_ui.chipWidth( chip, IconE::NONE, chipH );
                   if ( i > 0 )
                   {
                       if ( draw )
                           DrawRectangleRec( { in.m_x, yy, in.m_w, 1.0f }, theme::Line );
                       yy += 12.0f;
                   }
                   const float entry = yy;
                   if ( draw )
                       m_ui.chip( in.m_x + in.m_w, yy - 2.0f, chip, IconE::NONE, i == 0 ? ChipE::AMBER : ChipE::NEUTRAL,
                                  AlignE::RIGHT, chipH );
                   yy += std::max( chipH - 4.0f, para( m_ui.text( reason ), in.m_x, in.m_w - chipW - 12.0f,
                                                       k.m_label, theme::Cream, FontE::SEMIBOLD ) ) +
                         4.0f;
                   yy += para( m_ui.text( reason + ".advice" ), in.m_x, in.m_w, k.m_small + 1.0f, theme::Soft,
                               FontE::TEXT ) +
                         10.0f;
                   if ( draw )
                       m_ui.tapped( { in.m_x - 10.0f, entry - 8.0f, in.m_w + 20.0f, yy - entry + 4.0f } );
               }
               return yy - in.m_y;
           } );

    // The look back: four weeks ago beside now. What went down is only written, never coloured as a fault.
    panel( 1, m_ui.text( "stats.back" ),
           [&]( RectT in, bool draw )
           {
               const trainer::LookBackT  b    = trainer::lookBack( m_progress, today() );
               const trainer::StretchT  &was  = b.m_then, &now = b.m_now;
               const float               rowH = wide ? 40.0f : 50.0f, headH = k.m_small + 12.0f;
               // Per row its label, both values (-1: not known) and whether they are shares in percent.
               struct RowT
               {
                   const char *m_label;
                   int         m_was, m_now;
                   bool        m_share;
               };
               auto share = []( int right, int asked ) { return asked > 0 ? ( 100 * right + asked / 2 ) / asked : -1; };
               const RowT rows[] = {
                   { "stats.back.lessons", share( was.m_right, was.m_asked ), share( now.m_right, now.m_asked ), true },
                   { "stats.back.games", share( was.m_gameRight, was.m_gameAsked ),
                     share( now.m_gameRight, now.m_gameAsked ), true },
                   { "stats.back.rating", was.m_rating, now.m_rating, false },
                   { "stats.back.mastered", was.m_mastered, now.m_mastered, false },
                   { "stats.back.days", was.m_days, now.m_days, false } };
               const std::string note  = m_ui.text( was.m_rating < 0 ? "stats.back.note_new" : "stats.back.note" );
               const float       noteY = in.m_y + headH + 5.0f * rowH + 8.0f;
               const float       h     = noteY - in.m_y + m_ui.measureWrapped( note, in.m_w, k.m_small );
               if ( !draw )
                   return h;
               const float colWas = in.m_x + in.m_w * 0.60f, colNow = in.m_x + in.m_w * 0.79f, colDiff = in.m_x + in.m_w;
               m_ui.draw( m_ui.text( "stats.back.then" ), colWas, in.m_y, k.m_small, theme::Mute, AlignE::CENTRE );
               m_ui.draw( m_ui.text( "stats.back.now" ), colNow, in.m_y, k.m_small, theme::Mute, AlignE::CENTRE );
               for ( int i = 0; i < 5; ++i )
               {
                   const RowT &row = rows[ i ];
                   const float yy = in.m_y + headH + i * rowH, vy = yy + ( rowH - k.m_body * 1.2f ) * 0.5f;
                   DrawRectangleRec( { in.m_x, yy, in.m_w, 1.0f }, theme::Line );
                   auto value = [&]( int v )
                   { return v < 0 ? std::string( "–" ) : std::to_string( v ) + ( row.m_share ? " %" : "" ); };
                   const std::string label = m_ui.text( row.m_label );
                   m_ui.draw( label, in.m_x, vy, m_ui.fitted( label, k.m_body, in.m_w * 0.60f - 62.0f ), theme::Cream );
                   m_ui.draw( value( row.m_was ), colWas, vy, k.m_body, theme::Soft, AlignE::CENTRE );
                   m_ui.draw( value( row.m_now ), colNow, vy, k.m_body, theme::Cream, AlignE::CENTRE, FontE::SEMIBOLD );
                   const int diff = row.m_was < 0 || row.m_now < 0 ? 0 : row.m_now - row.m_was;
                   if ( diff != 0 )
                       m_ui.draw( ( diff > 0 ? "+" : "−" ) + std::to_string( std::abs( diff ) ), colDiff, vy, k.m_body,
                                  diff > 0 ? theme::MintText : theme::Mute, AlignE::RIGHT, FontE::SEMIBOLD );
               }
               m_ui.drawWrapped( note, in.m_x, noteY, in.m_w, k.m_small, theme::Soft );
               return h;
           },
           true );

    // The Bilanz gegen die Figuren: the counted free games with each character at the table, the most played first.
    panel( 1, m_ui.text( "stats.chars" ),
           [&]( RectT in, bool draw )
           {
               std::vector<std::pair<int, trainer::CharacterStatsT>> rows;
               for ( int i = 0; i < doko::CharacterCount; ++i )
               {
                   const auto it = m_progress.m_characters.find( doko::character( i ).m_id );
                   if ( it != m_progress.m_characters.end() && it->second.m_games > 0 )
                       rows.emplace_back( i, it->second );
               }
               std::stable_sort( rows.begin(), rows.end(),
                                 []( const auto &a, const auto &b ) { return a.second.m_games > b.second.m_games; } );
               if ( rows.empty() )
               {
                   if ( draw )
                       m_ui.drawWrapped( m_ui.text( "stats.chars_none" ), in.m_x, in.m_y, in.m_w, k.m_body,
                                         theme::Soft );
                   return m_ui.measureWrapped( m_ui.text( "stats.chars_none" ), in.m_w, k.m_body );
               }
               const float rowH = wide ? 52.0f : 62.0f, headH = k.m_small + 12.0f, medal = wide ? 18.0f : 22.0f;
               const float colGames = in.m_x + in.m_w * 0.50f, colWith = in.m_x + in.m_w * 0.66f;
               const float colAgainst = in.m_x + in.m_w * 0.82f, colScore = in.m_x + in.m_w;
               const float noteY = in.m_y + headH + rows.size() * rowH + 8.0f;
               const float h     = noteY - in.m_y + m_ui.measureWrapped( m_ui.text( "stats.chars_note" ), in.m_w,
                                                                         k.m_small );
               if ( !draw )
                   return h;
               m_ui.draw( m_ui.text( "stats.chars_games" ), colGames, in.m_y, k.m_small, theme::Mute, AlignE::CENTRE );
               m_ui.draw( m_ui.text( "stats.chars_with" ), colWith, in.m_y, k.m_small, theme::Mute, AlignE::CENTRE );
               m_ui.draw( m_ui.text( "stats.chars_against" ), colAgainst, in.m_y, k.m_small, theme::Mute,
                          AlignE::CENTRE );
               m_ui.draw( m_ui.text( "stats.chars_points" ), colScore, in.m_y, k.m_small, theme::Mute, AlignE::RIGHT );
               for ( size_t i = 0; i < rows.size(); ++i )
               {
                   const auto &[ who, c ] = rows[ i ];
                   const float yy         = in.m_y + headH + i * rowH;
                   const float cy         = yy + rowH * 0.5f;
                   DrawRectangleRec( { in.m_x, yy, in.m_w, 1.0f }, theme::Line );
                   drawCharacterMedal( { in.m_x + medal, cy }, who, medal );
                   const std::string name = m_ui.text( std::string( "char." ) + doko::character( who ).m_id );
                   const float       room = colGames - 30.0f - in.m_x - 2.0f * medal - 12.0f;
                   const float       ns   = m_ui.fitted( name, k.m_label, room, FontE::SEMIBOLD );
                   m_ui.draw( name, in.m_x + 2.0f * medal + 12.0f, cy - ns * 0.6f, ns, theme::Cream, AlignE::LEFT,
                              FontE::SEMIBOLD );
                   const float vy = cy - k.m_body * 0.6f;
                   m_ui.draw( std::to_string( c.m_games ), colGames, vy, k.m_body, theme::Cream, AlignE::CENTRE );
                   m_ui.draw( m_ui.text( "stats.chars_of",
                                         { std::to_string( c.m_wonTogether ), std::to_string( c.m_together ) } ),
                              colWith, vy, k.m_body, theme::Cream, AlignE::CENTRE );
                   m_ui.draw( std::to_string( c.m_wonAgainst ) + " : " + std::to_string( c.m_lostAgainst ), colAgainst,
                              vy, k.m_body, theme::Cream, AlignE::CENTRE );
                   const Color tone = c.m_score > 0 ? theme::Mint : c.m_score < 0 ? theme::Amber : theme::Soft;
                   m_ui.draw( ( c.m_score > 0 ? "+" : "" ) + std::to_string( c.m_score ), colScore, vy, k.m_body, tone,
                              AlignE::RIGHT, FontE::SEMIBOLD );
                   m_ui.tapped( { in.m_x - 10.0f, yy + 2.0f, in.m_w + 20.0f, rowH - 4.0f } );
               }
               m_ui.drawWrapped( m_ui.text( "stats.chars_note" ), in.m_x, noteY, in.m_w, k.m_small, theme::Soft );
               return h;
           } );

    // The games, by the rules and the opponents, all of them.
    panel( 1, m_ui.text( "stats.games" ),
           [&]( RectT in, bool draw )
           {
               std::vector<std::pair<std::string, trainer::GameStatsT>> rows( m_progress.m_gameStats.begin(),
                                                                              m_progress.m_gameStats.end() );
               std::sort( rows.begin(), rows.end(),
                          []( const auto &a, const auto &b ) { return a.second.m_games > b.second.m_games; } );
               const std::string now = trainer::rulesKey( m_progress.m_rules, m_free.m_round.m_level );
               float             yy  = in.m_y;
               auto              para = [&]( const std::string &text, float px, float width, float size, Color colour,
                                FontE font )
               {
                   if ( draw )
                       m_ui.drawWrapped( text, px, yy, width, size, colour, AlignE::LEFT, font );
                   return m_ui.measureWrapped( text, width, size, font );
               };
               yy += para( m_ui.text( "stats.intro" ), in.m_x, in.m_w, k.m_small, theme::Soft, FontE::TEXT ) + 12.0f;
               if ( rows.empty() )
                   yy += para( m_ui.text( "kladde.none" ), in.m_x, in.m_w, k.m_body, theme::Soft, FontE::TEXT );
               bool first = true;
               for ( const auto &[ key, g ] : rows )
               {
                   if ( key.size() < 13 || key[ 12 ] != 'L' )
                       continue;
                   // The key is "n0 d1 s2 p1 L3" (trainer::rulesKey).
                   doko::RulesT rules;
                   rules.m_nines               = key[ 1 ] == '1';
                   rules.m_secondTenBeatsFirst = key[ 4 ] == '1';
                   rules.m_swines              = key[ 7 ] != '0';
                   rules.m_swinesCovert        = key[ 7 ] == '2';
                   rules.m_specialPoints       = key[ 10 ] == '1';
                   const std::string level     = key.substr( 13 );
                   const std::string title     = rulesLine( rules ) + " · " + m_ui.text( "level." + level );
                   const int         n         = std::max( 1, g.m_games );
                   char              perGame[ 16 ];
                   std::snprintf( perGame, sizeof( perGame ), "%+.2f", static_cast<double>( g.m_score ) / n );
                   std::replace( perGame, perGame + sizeof( perGame ), '.', ',' );
                   std::string text = m_ui.text(
                       "stats.line", { std::to_string( g.m_games ), percent( g.m_won, g.m_games ), perGame,
                                       std::to_string( ( g.m_augen + n / 2 ) / n ), percent( g.m_re, g.m_games ),
                                       std::to_string( g.m_soloWon ), std::to_string( g.m_solos ),
                                       percent( g.m_calls, g.m_games ) } );
                   if ( g.m_asked > 0 )
                       text += " · " + m_ui.text( "stats.asked", { std::to_string( g.m_askedRight ),
                                                                   std::to_string( g.m_asked ) } );
                   if ( g.m_tips + g.m_undos > 0 )
                       text += " · " + m_ui.text( "stats.helps",
                                                  { std::to_string( g.m_tips ), std::to_string( g.m_undos ) } );
                   if ( g.m_crib > 0 )
                       text += " · " + m_ui.text( "stats.crib", { std::to_string( g.m_crib ) } );
                   if ( !first )
                   {
                       if ( draw )
                           DrawRectangleRec( { in.m_x, yy, in.m_w, 1.0f }, theme::Line );
                       yy += 12.0f;
                   }
                   first             = false;
                   const float entry = yy;
                   yy += para( title, in.m_x, in.m_w, k.m_label, key == now ? theme::GoldText : theme::Cream,
                               FontE::SEMIBOLD ) +
                         4.0f;
                   yy += para( text, in.m_x, in.m_w, k.m_small + 1.0f, theme::Soft, FontE::TEXT ) + 10.0f;
                   if ( draw )
                       m_ui.tapped( { in.m_x - 10.0f, entry - 8.0f, in.m_w + 20.0f, yy - entry + 4.0f } );
               }
               return yy - in.m_y;
           } );

    // One waiting game is reviewed a frame, after a frame with the waiting line has been shown.
    static int waited = 0;
    if ( m_screen == ScreenE::HOME && pending > 0 && ++waited >= 2 )
    {
        waited = 0;
        reviewQueued();
    }
    return std::max( ys[ 0 ], ys[ 1 ] ) - k.m_gap - top;
}

} // namespace app
