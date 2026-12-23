/** @file Home.cpp
 *  @brief The home screen of 1.4 (docs/PLAN_1.4.md section 3): five areas instead of nine buttons and six tabs.
 *
 *  Lernen, Spielen, Kladde, Statistik and Mehr: in landscape a rail at the left (96 wide, the app's icon on top), in
 *  portrait a bar at the bottom; the area shown is gold. L1 and R1 on the gamepad and Ctrl+1 to Ctrl+5 switch it.
 *  Lernen shows the one recommendation („Weiter lernen“, trainer::recommend()) with the day's goal at its foot
 *  (trainer::dayGoal()), the free game, small cards for what has something to do today and the seven courses as tiles
 *  (the Einstieg first); a tile opens the course's lessons. Spielen holds the free game with its choices and the game
 *  of the day; Mehr the settings in four panels, the evening log, Blatt eingeben, the manual, the credits,
 *  „Begriffe und Regeln“ (Glossary.cpp) and the panel „Dieses Gerät“ with „Tempo messen“ (TempoView.cpp); Kladde and
 *  Statistik are pages of their own (Notebook.cpp). The pages scroll (wheel, dragging, the gamepad's focus).
 *
 *  @author DokoCount
 */
#include "app/App.h"
#include "app/Layout.h"

#include "trainer_core/Extras.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <sstream>

namespace app
{

namespace
{

/** The courses in the order of the tiles; the Einstieg (Doppelkopf von null) first. */
constexpr char Courses[] = { 'E', 'A', 'K', 'P', 'B', 'S', 'T' };

/** The counting question's choices of the free game, as saved in "free.ask" (FreePlay.cpp). */
const char *const AskChoices[] = { "off", "some", "often" };

/** @brief A text of the progress' greeting by the time of day: morning, day or evening.
 *  @return the text key
 */
std::string greetingKey()
{
    const std::time_t now  = std::time( nullptr );
    const int         hour = std::localtime( &now )->tm_hour;
    return hour >= 5 && hour < 11 ? "home.morning" : hour >= 11 && hour < 18 ? "home.day" : "home.evening";
}

/** @brief Lays out the day's goal and draws it: the heading, then the items flowing into lines, each with a round mark
 *         (a mint tick when done, an empty ring when open); when every item is done, the friendly line instead.
 *  @param[in] ui the shared parts
 *  @param[in] items the items' words and whether each is done
 *  @param[in] heading the heading („HEUTE“)
 *  @param[in] doneLine the line when every item is done
 *  @param[in] box where (its height is not used)
 *  @param[in] wide the landscape canvas
 *  @param[in] draw false: only measure
 *  @return the height it takes, 0 without items
 */
float goalLayout( const Ui &ui, const std::vector<std::pair<std::string, bool>> &items, const std::string &heading,
                  const std::string &doneLine, Rectangle box, bool wide, bool draw )
{
    if ( items.empty() )
        return 0.0f;
    const float size = wide ? 17.0f : 21.0f, head = wide ? 14.0f : 17.0f, lineH = wide ? 30.0f : 38.0f;
    const float top = wide ? 11.0f : 14.0f, bottom = wide ? 13.0f : 18.0f, r = wide ? 9.0f : 11.0f;
    const float mark = 2.0f * r + ( wide ? 7.0f : 9.0f ), gap = wide ? 20.0f : 24.0f;
    // The round mark in front of an item.
    auto markAt = [&]( Vector2 c, bool done )
    {
        if ( done )
        {
            DrawCircleV( c, r, theme::Mint );
            ui.icon( IconE::CHECK, c, r * 1.45f, theme::FeltDark );
        }
        else
            DrawRing( c, r - 1.8f, r, 0.0f, 360.0f, 36, Fade( theme::Soft, 0.75f ) );
    };
    bool all = true;
    for ( const auto &item : items )
        all = all && item.second;
    if ( all )
    {
        // Everything done: a calm line in mint, no list.
        const float room  = box.width - mark;
        const float tall  = drawLines( ui, doneLine, 0, 0, room, size, BLANK, 2, false );
        const float lines = std::max( 1.0f, std::round( tall / ( size * 1.2f ) ) );
        if ( draw )
        {
            markAt( { box.x + r, box.y + top + lineH * 0.5f }, true );
            drawLines( ui, doneLine, box.x + mark, box.y + top + ( lineH - size * 1.2f ) * 0.5f, room, size,
                       theme::MintText, 2 );
        }
        return top + lines * lineH + bottom;
    }
    // The heading in its own column; the items flow to its right and wrap under the first.
    const float left = box.x + ui.width( heading, head, FontE::SEMIBOLD, head * 0.06f ) + ( wide ? 16.0f : 18.0f );
    const float right = box.x + box.width;
    float       x = left, y = box.y + top;
    int         lines = 1;
    if ( draw )
        ui.heading( heading, box.x, y + ( lineH - head ) * 0.5f, head, theme::GoldText );
    for ( const auto &[ text, done ] : items )
    {
        const float size1 = ui.fitted( text, size, right - left - mark, FontE::MEDIUM );
        const float w     = mark + ui.width( text, size1, FontE::MEDIUM );
        if ( x > left && x + w > right )
        {
            x = left;
            y += lineH;
            ++lines;
        }
        if ( draw )
        {
            markAt( { x + r, y + lineH * 0.5f }, done );
            ui.draw( text, x + mark, y + ( lineH - size1 ) * 0.5f - 1.0f, size1, done ? theme::MintText : theme::Cream,
                     AlignE::LEFT, FontE::MEDIUM );
        }
        x += w + gap;
    }
    return top + lines * lineH + bottom;
}

} // namespace

IconE courseIcon( char course )
{
    switch ( course )
    {
    case 'E': return IconE::FLOWER;
    case 'A': return IconE::EYE;
    case 'K': return IconE::CARDS;
    case 'P': return IconE::USERS;
    case 'B': return IconE::HAND_STOP;
    case 'S': return IconE::CHESS_KNIGHT;
    default: return IconE::BULB;
    }
}

float drawLines( const Ui &ui, const std::string &text, float x, float y, float width, float size, Color colour,
                 int most, bool draw )
{
    std::vector<std::string> lines;
    std::string              line, word;
    std::istringstream       words( text );
    while ( words >> word )
    {
        const std::string next = line.empty() ? word : line + " " + word;
        if ( !line.empty() && ui.width( next, size ) > width )
        {
            lines.push_back( line );
            line = word;
        }
        else
            line = next;
    }
    if ( !line.empty() )
        lines.push_back( line );
    if ( static_cast<int>( lines.size() ) > most )
    {
        lines.resize( most );
        std::string &last = lines.back();
        while ( !last.empty() && ui.width( last + "…", size ) > width )
            while ( !last.empty() )
            {
                const unsigned char c = static_cast<unsigned char>( last.back() );
                last.pop_back();
                if ( ( c & 0xC0 ) != 0x80 )
                    break;
            }
        last += "…";
    }
    if ( draw )
        for ( size_t i = 0; i < lines.size(); ++i )
            ui.draw( lines[ i ], x, y + i * size * 1.2f, size, colour );
    return lines.size() * size * 1.2f;
}

int App::chosen( const char *key, int fallback ) const
{
    const auto it = m_progress.m_choices.find( key );
    return it == m_progress.m_choices.end() ? fallback : std::atoi( it->second.c_str() );
}

doko::HabitsT App::habits() const
{
    doko::HabitsT h;
    h.m_signs    = static_cast<doko::SignsE>( std::clamp( chosen( "signs", 1 ), 0, doko::SignsCount - 1 ) );
    h.m_followUp = chosen( "follow", 0 ) == 1;
    return h;
}

void App::goArea( AreaE area )
{
    m_courseOpen = 0;
    m_morePage   = MorePageE::MAIN;
    m_pageScroll = 0.0f;
    m_badgeShown = -1;
    m_statsBack  = ScreenE::HOME;
    m_area       = area;
    m_screen     = ScreenE::HOME;
}

void App::areaKeys()
{
    const int count = static_cast<int>( AreaE::COUNT );
    int       to    = -1;
    if ( m_ui.ctrl() )
        for ( int i = 0; i < count; ++i )
            if ( m_ui.key( KEY_ONE + i ) || m_ui.key( KEY_KP_1 + i ) )
                to = i;
    const int now = static_cast<int>( m_area );
    if ( m_ui.shoulder() != 0 )
        to = ( now + m_ui.shoulder() + count ) % count;
    if ( to >= 0 && to != now )
        goArea( static_cast<AreaE>( to ) );
}

void App::drawNav( RectT nav, bool wide )
{
    static const IconE icons[] = { IconE::SCHOOL, IconE::CARDS, IconE::NOTEBOOK, IconE::CHART_LINE, IconE::SETTINGS };
    static const char *words[] = { "nav.learn", "nav.play", "nav.kladde", "nav.stats", "nav.more" };
    const AreaE         shown   = m_area;
    DrawRectangleRec( rectOf( nav ), Color{ 0, 0, 0, static_cast<unsigned char>( wide ? 56 : 77 ) } );
    if ( wide )
    {
        if ( m_appIcon.id == 0 )
        {
            m_appIcon = LoadTexture( "icon.png" );
            GenTextureMipmaps( &m_appIcon );
            SetTextureFilter( m_appIcon, TEXTURE_FILTER_TRILINEAR );
        }
        const float side = static_cast<float>( m_appIcon.width );
        DrawTexturePro( m_appIcon, { 0, 0, side, static_cast<float>( m_appIcon.height ) },
                        { nav.m_x + 22.0f, 22.0f, 52.0f, 52.0f }, { 0, 0 }, 0.0f, WHITE );
    }
    for ( int i = 0; i < static_cast<int>( AreaE::COUNT ); ++i )
    {
        const bool  on  = static_cast<int>( shown ) == i;
        const Color ink = on ? theme::GoldText : theme::Soft;
        Rectangle   box;
        if ( wide )
        {
            // Lernen to Statistik from the top, Mehr at the foot.
            const float y = i < 4 ? 96.0f + i * 84.0f : nav.m_h - 22.0f - 74.0f;
            box           = { nav.m_x + 12.0f, y, 72.0f, 74.0f };
            if ( on )
                DrawRectangleRounded( box, 0.48f, 12, Color{ 237, 187, 76, 41 } );
            m_ui.icon( icons[ i ], { box.x + 36.0f, y + 26.0f }, 30.0f, ink );
            const std::string word = m_ui.text( words[ i ] );
            m_ui.draw( word, box.x + 36.0f, y + 47.0f, m_ui.fitted( word, 16.0f, 70.0f, FontE::MEDIUM ), ink,
                       AlignE::CENTRE, FontE::MEDIUM );
        }
        else
        {
            const float w = nav.m_w / static_cast<float>( AreaE::COUNT );
            box           = { nav.m_x + i * w, nav.m_y, w, nav.m_h };
            const float cx = box.x + w * 0.5f;
            if ( on )
                DrawRectangleRounded( { cx - 40.0f, nav.m_y + 14.0f, 80.0f, 48.0f }, 1.0f, 16,
                                      Color{ 237, 187, 76, 41 } );
            m_ui.icon( icons[ i ], { cx, nav.m_y + 38.0f }, 34.0f, ink );
            const std::string word = m_ui.text( words[ i ] );
            m_ui.draw( word, cx, nav.m_y + 68.0f, m_ui.fitted( word, 20.0f, w - 8.0f, FontE::MEDIUM ), ink,
                       AlignE::CENTRE, FontE::MEDIUM );
        }
        if ( m_ui.tapped( box ) )
            goArea( static_cast<AreaE>( i ) );
    }
}

void App::home()
{
    const bool        wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const bool        hints = wide && m_ui.hintsShown();
    const AreaLayoutT l     = areaLayout( m_ui.fit(), hints );
    areaKeys();
    // „Tempo messen“ stops when its page is left (it would slow down whatever comes next and measure that).
    if ( m_tempoRun && m_tempoRun->running() && !( m_area == AreaE::MORE && m_morePage == MorePageE::TEMPO ) )
    {
        m_tempoRun->cancel();
        m_tempoStopped = true;
    }
    if ( m_screen != ScreenE::HOME )
        return;
    // --screen holdscroll…, kladdeend, statsend: the page scrolled to its end (for pictures).
    if ( m_options.m_screen.rfind( "holdscroll", 0 ) == 0 || m_options.m_screen == "kladdeend" ||
         m_options.m_screen == "statsend" )
        m_pageScroll = -100000.0f;

    // The page, scrolled inside its view.
    m_ui.beginScroll( rectOf( l.m_view ), m_pageHeight + ( l.m_page.m_y - l.m_view.m_y ) + 24.0f, m_pageScroll );
    RectT page = l.m_page;
    page.m_y += m_pageScroll;
    float height = 0.0f;
    // The focus starts on the page's first box (not on the rail), unless the page prefers another (later wins).
    m_ui.preferFocus();
    switch ( m_area )
    {
    case AreaE::PLAY: height = playPage( page, wide ); break;
    case AreaE::KLADDE: height = kladdePage( page, wide ); break;
    case AreaE::STATS: height = statsPage( page, wide ); break;
    case AreaE::MORE:
        height = m_morePage == MorePageE::MANUAL     ? textPage( page, "manual" )
                 : m_morePage == MorePageE::CREDITS  ? textPage( page, "credits" )
                 : m_morePage == MorePageE::TEMPO    ? tempoPage( page, wide )
                 : m_morePage == MorePageE::GLOSSARY ? glossaryPage( page, wide )
                 : m_morePage == MorePageE::PROFILES ? profilesPage( page, wide )
                                                     : morePage( page, wide );
        break;
    default: height = m_courseOpen != 0 ? coursePage( page, wide ) : learnPage( page, wide ); break;
    }
    m_ui.endScroll( m_pageScroll );
    m_pageHeight = height;
    drawNav( l.m_nav, wide );

    // The hint line: the gamepad's buttons and the keys of this page.
    const bool top = m_area == AreaE::LEARN && m_courseOpen == 0;
    if ( hints )
    {
        std::vector<HintT> line = {
            { { PadE::A }, { m_ui.text( "key.enter" ) }, m_ui.text( "hint.open" ) },
            { {}, { m_ui.text( "key.arrows" ), m_ui.text( "key.tab" ) }, m_ui.text( "hint.move" ) },
            { { PadE::L1, PadE::R1 }, { m_ui.text( "key.ctrl15" ) }, m_ui.text( "hint.switch" ) } };
        line.push_back( { { PadE::L2, PadE::R2 }, { m_ui.text( "key.pages" ) }, m_ui.text( "hint.page" ) } );
        if ( top )
            line.push_back( { { PadE::Y }, {}, m_ui.text( "hint.free" ) } );
        line.push_back( { { PadE::B }, { m_ui.text( "key.esc" ) }, m_ui.text( top ? "hint.quit" : "hint.back" ) } );
        m_ui.hintLine( line, l.m_hint.m_x );
    }
    if ( top && m_ui.padPressed( PadE::Y ) )
        startFreeGame();

    // The autoplay goes through the lessons from here: the first that is open and not mastered (--screen hold…
    // keeps it on the home screen, for pictures).
    if ( m_screen == ScreenE::HOME && top && m_options.m_autoplay && m_now > m_autoAt &&
         m_options.m_screen.rfind( "hold", 0 ) != 0 && m_options.m_screen != "settings" )
    {
        std::string next;
        for ( const trainer::LessonT &lesson : trainer::lessons() )
            if ( next.empty() && m_course.unlocked( lesson.m_id ) && !m_course.mastered( lesson.m_id ) )
                next = lesson.m_id;
        if ( next.empty() )
            m_autoDone = true;
        else
            startSession( next );
        m_autoAt = m_now + pause( 0.05, 3.0 );
    }
}

std::pair<std::string, std::string> App::heroText( const trainer::NextT &next ) const
{
    using trainer::NextE;
    switch ( next.m_kind )
    {
    case NextE::PLACEMENT: return { m_ui.text( "lesson.A0" ), m_ui.text( "lesson.A0.about" ) };
    case NextE::REPEAT:
        return { m_ui.text( "home.repeat.card" ),
                 m_ui.text( next.m_count == 1 ? "home.next.repeat1" : "home.next.repeat",
                            { std::to_string( next.m_count ) } ) };
    case NextE::LESSON:
        return { m_ui.text( "lesson." + next.m_lesson ),
                 m_ui.text( "lesson." + next.m_lesson + ".about" ) + " · " + status( next.m_lesson ) };
    case NextE::NEW_LESSON:
        return { m_ui.text( "lesson." + next.m_lesson ),
                 m_ui.text( "lesson." + next.m_lesson + ".about" ) + " · " + m_ui.text( "home.next.new" ) };
    case NextE::DAILY: return { m_ui.text( "daily.title" ), m_ui.text( "home.next.daily" ) };
    default: return { m_ui.text( "home.free.title" ), m_ui.text( "home.next.free" ) };
    }
}

std::string App::goalText( const trainer::GoalItemT &item ) const
{
    using trainer::GoalE;
    switch ( item.m_kind )
    {
    case GoalE::REPEAT:
        return m_ui.text( item.m_count == 1 ? "goal.repeat1" : "goal.repeat", { std::to_string( item.m_count ) } );
    case GoalE::PLACEMENT: return m_ui.text( "goal.placement" );
    case GoalE::DAILY: return m_ui.text( "goal.daily" );
    case GoalE::MISTAKES: return m_ui.text( "goal.mistakes", { std::to_string( item.m_count ) } );
    default: return m_ui.text( "goal.stage" );
    }
}

float App::goalHeight( const trainer::DayGoalT &goal, float width, bool wide ) const
{
    std::vector<std::pair<std::string, bool>> items;
    for ( const trainer::GoalItemT &item : goal.m_items )
        items.push_back( { goalText( item ), item.m_done } );
    return goalLayout( m_ui, items, m_ui.text( "goal.today" ), m_ui.text( "goal.done" ), { 0, 0, width, 0 }, wide,
                       false );
}

void App::drawGoal( const trainer::DayGoalT &goal, Rectangle box, bool wide ) const
{
    std::vector<std::pair<std::string, bool>> items;
    for ( const trainer::GoalItemT &item : goal.m_items )
        items.push_back( { goalText( item ), item.m_done } );
    goalLayout( m_ui, items, m_ui.text( "goal.today" ), m_ui.text( "goal.done" ), box, wide, true );
}

float App::heroHeight( float width, bool wide, const trainer::NextT &next, const trainer::DayGoalT &goal ) const
{
    const std::string sub  = heroText( next ).second;
    const float       foot = goalHeight( goal, width - 2.0f * ( wide ? 26.0f : 24.0f ), wide );
    if ( wide )
    {
        const float room = width - 52.0f - 92.0f - 22.0f - 150.0f - 22.0f;
        return std::max( 156.0f, 48.0f + 20.0f + 40.0f + drawLines( m_ui, sub, 0, 0, room, 19.0f, BLANK, 3, false ) ) +
               foot;
    }
    const float room = width - 48.0f - 104.0f - 20.0f;
    const float text = 22.0f + 44.0f + drawLines( m_ui, sub, 0, 0, room, 21.0f, BLANK, 3, false );
    return 24.0f + std::max( 104.0f, text ) + 20.0f + 76.0f + 24.0f + foot;
}

void App::heroCard( Rectangle box, bool wide, const trainer::NextT &next, const trainer::DayGoalT &goal )
{
    using trainer::NextE;
    m_ui.glass( box, 22.0f, GlassE::GOLDEN );
    // The day's goal at the foot of the card, under a fine line; the recommendation keeps the room above it.
    {
        const float pad  = wide ? 26.0f : 24.0f;
        const float foot = goalHeight( goal, box.width - 2.0f * pad, wide );
        if ( foot > 0.0f )
        {
            box.height -= foot;
            DrawRectangleRec( { box.x + pad, box.y + box.height, box.width - 2.0f * pad, 1.0f }, theme::Line );
            drawGoal( goal, { box.x + pad, box.y + box.height, box.width - 2.0f * pad, foot }, wide );
        }
    }
    const auto [ title, sub ] = heroText( next );
    // The ring: the stage of a lesson, the tasks due, or the sign of what it is.
    const float   r      = wide ? 46.0f : 52.0f;
    const float   pad    = wide ? 26.0f : 24.0f;
    const float   textH  = 22.0f + 44.0f + drawLines( m_ui, sub, 0, 0, box.width - 2.0f * pad - 2.0f * r - 20.0f, 21.0f,
                                                      BLANK, 3, false );
    const Vector2 c      = { box.x + pad + r,
                             wide ? box.y + box.height * 0.5f : box.y + pad + std::max( 2.0f * r, textH ) * 0.5f };
    std::string   label;
    float         share = 0.0f;
    IconE         sign  = IconE::NONE;
    switch ( next.m_kind )
    {
    case NextE::PLACEMENT: sign = IconE::TARGET_ARROW; break;
    case NextE::REPEAT: label = std::to_string( next.m_count ); break;
    case NextE::DAILY: sign = IconE::CALENDAR_STAR; break;
    case NextE::FREE: sign = IconE::CARDS; break;
    default:
    {
        const trainer::LessonStateT s     = m_course.state( next.m_lesson );
        const trainer::LessonT     *l     = trainer::findLesson( next.m_lesson );
        const int                   rungs = l ? static_cast<int>( l->m_rungs.size() ) : 1;
        if ( s.m_testing )
        {
            label = m_ui.text( "home.ring.test" );
            share = 1.0f;
        }
        else
        {
            const int rung = std::min( s.m_rung + 1, rungs );
            label          = std::to_string( rung ) + "/" + std::to_string( rungs );
            share          = s.m_tasks > 0 ? static_cast<float>( rung ) / rungs : 0.0f;
        }
        break;
    }
    }
    m_ui.progressRing( c, r, share, label );
    if ( sign != IconE::NONE )
        m_ui.icon( sign, c, r * 0.85f, theme::GoldText );

    const float tx = c.x + r + ( wide ? 22.0f : 20.0f );
    if ( wide )
    {
        const float pillW = 150.0f, room = box.x + box.width - pad - pillW - 22.0f - tx;
        const float subH  = drawLines( m_ui, sub, 0, 0, room, 19.0f, BLANK, 3, false );
        float       y     = box.y + ( box.height - ( 20.0f + 40.0f + subH ) ) * 0.5f;
        m_ui.heading( m_ui.text( "home.next" ), tx, y, 16.0f, theme::GoldText );
        m_ui.draw( title, tx, y + 20.0f, m_ui.fitted( title, 32.0f, room, FontE::TITLE ), theme::Cream, AlignE::LEFT,
                   FontE::TITLE );
        drawLines( m_ui, sub, tx, y + 62.0f, room, 19.0f, theme::Soft, 3 );
        m_ui.preferFocus();
        if ( m_ui.pill( { box.x + box.width - pad - pillW, box.y + box.height * 0.5f - 28.0f, pillW, 56.0f },
                        m_ui.text( "home.next.go" ), PillE::PRIMARY, IconE::PLAYER_PLAY ) )
            startNext( next );
        return;
    }
    const float room = box.x + box.width - pad - tx;
    const float y    = c.y - textH * 0.5f;
    m_ui.heading( m_ui.text( "home.next" ), tx, y, 18.0f, theme::GoldText );
    m_ui.draw( title, tx, y + 22.0f, m_ui.fitted( title, 38.0f, room, FontE::TITLE ), theme::Cream, AlignE::LEFT,
               FontE::TITLE );
    drawLines( m_ui, sub, tx, y + 68.0f, room, 21.0f, theme::Soft, 3 );
    m_ui.preferFocus();
    if ( m_ui.pill( { box.x + pad, box.y + box.height - pad - 76.0f, box.width - 2.0f * pad, 76.0f },
                    m_ui.text( "home.next.go" ), PillE::PRIMARY, IconE::PLAYER_PLAY, true, 28.0f ) )
        startNext( next );
}

void App::startNext( const trainer::NextT &next )
{
    using trainer::NextE;
    switch ( next.m_kind )
    {
    case NextE::REPEAT: startRepeat(); break;
    case NextE::DAILY: startDaily(); break;
    case NextE::FREE: startFreeGame(); break;
    default: startSession( next.m_lesson ); break;
    }
}

void App::freeCard( Rectangle box, bool wide )
{
    const doko::Round &r       = m_free.m_round;
    const bool         running = !r.m_hands[ 0 ].empty();
    const std::string  go      = m_ui.text( running ? "home.free.continue" : "home.free.play" );
    const std::string  title   = m_ui.text( "home.free.title" );
    const std::string  rating =
        m_ui.text( "free.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
    m_ui.glass( box, 22.0f );
    if ( wide )
    {
        const float pad = 24.0f, pillW = std::max( 130.0f, m_ui.width( go, 20.0f, FontE::SEMIBOLD ) + 56.0f );
        m_ui.draw( title, box.x + pad, box.y + 20.0f, 28.0f, theme::Cream, AlignE::LEFT, FontE::TITLE );
        const std::string waiting = m_ui.text( "home.free.waiting", { seatName( 1 ), seatName( 2 ), seatName( 3 ) } );
        const float       room    = box.width - 2.0f * pad - pillW - 16.0f;
        m_ui.draw( waiting, box.x + pad, box.y + 58.0f, std::max( 16.0f, m_ui.fitted( waiting, 18.0f, room ) ),
                   theme::Soft );
        if ( m_ui.pill( { box.x + box.width - pad - pillW, box.y + 22.0f, pillW, 50.0f }, go, PillE::SECONDARY ) )
            startFreeGame();
        const float cy = box.y + box.height - pad - 26.0f;
        for ( int i = 0; i < 3; ++i )
            drawCharacterMedal( { box.x + pad + 26.0f + i * 64.0f, cy }, r.characterAt( i + 1 ), 26.0f );
        const std::string line =
            m_ui.text( "home.free.line", { m_ui.text( "level." + std::to_string( r.m_level ) ), rating } );
        const float lx = box.x + pad + 3 * 64.0f + 8.0f;
        m_ui.draw( line, lx, cy - 10.0f, std::max( 16.0f, m_ui.fitted( line, 17.0f, box.x + box.width - pad - lx ) ),
                   theme::Soft );
        return;
    }
    // Portrait: the medallions overlapping at the left, the title, the rating, the button at the right.
    const float pad = 20.0f, cy = box.y + box.height * 0.5f;
    for ( int i = 2; i >= 0; --i )
        drawCharacterMedal( { box.x + pad + 30.0f + i * 40.0f, cy }, r.characterAt( i + 1 ), 30.0f );
    const float pillW = std::max( 160.0f, m_ui.width( go, 24.0f, FontE::SEMIBOLD ) + 56.0f );
    const float tx = box.x + pad + 160.0f + 16.0f, room = box.x + box.width - pad - pillW - 14.0f - tx;
    m_ui.draw( title, tx, cy - 32.0f, m_ui.fitted( title, 28.0f, room, FontE::SEMIBOLD ), theme::Cream, AlignE::LEFT,
               FontE::SEMIBOLD );
    m_ui.draw( rating, tx, cy + 4.0f, m_ui.fitted( rating, 21.0f, room ), theme::Soft );
    if ( m_ui.pill( { box.x + box.width - pad - pillW, cy - 32.0f, pillW, 64.0f }, go, PillE::SECONDARY ) )
        startFreeGame();
}

std::string App::exportPath() const
{
    const std::string name = m_profiles.m_current == 0 ? "" : trainer::fileName( profileName( m_profiles.m_current ) );
    return exportFolder() + "/DokoCount-Fortschritt" + ( name.empty() ? "" : "-" + name ) + ".json";
}

float App::learnPage( RectT page, bool wide )
{
    const float x = page.m_x, w = page.m_w, top = page.m_y;
    float       y = top;

    // The greeting, the rank, the chips of the series and the badges.
    const int         series = trainer::streak( m_progress.m_days, today() );
    const int         badges = static_cast<int>( m_progress.m_badges.size() );
    const std::string rank   = m_ui.text( "home.rank", { m_ui.text( trainer::titleKey( m_progress ) ),
                                                         m_ui.text( "place." + std::to_string( place() ) ) } );
    std::vector<std::pair<std::string, IconE>> chips;
    if ( series > 0 )
        chips.push_back( { m_ui.text( series == 1 ? ( wide ? "home.streak1" : "home.streak1.short" )
                                                  : ( wide ? "home.streak" : "home.streak.short" ),
                                      { std::to_string( series ) } ),
                           IconE::FLAME } );
    if ( badges > 0 )
        chips.push_back( { m_ui.text( "home.badges.n", { std::to_string( badges ) } ), IconE::AWARD } );
    // Several profiles: who plays, a tap away from changing it.
    const bool several = m_profiles.m_list.size() > 1;
    if ( several )
        chips.push_back( { profileName( m_profiles.m_current ), IconE::USERS } );
    auto tapProfile = [&]( size_t chip, float left, float topOf, float width, float height )
    {
        if ( several && chip + 1 == chips.size() &&
             m_ui.tapped( { left - 4.0f, topOf - 6.0f, width + 8.0f, height + 12.0f } ) )
            openProfiles();
    };
    m_ui.draw( m_ui.text( greetingKey() ), x, y, wide ? 40.0f : 48.0f, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    if ( wide )
    {
        float right = x + w;
        for ( size_t i = chips.size(); i-- > 0; )
        {
            const float cw = m_ui.chip( right, y + 38.0f, chips[ i ].first, chips[ i ].second,
                                        i == 0 && series > 0 ? ChipE::GOLDEN : ChipE::NEUTRAL, AlignE::RIGHT );
            tapProfile( i, right - cw, y + 38.0f, cw, 34.0f );
            right -= cw + 10.0f;
        }
        m_ui.draw( rank, x, y + 50.0f, std::max( 16.0f, m_ui.fitted( rank, 20.0f, right - x - 10.0f ) ), theme::Soft );
        y += 96.0f;
    }
    else
    {
        m_ui.draw( rank, x, y + 58.0f, m_ui.fitted( rank, 24.0f, w ), theme::Soft );
        y += 96.0f;
        float cx = x;
        for ( size_t i = 0; i < chips.size(); ++i )
        {
            const float cw = m_ui.chip( cx, y, chips[ i ].first, chips[ i ].second,
                                        i == 0 && series > 0 ? ChipE::GOLDEN : ChipE::NEUTRAL, AlignE::LEFT, 40.0f );
            tapProfile( i, cx, y, cw, 40.0f );
            cx += cw + 10.0f;
        }
        y += chips.empty() ? 4.0f : 58.0f;
    }

    // „Weiter lernen“ with the day's goal at its foot, and the free game.
    const std::string last =
        m_progress.m_choices.count( "last.lesson" ) ? m_progress.m_choices.at( "last.lesson" ) : std::string();
    const trainer::NextT    next = trainer::recommend( m_course, m_progress, today(), last );
    const trainer::DayGoalT goal = trainer::dayGoal( m_course, m_progress, today(), last );
    if ( wide )
    {
        const std::vector<RectT> cols = columns( { x, y, w, 0.0f }, { 1.25f, 1.0f }, 20.0f );
        const float              h    = heroHeight( cols[ 0 ].m_w, true, next, goal );
        heroCard( { cols[ 0 ].m_x, y, cols[ 0 ].m_w, h }, true, next, goal );
        freeCard( { cols[ 1 ].m_x, y, cols[ 1 ].m_w, h }, true );
        y += h + 16.0f;
    }
    else
    {
        const float h = heroHeight( w, false, next, goal );
        heroCard( { x, y, w, h }, false, next, goal );
        y += h + 18.0f;
        freeCard( { x, y, w, 112.0f }, false );
        y += 112.0f + 18.0f;
    }

    // The small cards: only what has something to do (what „Weiter lernen“ offers is not repeated).
    struct SmallT
    {
        IconE       m_icon;  ///< its sign
        std::string m_title; ///< its title (landscape)
        std::string m_sub;   ///< the line below (landscape)
        std::string m_word;  ///< its word (portrait)
        int         m_what;  ///< what it starts: 0 daily, 1 repetition, 2 Meine Fehler, 3 Zählprobe, 4 training,
                             ///< 5 the puzzle of the day
    };
    const trainer::TodoT t = trainer::todo( m_course, m_progress, today() );
    std::vector<SmallT>  small;
    if ( t.m_daily && next.m_kind != trainer::NextE::DAILY )
        small.push_back( { IconE::CALENDAR_STAR, m_ui.text( "daily.title" ), m_ui.text( "home.daily.open" ),
                           m_ui.text( "home.daily.short" ), 0 } );
    if ( t.m_puzzle )
        small.push_back( { IconE::BULB, m_ui.text( "puzzle.title" ), m_ui.text( "home.puzzle.open" ),
                           m_ui.text( "home.puzzle.short" ), 5 } );
    if ( t.m_repeat > 0 && next.m_kind != trainer::NextE::REPEAT )
        small.push_back( { IconE::REPEAT, m_ui.text( "home.repeat.card" ),
                           m_ui.text( t.m_repeat == 1 ? "home.next.repeat1" : "home.next.repeat",
                                      { std::to_string( t.m_repeat ) } ),
                           m_ui.text( "home.repeat.short", { std::to_string( t.m_repeat ) } ), 1 } );
    if ( t.m_mistakes > 0 )
        small.push_back( { IconE::TARGET_ARROW, m_ui.text( "home.mine.title" ),
                           m_ui.text( t.m_mistakes == 1 ? "home.mine.sub1" : "home.mine.sub",
                                      { std::to_string( t.m_mistakes ) } ),
                           m_ui.text( "home.mine.short", { std::to_string( t.m_mistakes ) } ), 2 } );
    if ( t.m_probe )
        small.push_back( { IconE::TROPHY, m_ui.text( "home.probe" ), m_ui.text( "home.probe.sub" ),
                           m_ui.text( "home.probe" ), 3 } );
    if ( !t.m_drill.empty() )
        small.push_back( { IconE::REFRESH, m_ui.text( "home.drill.title" ),
                           m_ui.text( "home.drill.sub", { m_ui.text( "drill." + t.m_drill ) } ),
                           m_ui.text( "home.drill.short" ), 4 } );
    if ( !small.empty() )
    {
        // Portrait: three in a row, but four fit side by side rather than leave one alone below.
        const int   count  = static_cast<int>( small.size() );
        const int   perRow = wide ? std::max( 3, count ) : count == 4 ? 4 : 3;
        const float gap = 14.0f, h = wide ? 68.0f : 104.0f;
        const float cw  = ( w - gap * ( perRow - 1 ) ) / perRow;
        for ( size_t i = 0; i < small.size(); ++i )
        {
            const SmallT   &s   = small[ i ];
            const Rectangle box = { x + ( i % perRow ) * ( cw + gap ), y + ( i / perRow ) * ( h + gap ), cw, h };
            const bool      hit = m_ui.card( box, 18.0f );
            if ( wide )
            {
                m_ui.icon( s.m_icon, { box.x + 32.0f, box.y + h * 0.5f }, 28.0f, theme::GoldText );
                const float room = cw - 60.0f - 14.0f;
                m_ui.draw( s.m_title, box.x + 60.0f, box.y + 11.0f,
                           m_ui.fitted( s.m_title, 20.0f, room, FontE::MEDIUM ),
                           theme::Cream, AlignE::LEFT, FontE::MEDIUM );
                drawLines( m_ui, s.m_sub, box.x + 60.0f, box.y + 37.0f, room, 16.0f, theme::Soft, 1 );
            }
            else
            {
                m_ui.icon( s.m_icon, { box.x + cw * 0.5f, box.y + 38.0f }, 36.0f, theme::GoldText );
                m_ui.draw( s.m_word, box.x + cw * 0.5f, box.y + 64.0f, m_ui.fitted( s.m_word, 21.0f, cw - 16.0f ),
                           theme::Cream, AlignE::CENTRE );
            }
            if ( hit )
                switch ( s.m_what )
                {
                case 0: startDaily(); break;
                case 1: startRepeat(); break;
                case 2: startMistakes(); break;
                case 3: startProbe(); break;
                case 5: startPuzzle(); break;
                default: startDrill( t.m_drill ); break;
                }
        }
        const int rowsUsed = ( static_cast<int>( small.size() ) + perRow - 1 ) / perRow;
        y += rowsUsed * ( h + gap ) - gap + ( wide ? 22.0f : 26.0f );
    }
    else
        y += wide ? 6.0f : 8.0f;

    // The seven courses: in landscape in one row, in portrait the Einstieg as a wide tile over two rows of three.
    m_ui.heading( m_ui.text( "home.courses" ), x, y, wide ? 16.0f : 18.0f );
    y += wide ? 28.0f : 32.0f;
    // In landscape the tiles grow into the room left below them (16:10), up to a limit.
    const int   count  = static_cast<int>( sizeof( Courses ) );
    const int   perRow = wide ? count : 3;
    const float gap = 14.0f, h = wide ? std::clamp( top + page.m_h - 24.0f - y, 130.0f, 166.0f ) : 136.0f;
    const float cw  = ( w - gap * ( perRow - 1 ) ) / perRow;
    const float wideH = 104.0f; // portrait: the Einstieg's tile
    for ( int i = 0; i < count; ++i )
    {
        const char                 course = Courses[ i ];
        const trainer::CourseCountT n     = trainer::courseCount( m_course, course );
        const int       at  = wide ? i : i - 1;
        const float     row = y + ( wide ? 0.0f : wideH + gap ) + ( at / perRow ) * ( h + gap );
        const Rectangle box = !wide && i == 0 ? Rectangle{ x, y, w, wideH }
                                              : Rectangle{ x + ( at % perRow ) * ( cw + gap ), row, cw, h };
        const std::string sub = n.m_started ? m_ui.text( "home.course.of", { std::to_string( n.m_mastered ),
                                                                             std::to_string( n.m_lessons ) } )
                                            : m_ui.text( "home.course.new" );
        const std::string name  = m_ui.text( std::string( "course." ) + course );
        const float       share = static_cast<float>( n.m_mastered ) / std::max( 1, n.m_lessons );
        bool              hit   = false;
        if ( box.width > 2.0f * cw )
        {
            // Portrait: the Einstieg across the page, its sign at the left, what it is beside its name.
            hit = m_ui.card( box, 22.0f );
            m_ui.icon( courseIcon( course ), { box.x + 46.0f, box.y + 46.0f }, 40.0f, theme::GoldText );
            const float tx = box.x + 90.0f, room = box.x + box.width - 24.0f - tx;
            m_ui.draw( name, tx, box.y + 20.0f, 26.0f, theme::Cream, AlignE::LEFT, FontE::SEMIBOLD );
            m_ui.draw( sub, box.x + box.width - 24.0f, box.y + 24.0f, 20.0f, theme::Soft, AlignE::RIGHT );
            const std::string about = m_ui.text( "home.course.E.sub" );
            m_ui.draw( about, tx, box.y + 54.0f, m_ui.fitted( about, 20.0f, room ), theme::Soft );
            m_ui.progressBar( { tx, box.y + box.height - 24.0f, room, 8.0f }, share );
        }
        else
            hit = m_ui.tile( box, courseIcon( course ), name, sub, share );
        if ( hit )
        {
            m_courseOpen = course;
            m_pageScroll = 0.0f;
        }
    }
    y += wide ? h : wideH + gap + 2 * ( h + gap ) - gap;
    return y - top;
}

float App::coursePage( RectT page, bool wide )
{
    const float x = page.m_x, w = page.m_w, top = page.m_y;
    float       y = top;
    const char  course = m_courseOpen;
    const trainer::CourseCountT n = trainer::courseCount( m_course, course );

    // The head: back, the course's name, how far it has come.
    if ( m_ui.toolButton( { x + 26.0f, y + 30.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
    {
        m_courseOpen = 0;
        m_pageScroll = 0.0f;
        return 0.0f;
    }
    m_ui.icon( courseIcon( course ), { x + 92.0f, y + 22.0f }, wide ? 32.0f : 38.0f, theme::GoldText );
    m_ui.draw( m_ui.text( std::string( "course." ) + course ), x + 120.0f, y, wide ? 36.0f : 42.0f, theme::TitleGold,
               AlignE::LEFT, FontE::TITLE );
    m_ui.draw( m_ui.text( "home.course.done", { std::to_string( n.m_mastered ), std::to_string( n.m_lessons ) } ),
               x + 120.0f, y + ( wide ? 44.0f : 52.0f ), wide ? 18.0f : 22.0f, theme::Soft );
    y += wide ? 90.0f : 104.0f;

    // A row per lesson: the ring of its stages, its name, its state, a line about it (or what opens it).
    std::vector<const trainer::LessonT *> list;
    for ( const trainer::LessonT &l : trainer::lessons() )
        if ( l.m_course == course && m_course.shown( l ) )
            list.push_back( &l );
    const int   perRow = wide ? 2 : 1;
    const float gap = 14.0f, h = wide ? 104.0f : 128.0f;
    const float cw  = ( w - gap * ( perRow - 1 ) ) / perRow;
    for ( size_t i = 0; i < list.size(); ++i )
    {
        const trainer::LessonT     &l    = *list[ i ];
        const std::string          &id   = l.m_id;
        const bool                  open = m_course.unlocked( id );
        const bool                  done = m_course.mastered( id );
        const trainer::LessonStateT s    = m_course.state( id );
        const Rectangle box = { x + ( i % perRow ) * ( cw + gap ), y + ( i / perRow ) * ( h + gap ), cw, h };
        if ( i == 0 )
            m_ui.preferFocus();
        const bool hit = m_ui.card( box, 22.0f, GlassE::PLAIN, open );
        const float k  = open ? 1.0f : 0.55f;

        // The ring: the stages climbed, a tick when mastered, a lock when locked.
        const int     rungs = static_cast<int>( l.m_rungs.size() );
        const float   r     = wide ? 32.0f : 38.0f;
        const Vector2 c     = { box.x + 20.0f + r, box.y + h * 0.5f };
        if ( done )
        {
            m_ui.progressRing( c, r, 1.0f, "" );
            m_ui.icon( IconE::CHECK, c, r * 0.9f, theme::GoldText );
        }
        else if ( !open )
        {
            m_ui.progressRing( c, r, 0.0f, "" );
            m_ui.icon( IconE::LOCK, c, r * 0.8f, Fade( theme::Soft, 0.8f ) );
        }
        else if ( s.m_testing )
            m_ui.progressRing( c, r, 1.0f, m_ui.text( "home.ring.test" ) );
        else
        {
            const int rung = std::min( s.m_rung + 1, rungs );
            m_ui.progressRing( c, r, s.m_tasks > 0 ? static_cast<float>( rung ) / rungs : 0.0f,
                               std::to_string( rung ) + "/" + std::to_string( rungs ) );
        }

        // The state as a chip at the right.
        std::string stateText;
        IconE       stateIcon = IconE::NONE;
        ChipE       stateKind = ChipE::NEUTRAL;
        if ( done )
        {
            stateText = m_ui.text( "status.mastered" );
            stateIcon = IconE::CHECK;
            stateKind = ChipE::MINT;
        }
        else if ( !open )
        {
            stateText = m_ui.text( "status.locked" );
            stateIcon = IconE::LOCK;
        }
        else if ( s.m_testing )
        {
            stateText = m_ui.text( "status.testing" );
            stateKind = ChipE::GOLDEN;
        }
        else if ( s.m_tasks > 0 )
        {
            stateText = m_ui.text( "home.state.running" );
            stateKind = ChipE::GOLDEN;
        }
        else
            stateText = m_ui.text( "status.new" );
        const float chipH = wide ? 32.0f : 38.0f;
        const float chipW = m_ui.chipWidth( stateText, stateIcon, chipH );
        const float tx    = c.x + r + 18.0f;
        const float right = box.x + cw - 18.0f;
        m_ui.chip( right, box.y + 16.0f, stateText, stateIcon, stateKind, AlignE::RIGHT, chipH );
        const std::string name = m_ui.text( "lesson." + id );
        const float       ts   = wide ? 22.0f : 26.0f;
        m_ui.draw( name, tx, box.y + 18.0f, m_ui.fitted( name, ts, right - chipW - 12.0f - tx, FontE::SEMIBOLD ),
                   Fade( theme::Cream, k ), AlignE::LEFT, FontE::SEMIBOLD );
        std::string about = m_ui.text( "lesson." + id + ".about" );
        if ( !open )
        {
            std::string names;
            for ( const std::string &need : l.m_requires )
                if ( !m_course.mastered( need ) )
                    names += ( names.empty() ? "" : ", " ) + m_ui.text( "lesson." + need );
            about = m_ui.text( "home.locked.by", { names } );
        }
        drawLines( m_ui, about, tx, box.y + ( wide ? 50.0f : 60.0f ), right - tx, wide ? 17.0f : 21.0f,
                   Fade( theme::Soft, k ), 2 );
        if ( hit )
            startSession( id );
    }
    const int rowsUsed = ( static_cast<int>( list.size() ) + perRow - 1 ) / perRow;
    y += rowsUsed * ( h + gap ) - gap;
    return y - top;
}

float App::playPage( RectT page, bool wide )
{
    const float  x = page.m_x, w = page.m_w, top = page.m_y;
    float        y = top;
    doko::Round &r = m_free.m_round;
    m_ui.draw( m_ui.text( "play.title" ), x, y, wide ? 40.0f : 48.0f, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    m_ui.draw( m_ui.text( "play.sub" ), x, y + ( wide ? 50.0f : 58.0f ), wide ? 20.0f : 24.0f, theme::Soft );
    y += wide ? 96.0f : 110.0f;

    const std::vector<RectT> cols = wide ? columns( { x, y, w, 0.0f }, { 1.5f, 1.0f }, 20.0f )
                                         : std::vector<RectT>{ { x, y, w, 0.0f }, { x, y, w, 0.0f } };
    // The free game: who sits at the table, how the list stands, the choices, the main action.
    const float rowH = wide ? 64.0f : 76.0f, segH = wide ? 48.0f : 60.0f;
    const float freeH = 24.0f + 84.0f + 14.0f + 3 * rowH + 18.0f + ( wide ? 60.0f : 80.0f ) + 24.0f;
    const RectT fc    = { cols[ 0 ].m_x, y, cols[ 0 ].m_w, freeH };
    m_ui.glass( rectOf( fc ), 22.0f );
    {
        const float pad = 22.0f, in = fc.m_w - 2.0f * pad;
        float       fy  = fc.m_y + 24.0f;
        m_ui.draw( m_ui.text( "home.free.title" ), fc.m_x + pad, fy, wide ? 30.0f : 34.0f, theme::Cream, AlignE::LEFT,
                   FontE::TITLE );
        std::string state = m_ui.text( "play.status.new" );
        if ( r.m_tournament && r.m_games > 0 )
            state = m_ui.text( "play.status.tournament",
                               { std::to_string( std::min( r.m_games + 1, doko::TournamentGames ) ),
                                                           std::to_string( doko::TournamentGames ),
                                                           std::to_string( r.m_totals[ 0 ] ) } );
        else if ( r.m_games > 0 )
            state = m_ui.text( "play.status.games",
                               { std::to_string( r.m_games ), std::to_string( r.m_totals[ 0 ] ) } );
        state += " · " +
                 m_ui.text( "free.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
        // The medallions at the right, the names under them.
        const float mr = wide ? 26.0f : 30.0f, step = wide ? 84.0f : 96.0f;
        const float mx = fc.m_x + fc.m_w - pad - 3.0f * step + step * 0.5f;
        for ( int i = 0; i < 3; ++i )
        {
            const Vector2 mc = { mx + i * step, fy + mr };
            drawCharacterMedal( mc, r.characterAt( i + 1 ), mr );
            m_ui.draw( seatName( i + 1 ), mc.x, mc.y + mr + 6.0f, m_ui.fitted( seatName( i + 1 ), 18.0f, step - 6.0f ),
                       theme::Cream, AlignE::CENTRE );
        }
        drawLines( m_ui, state, fc.m_x + pad, fy + ( wide ? 42.0f : 48.0f ), fc.m_w - 2.0f * pad - 3.0f * step,
                   wide ? 17.0f : 22.0f, theme::Soft, 2 );
        fy += 84.0f + 14.0f;
        // The choices: the opponents' level, free round or tournament, the counting question.
        const bool  playing = r.m_game && !r.m_game->isOver();
        const float labelW  = wide ? 150.0f : 160.0f, segW = in - labelW;
        auto        label   = [&]( const std::string &text, const std::string &sub )
        {
            const float size = wide ? 20.0f : 24.0f;
            m_ui.draw( text, fc.m_x + pad, fy + ( sub.empty() ? ( rowH - size ) * 0.5f : 8.0f ), size, theme::Cream,
                       AlignE::LEFT, FontE::MEDIUM );
            if ( !sub.empty() )
                m_ui.draw( sub, fc.m_x + pad, fy + size + 12.0f, m_ui.fitted( sub, 16.0f, labelW - 8.0f ),
                           theme::Mute );
        };
        const bool levelFree = ( !r.m_tournament || r.m_games == 0 ) && !playing;
        label( m_ui.text( "play.level" ),
               levelFree ? "" : m_ui.text( playing ? "play.fixed.game" : "play.fixed" ) );
        std::vector<std::string> levels;
        for ( int i = 0; i < doko::LevelCount; ++i )
            levels.push_back( m_ui.text( "level." + std::to_string( i ) ) );
        const Rectangle levelBox = { fc.m_x + pad + labelW, fy + ( rowH - segH ) * 0.5f, segW, segH };
        const int       level    = m_ui.segmented( levelBox, levels, r.m_level, levelFree );
        if ( level != r.m_level )
        {
            r.m_level                            = level;
            m_progress.m_choices[ "free.level" ] = std::to_string( level );
            save();
            saveRound();
        }
        fy += rowH;
        const bool modeFree = !playing && !r.m_practice;
        label( m_ui.text( "play.mode" ), modeFree ? "" : m_ui.text( "play.fixed.game" ) );
        const int mode = m_ui.segmented( { fc.m_x + pad + labelW, fy + ( rowH - segH ) * 0.5f, segW, segH },
                                         { m_ui.text( "play.mode.free" ), m_ui.text( "play.mode.tournament" ) },
                                         r.m_tournament ? 1 : 0, modeFree );
        if ( mode != ( r.m_tournament ? 1 : 0 ) )
        {
            // A new list either way (as on the reservation screen); the new deal waits for „Spielen“.
            const int keep  = r.m_level;
            r               = doko::Round();
            r.m_level       = keep;
            r.m_tournament  = mode == 1;
            r.m_dealer      = 3;
            r.castFrom( m_options.automatic() ? 7 : static_cast<std::uint64_t>( std::time( nullptr ) ) + m_seed++ );
            dealFreeGame();
            m_screen        = ScreenE::HOME;
            m_free.m_dealAt = -1.0;
            saveRound();
            m_toast      = m_ui.text( "free.new_list" );
            m_toastUntil = m_now + 1.5;
        }
        fy += rowH;
        label( m_ui.text( "play.ask" ), "" );
        const std::string asked = m_progress.m_choices.count( "free.ask" ) ? m_progress.m_choices.at( "free.ask" ) : "";
        int               ask   = 0;
        for ( int i = 0; i < 3; ++i )
            ask = asked == AskChoices[ i ] ? i : ask;
        const int newAsk = m_ui.segmented( { fc.m_x + pad + labelW, fy + ( rowH - segH ) * 0.5f, segW, segH },
                                           { m_ui.text( "play.ask.0" ), m_ui.text( "play.ask.1" ),
                                             m_ui.text( "play.ask.2" ) },
                                           ask );
        if ( newAsk != ask )
        {
            m_progress.m_choices[ "free.ask" ] = AskChoices[ newAsk ];
            save();
        }
        fy += rowH + 18.0f;
        const bool running = !r.m_hands[ 0 ].empty();
        m_ui.preferFocus();
        if ( m_ui.pill( { fc.m_x + pad, fy, in, wide ? 60.0f : 80.0f },
                        m_ui.text( running ? "home.free.continue" : "home.free.play" ), PillE::PRIMARY,
                        IconE::PLAYER_PLAY, true, wide ? 0.0f : 28.0f ) )
            startFreeGame();
    }
    float ry = wide ? y : y + freeH + 18.0f;

    // The game and the puzzle of the day, a shared game and „Meine Fehler“: a panel each. In landscape the last two
    // stand side by side under the free game.
    const std::vector<RectT> under =
        columns( { cols[ 0 ].m_x, 0.0f, cols[ 0 ].m_w, 0.0f }, { 1.0f, 1.0f }, 20.0f );
    float uy = y + freeH + 18.0f, low = 0.0f;
    const bool dailyDone = m_progress.m_dailyDone == today();
    const int  mine      = static_cast<int>( trainer::dueMistakes( m_progress.m_mistakes, today() ).size() );
    auto       side      = [&]( IconE icon, const std::string &title, const std::string &sub, const std::string &go,
                                bool enabled, int place )
    {
        // Where it stands: -1 the side column (portrait: the one column), 0 and 1 under the free game.
        const bool      below = wide && place >= 0;
        const RectT     col   = below ? under[ place ] : cols[ 1 ];
        float          &at    = below ? uy : ry;
        const float     pad  = 22.0f, room = col.m_w - 2.0f * pad - 44.0f;
        const float     subS = wide ? 18.0f : 22.0f;
        const float     subH = drawLines( m_ui, sub, 0, 0, room, subS, BLANK, 3, false );
        const float     pillH = wide ? 52.0f : 68.0f;
        const float     h    = 22.0f + 36.0f + subH + 16.0f + pillH + 22.0f;
        const Rectangle box  = { col.m_x, at, col.m_w, h };
        m_ui.glass( box, 22.0f );
        m_ui.icon( icon, { box.x + pad + 16.0f, box.y + 22.0f + 18.0f }, 32.0f, theme::GoldText );
        m_ui.draw( title, box.x + pad + 44.0f, box.y + 22.0f,
                   m_ui.fitted( title, wide ? 26.0f : 30.0f, room, FontE::TITLE ),
                   theme::Cream, AlignE::LEFT, FontE::TITLE );
        drawLines( m_ui, sub, box.x + pad + 44.0f, box.y + 22.0f + 38.0f, room, subS, theme::Soft, 3 );
        const float pw =
            std::min( col.m_w - 2.0f * pad, std::max( 170.0f, m_ui.width( go, 22.0f, FontE::SEMIBOLD ) + 60.0f ) );
        const bool  hit = m_ui.pill( { box.x + box.width - pad - pw, box.y + h - 22.0f - pillH, pw, pillH }, go,
                                     PillE::SECONDARY, IconE::NONE, enabled );
        if ( below )
            low = std::max( low, at + h );
        else
            at += h + 18.0f;
        return hit;
    };
    if ( side( IconE::CALENDAR_STAR, m_ui.text( "daily.title" ),
               m_ui.text( dailyDone ? "play.daily.done" : "play.daily.open" ),
               m_ui.text( dailyDone ? "play.daily.again" : "home.free.play" ), true, -1 ) )
        startDaily();
    const bool solved = m_progress.m_puzzleDone == today();
    if ( side( IconE::BULB, m_ui.text( "puzzle.title" ), m_ui.text( solved ? "play.puzzle.done" : "play.puzzle.open" ),
               m_ui.text( solved ? "play.daily.again" : "play.puzzle.go" ), true, -1 ) )
        startPuzzle();
    if ( side( IconE::USERS, m_ui.text( "code.card" ), m_ui.text( "code.card.sub" ), m_ui.text( "code.card.go" ), true,
               0 ) )
    {
        m_code.clear();
        m_screen = ScreenE::CODE;
    }
    if ( side( IconE::TARGET_ARROW, m_ui.text( "home.mine.title" ),
               mine > 0 ? m_ui.text( mine == 1 ? "home.mine.sub1" : "home.mine.sub", { std::to_string( mine ) } )
                        : m_ui.text( "play.mine.none" ),
               m_ui.text( "play.mine.go" ), mine > 0, 1 ) )
        startMistakes();
    const float bottom = std::max( { wide ? y + freeH : 0.0f, ry - 18.0f, low } );
    return bottom - top;
}

float App::morePage( RectT page, bool wide )
{
    const float   x = page.m_x, w = page.m_w, top = page.m_y;
    doko::RulesT &rules = m_progress.m_rules;
    m_ui.draw( m_ui.text( "more.title" ), x, top, wide ? 40.0f : 48.0f, theme::TitleGold, AlignE::LEFT, FontE::TITLE );
    const float start = top + ( wide ? 66.0f : 80.0f );
    const std::vector<RectT> cols = wide ? columns( { x, start, w, 0.0f }, { 1.0f, 1.0f }, 20.0f )
                                         : std::vector<RectT>{ { x, start, w, 0.0f }, { x, start, w, 0.0f } };
    float         ys[ 2 ] = { start, start };
    int           col     = 0;
    bool          changed = false;
    const float   rowH = wide ? 64.0f : 80.0f, segH = wide ? 48.0f : 60.0f, label = wide ? 20.0f : 24.0f;
    const float   sub = wide ? 16.0f : 21.0f, gap = 18.0f;
    int           mastered = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;

    // A panel at the foot of the column (the next in portrait): its glass and heading; returns its content's top.
    float panelX = 0.0f, panelW = 0.0f, ry = 0.0f;
    auto  panel = [&]( int which, const std::string &heading, float height )
    {
        col    = wide ? which : 0;
        panelX = cols[ col ].m_x;
        panelW = cols[ col ].m_w;
        ry     = m_ui.panel( { panelX, ys[ col ], panelW, height }, heading );
        ys[ col ] += height + gap;
    };
    // A row of a setting: its name and a line below at the left, the choice at the right.
    auto row = [&]( const std::string &name, const std::string &line, const std::vector<std::string> &options,
                    int current )
    {
        const float in   = panelW - 40.0f;
        float       word = 0.0f;
        for ( const std::string &o : options )
            word = std::max( word, m_ui.width( o, std::clamp( segH * 0.4f, 16.0f, 22.0f ), FontE::SEMIBOLD ) + 30.0f );
        const float sw = std::min( in * 0.6f, options.size() * std::max( word, wide ? 96.0f : 112.0f ) );
        const float lw = in - sw - 14.0f;
        m_ui.draw( name, panelX + 20.0f, ry + ( line.empty() ? ( rowH - label ) * 0.5f : rowH * 0.5f - label - 1.0f ),
                   m_ui.fitted( name, label, lw, FontE::MEDIUM ), theme::Cream, AlignE::LEFT, FontE::MEDIUM );
        if ( !line.empty() )
            drawLines( m_ui, line, panelX + 20.0f, ry + rowH * 0.5f + 3.0f, lw, sub, theme::Soft, 1 );
        const int chosen = m_ui.segmented( { panelX + panelW - 20.0f - sw, ry + ( rowH - segH ) * 0.5f, sw, segH },
                                           options, current );
        ry += rowH;
        return chosen;
    };
    const std::vector<std::string> offOn = { m_ui.text( "set.opt.off" ), m_ui.text( "set.opt.on" ) };
    const float                    noteW = ( wide ? cols[ 0 ].m_w : w ) - 40.0f;

    // The entries: the evening log, Blatt eingeben, the profiles, the manual, the credits.
    {
        const float entryH = wide ? 72.0f : 88.0f;
        panel( 0, m_ui.text( "more.entries" ), Ui::panelExtra( true ) + 5 * ( entryH + 8.0f ) - 8.0f );
        static const IconE icons[] = { IconE::NOTE, IconE::HAND_FINGER, IconE::USERS, IconE::BOOK,
                                       IconE::INFO_CIRCLE };
        static const char *keys[]  = { "more.log", "more.hand", "more.profiles", "more.manual", "more.credits" };
        for ( int i = 0; i < 5; ++i )
        {
            const Rectangle box = { panelX + 14.0f, ry, panelW - 28.0f, entryH };
            if ( i == 0 )
                m_ui.preferFocus();
            const bool hit = m_ui.card( box, 16.0f, GlassE::PLAIN );
            m_ui.icon( icons[ i ], { box.x + 30.0f, box.y + entryH * 0.5f }, wide ? 28.0f : 34.0f, theme::GoldText );
            const float tx = box.x + 62.0f, room = box.width - 62.0f - 44.0f;
            m_ui.draw( m_ui.text( keys[ i ] ), tx, box.y + entryH * 0.5f - label - 1.0f, label, theme::Cream,
                       AlignE::LEFT, FontE::SEMIBOLD );
            const std::string line = i == 2 && m_profiles.m_list.size() > 1
                                         ? m_ui.text( "more.profiles.who", { profileName( m_profiles.m_current ) } )
                                         : m_ui.text( std::string( keys[ i ] ) + ".sub" );
            drawLines( m_ui, line, tx, box.y + entryH * 0.5f + 3.0f, room, sub, theme::Soft, 1 );
            m_ui.icon( IconE::CHEVRON_RIGHT, { box.x + box.width - 24.0f, box.y + entryH * 0.5f }, 24.0f, theme::Soft );
            ry += entryH + 8.0f;
            if ( hit )
            {
                m_pageScroll = 0.0f;
                if ( i == 0 )
                    m_screen = ScreenE::LOG;
                else if ( i == 1 )
                    m_screen = ScreenE::HANDENTRY;
                else if ( i == 2 )
                    openProfiles();
                else
                    m_morePage = i == 3 ? MorePageE::MANUAL : MorePageE::CREDITS;
            }
        }
    }

    // Begriffe und Regeln (the glossary): a panel of its own.
    {
        const float entryH = wide ? 72.0f : 88.0f;
        panel( 1, m_ui.text( "more.look" ), Ui::panelExtra( true ) + entryH );
        const Rectangle box = { panelX + 14.0f, ry, panelW - 28.0f, entryH };
        const bool      hit = m_ui.card( box, 16.0f, GlassE::PLAIN );
        m_ui.icon( IconE::HELP, { box.x + 30.0f, box.y + entryH * 0.5f }, wide ? 28.0f : 34.0f, theme::GoldText );
        const float tx = box.x + 62.0f, room = box.width - 62.0f - 44.0f;
        m_ui.draw( m_ui.text( "more.glossary" ), tx, box.y + entryH * 0.5f - label - 1.0f, label, theme::Cream,
                   AlignE::LEFT, FontE::SEMIBOLD );
        drawLines( m_ui, m_ui.text( "more.glossary.sub" ), tx, box.y + entryH * 0.5f + 3.0f, room, sub, theme::Soft,
                   1 );
        m_ui.icon( IconE::CHEVRON_RIGHT, { box.x + box.width - 24.0f, box.y + entryH * 0.5f }, 24.0f, theme::Soft );
        if ( hit )
        {
            m_pageScroll = 0.0f;
            m_morePage   = MorePageE::GLOSSARY;
        }
    }

    // The rules.
    {
        const float note = m_ui.measureWrapped( m_ui.text( "set.note" ), noteW, sub );
        panel( 0, m_ui.text( "set.group.rules" ), Ui::panelExtra( true ) + 4 * rowH + note + 8.0f );
        int v = row( m_ui.text( "set.row.nines" ), m_ui.text( rules.m_nines ? "set.sub.nines1" : "set.sub.nines0" ),
                     { m_ui.text( "set.opt.without" ), m_ui.text( "set.opt.with" ) }, rules.m_nines ? 1 : 0 );
        if ( v != ( rules.m_nines ? 1 : 0 ) )
        {
            rules.m_nines = v == 1;
            changed       = true;
        }
        v = row( m_ui.text( "set.row.ten" ), m_ui.text( rules.m_secondTenBeatsFirst ? "set.sub.ten1" : "set.sub.ten0" ),
                 { m_ui.text( "set.opt.ten0" ), m_ui.text( "set.opt.ten1" ) }, rules.m_secondTenBeatsFirst ? 1 : 0 );
        if ( v != ( rules.m_secondTenBeatsFirst ? 1 : 0 ) )
        {
            rules.m_secondTenBeatsFirst = v == 1;
            changed                     = true;
        }
        v = row( m_ui.text( "set.row.special" ), m_ui.text( "set.sub.special" ), offOn, rules.m_specialPoints ? 1 : 0 );
        if ( v != ( rules.m_specialPoints ? 1 : 0 ) )
        {
            rules.m_specialPoints = v == 1;
            changed               = true;
        }
        const int swines = !rules.m_swines ? 0 : rules.m_swinesCovert ? 2 : 1;
        v = row( m_ui.text( "set.row.swines" ), m_ui.text( "set.sub.swines" + std::to_string( swines ) ),
                 { m_ui.text( "set.opt.swines0" ), m_ui.text( "set.opt.swines1" ), m_ui.text( "set.opt.swines2" ) },
                 swines );
        if ( v != swines )
        {
            rules.m_swines       = v > 0;
            rules.m_swinesCovert = v == 2;
            changed              = true;
        }
        m_ui.drawWrapped( m_ui.text( "set.note" ), panelX + 20.0f, ry + 2.0f, panelW - 40.0f, sub, theme::Soft );
    }

    // More house rules, all off at first: they count in the free game only (trainer::lessonRules).
    {
        const float note = m_ui.measureWrapped( m_ui.text( "set.house.note" ), noteW, sub );
        panel( 0, m_ui.text( "set.group.house" ), Ui::panelExtra( true ) + 4 * rowH + note + 8.0f );
        const struct
        {
            const char *m_id;   ///< the row's texts
            bool       &m_rule; ///< the rule
        } all[] = { { "karlchen", rules.m_karlchenCaught },
                    { "hyper", rules.m_hyper },
                    { "duty", rules.m_duty },
                    { "poverty", rules.m_poverty } };
        for ( const auto &r : all )
        {
            const std::string id   = r.m_id;
            const bool        idle = id == "hyper" && !rules.m_swines; // no Hyperschweine without Schweine
            const int         v    = row( m_ui.text( "set.row." + id ),
                                          m_ui.text( idle ? "set.sub.hyper0" : "set.sub." + id ), offOn, r.m_rule ? 1 : 0 );
            if ( v != ( r.m_rule ? 1 : 0 ) )
            {
                r.m_rule = v == 1;
                changed  = true;
            }
        }
        m_ui.drawWrapped( m_ui.text( "set.house.note" ), panelX + 20.0f, ry + 2.0f, panelW - 40.0f, sub, theme::Soft );
    }

    // The conventions: how the figures play, not a rule; the Nachspiel brings its lesson with it.
    {
        const float note = m_ui.measureWrapped( m_ui.text( "set.signs.note" ), noteW, sub );
        panel( 0, m_ui.text( "set.group.signs" ), Ui::panelExtra( true ) + 2 * rowH + note + 8.0f );
        const int signs = static_cast<int>( habits().m_signs );
        int       v     = row( m_ui.text( "set.row.signs" ), m_ui.text( "set.sub.signs" + std::to_string( signs ) ),
                               { m_ui.text( "set.opt.signs0" ), m_ui.text( "set.opt.signs1" ),
                                 m_ui.text( "set.opt.signs2" ) },
                               signs );
        if ( v != signs )
        {
            m_progress.m_choices[ "signs" ] = std::to_string( v );
            changed                         = true;
        }
        const int follow = habits().m_followUp ? 1 : 0;
        v                = row( m_ui.text( "set.row.follow" ), m_ui.text( "set.sub.follow" ), offOn, follow );
        if ( v != follow )
        {
            m_progress.m_choices[ "follow" ] = std::to_string( v );
            changed                          = true;
        }
        m_ui.drawWrapped( m_ui.text( "set.signs.note" ), panelX + 20.0f, ry + 2.0f, panelW - 40.0f, sub, theme::Soft );
    }

    // Sound and music.
    {
        panel( 1, m_ui.text( "set.group.sound" ), Ui::panelExtra( true ) + 3 * rowH - 6.0f );
        const std::vector<std::string> levels = { m_ui.text( "set.opt.vol0" ), m_ui.text( "set.opt.vol1" ),
                                                  m_ui.text( "set.opt.vol2" ), m_ui.text( "set.opt.vol3" ) };
        int v = row( m_ui.text( "set.row.volume" ), "", levels, m_ui.volume() );
        if ( v != m_ui.volume() )
        {
            m_ui.setVolume( v );
            m_progress.m_choices[ "volume" ] = std::to_string( v );
            m_ui.soundRight(); // to hear the new loudness
            changed = true;
        }
        const int music = m_ui.audio().musicLevel();
        v               = row( m_ui.text( "set.row.music" ), "", levels, music );
        if ( v != music )
        {
            m_ui.audio().setMusicLevel( v );
            m_progress.m_choices[ "music" ] = std::to_string( m_ui.audio().musicLevel() );
            changed                         = true;
        }
        const bool voices = m_ui.audio().voices();
        v                 = row( m_ui.text( "set.row.voices" ), m_ui.text( "set.sub.voices" ), offOn, voices ? 1 : 0 );
        if ( v != ( voices ? 1 : 0 ) )
        {
            m_ui.audio().setVoices( v == 1 );
            m_progress.m_choices[ "voices" ] = std::to_string( v );
            changed                          = true;
        }
    }

    // The look: text size, the cards' indices, the Spickzettel, the table cloth and the back (unlocked with lessons
    // mastered, PLAN 5: table colours with 5 and 15, the red back with 10; the program's own backs from the start).
    {
        const int        felts = mastered >= 15 ? 3 : mastered >= 5 ? 2 : 1;
        std::vector<int> backs = { 0 };
        if ( mastered >= 10 )
            backs.push_back( 1 );
        for ( int i = 0; i < Ui::OwnBacks; ++i )
            backs.push_back( 2 + i );
        const bool        locked  = felts < 3 || mastered < 10;
        const float       previewH = wide ? 112.0f : 132.0f;
        panel( 1, m_ui.text( "set.group.display" ), Ui::panelExtra( true ) + 6 * rowH + previewH - 6.0f );
        const int text  = chosen( "text", 100 );
        int       v     = row( m_ui.text( "set.row.text" ), m_ui.text( "set.sub.text" ), { "100 %", "120 %", "140 %" },
                               std::clamp( ( text - 100 ) / 20, 0, 2 ) );
        if ( v != std::clamp( ( text - 100 ) / 20, 0, 2 ) )
        {
            m_progress.m_choices[ "text" ] = std::to_string( 100 + 20 * v );
            changed                        = true;
        }
        const int index = chosen( "index", 0 ) != 0 ? 1 : 0;
        v               = row( m_ui.text( "set.row.index" ), m_ui.text( "set.sub.index" ), offOn, index );
        if ( v != index )
        {
            m_progress.m_choices[ "index" ] = std::to_string( v );
            changed                         = true;
        }
        const int four = chosen( "four", 0 ) != 0 ? 1 : 0;
        v              = row( m_ui.text( "set.row.four" ), m_ui.text( "set.sub.four" ), offOn, four );
        if ( v != four )
        {
            m_progress.m_choices[ "four" ] = std::to_string( v );
            changed                        = true;
        }
        const int crib = chosen( "free.crib", 0 ) != 0 ? 1 : 0;
        v              = row( m_ui.text( "set.row.crib" ), m_ui.text( "set.sub.crib" ), offOn, crib );
        if ( v != crib )
        {
            m_progress.m_choices[ "free.crib" ] = std::to_string( v );
            changed                             = true;
        }
        // The table cloth and the back: a chip-like button with the value that steps on.
        auto stepper = [&]( const std::string &name, const std::string &value )
        {
            const float in = panelW - 40.0f, bw = std::min( in * 0.58f, 300.0f );
            m_ui.draw( name, panelX + 20.0f, ry + ( rowH - label ) * 0.5f, label, theme::Cream, AlignE::LEFT,
                       FontE::MEDIUM );
            const Rectangle box = { panelX + panelW - 20.0f - bw, ry + ( rowH - segH ) * 0.5f, bw, segH };
            const bool      hit = m_ui.pill( box, value, PillE::SECONDARY, IconE::NONE, true, wide ? 19.0f : 22.0f );
            m_ui.icon( IconE::CHEVRON_RIGHT, { box.x + box.width - segH * 0.5f - 4.0f, box.y + segH * 0.5f },
                       segH * 0.42f, theme::Soft );
            ry += rowH;
            return hit;
        };
        const int felt = chosen( "felt", 0 );
        if ( stepper( m_ui.text( "set.row.felt" ), m_ui.text( "felt." + std::to_string( felt ) ) ) )
        {
            m_progress.m_choices[ "felt" ] = std::to_string( ( felt + 1 ) % felts );
            changed                        = true;
        }
        const int back = chosen( "back", 0 );
        if ( stepper( m_ui.text( "set.row.back" ), m_ui.text( "back." + std::to_string( back ) ) ) )
        {
            const auto next = std::find( backs.begin(), backs.end(), back );
            m_progress.m_choices[ "back" ] =
                std::to_string( next == backs.end() || next + 1 == backs.end() ? 0 : *( next + 1 ) );
            changed = true;
        }
        // The preview: a card on a patch of the chosen felt, and the back; the note on what is still locked.
        const float     cw    = wide ? 56.0f : 66.0f;
        const Rectangle patch = { panelX + 20.0f, ry + 6.0f, cw * 3.0f + 46.0f, previewH - 20.0f };
        const theme::FeltT f  = theme::feltOf( chosen( "felt", 0 ) );
        m_ui.fillRounded( patch, 16.0f, f.m_light, f.m_dark );
        DrawRectangleRoundedLinesEx( patch, 0.25f, 10, 1.0f, theme::Line );
        const float cy = patch.y + ( patch.height - cw * CardRatio ) * 0.5f;
        m_ui.drawCard( *doko::parseCard( "CQ" ), { patch.x + 11.0f, cy, cw, cw * CardRatio } );
        m_ui.drawCard( *doko::parseCard( "DT" ), { patch.x + 23.0f + cw, cy, cw, cw * CardRatio } );
        m_ui.drawBack( { patch.x + 35.0f + 2.0f * cw, cy, cw, cw * CardRatio } );
        if ( locked )
            drawLines( m_ui, m_ui.text( "felt.locked" ), patch.x + patch.width + 16.0f, patch.y + 6.0f,
                       panelW - 40.0f - patch.width - 16.0f, sub, theme::Soft, 4 );
    }

    // Taking the progress to another device.
    {
        const float note = m_ui.measureWrapped( m_ui.text( "set.progress.note" ), noteW, sub );
        const float pillH = wide ? 56.0f : 68.0f;
        panel( 1, m_ui.text( "set.group.progress" ), Ui::panelExtra( true ) + note + 12.0f + pillH );
        m_ui.drawWrapped( m_ui.text( "set.progress.note" ), panelX + 20.0f, ry, panelW - 40.0f, sub, theme::Soft );
        const float py = ry + note + 12.0f, half = ( panelW - 40.0f - 12.0f ) * 0.5f;
        if ( m_ui.pill( { panelX + 20.0f, py, half, pillH }, m_ui.text( "set.export.short" ), PillE::SECONDARY,
                        IconE::UPLOAD ) )
        {
            std::ofstream out( exportPath(), std::ios::binary | std::ios::trunc );
            out << trainer::saveProgress( m_progress );
            m_toast      = m_ui.text( "set.exported", { exportPath() } );
            m_toastUntil = m_now + 4.0;
        }
        if ( m_ui.pill( { panelX + 32.0f + half, py, half, pillH }, m_ui.text( "set.import.short" ), PillE::SECONDARY,
                        IconE::DOWNLOAD ) )
        {
            std::ifstream      in( exportPath(), std::ios::binary );
            std::stringstream  content;
            content << in.rdbuf();
            trainer::ProgressT loaded;
            if ( in && trainer::loadProgress( content.str(), loaded ) )
            {
                loaded.m_tempo = m_progress.m_tempo; // „Tempo messen“ belongs to this device, not to the file
                m_progress     = loaded;
                save();
                m_toast = m_ui.text( "set.imported" );
            }
            else
                m_toast = m_ui.text( "set.import_failed", { exportPath() } );
            m_toastUntil = m_now + 4.0;
        }
    }
    // This device: „Tempo messen“ (TempoView.cpp).
    {
        panel( 0, m_ui.text( "more.device" ), devicePanelHeight( wide ? cols[ 0 ].m_w : w, wide ) );
        devicePanel( { panelX, ry, panelW, 0.0f }, wide );
    }
    if ( changed )
    {
        m_ui.setLook( chosen( "felt", 0 ), chosen( "back", 0 ), chosen( "text", 100 ) / 100.0f,
                      chosen( "index", 0 ) != 0, chosen( "four", 0 ) != 0 );
        save();
    }
    return std::max( ys[ 0 ], ys[ 1 ] ) - gap - top;
}

float App::textPage( RectT page, const std::string &prefix )
{
    const bool  wide = m_ui.layer() == CanvasE::LANDSCAPE;
    const float x = page.m_x, top = page.m_y, w = std::min( page.m_w, 900.0f );
    if ( m_ui.toolButton( { x + 26.0f, top + 28.0f }, IconE::CHEVRON_LEFT, "", false, 56.0f ) )
    {
        m_morePage   = MorePageE::MAIN;
        m_pageScroll = 0.0f;
        return 0.0f;
    }
    m_ui.draw( m_ui.text( prefix + ".title" ), x + 76.0f, top + 4.0f, wide ? 36.0f : 42.0f, theme::TitleGold,
               AlignE::LEFT, FontE::TITLE );
    // The paragraphs prefix.1, prefix.2 … as long as there are texts for them.
    std::vector<std::string> paragraphs;
    for ( int i = 1; i < 40; ++i )
    {
        const std::string key = prefix + "." + std::to_string( i );
        const std::string t   = m_ui.text( key );
        if ( t == key )
            break;
        paragraphs.push_back( t );
    }
    const float size = wide ? 20.0f : 24.0f, inner = w - 48.0f;
    float       h    = 0.0f;
    for ( const std::string &p : paragraphs )
        h += m_ui.measureWrapped( p, inner, size ) + 14.0f;
    const Rectangle box = { x, top + 80.0f, w, h + 34.0f };
    m_ui.glass( box, 22.0f );
    float y = box.y + 20.0f;
    for ( size_t i = 0; i < paragraphs.size(); ++i )
        y += m_ui.drawWrapped( paragraphs[ i ], x + 24.0f, y, inner, size, i == 0 ? theme::Cream : theme::Soft ) +
             14.0f;
    return 80.0f + box.height;
}

} // namespace app
