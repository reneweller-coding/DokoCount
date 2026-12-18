/** @file App.cpp
 *  @brief The course map, the flow of a session, its result and the badges.
 *  @author DokoCount
 */
#include "app/App.h"

#include "trainer_core/Extras.h"
#include "trainer_core/Play.h"
#include "trainer_core/Simulation.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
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

constexpr double RightPause = 0.7; ///< seconds a right answer is shown before going on

/** @brief The progress file in the user's folder.
 *  @return its path
 */
std::string defaultProfile()
{
#if defined( __ANDROID__ )
    return std::string( GetAndroidApp()->activity->internalDataPath ) + "/progress.json";
#elif defined( _WIN32 )
    const char     *base = std::getenv( "APPDATA" );
    std::string     dir  = std::string( base ? base : "." ) + "/DokoCount";
    std::error_code ignored;
    std::filesystem::create_directories( dir, ignored );
    return dir + "/progress.json";
#else
    // Linux and the Steam Deck: the user's data folder (XDG), never the install folder, which an update replaces.
    // Before 1.3.0 the file landed in <install>/assets/DokoCount (APPDATA is unset there); it is moved over once.
    const char     *xdg  = std::getenv( "XDG_DATA_HOME" );
    const char     *home = std::getenv( "HOME" );
    const std::string base = xdg && *xdg ? std::string( xdg ) : home ? std::string( home ) + "/.local/share" : ".";
    const std::string dir  = base + "/DokoCount";
    std::error_code   ignored;
    std::filesystem::create_directories( dir, ignored );
    const std::string old = "./DokoCount"; // relative to the assets folder, where main() has changed to
    for ( const char *name : { "/progress.json", "/freegame.txt", "/freegame-original.txt" } )
        if ( std::filesystem::exists( old + name, ignored ) && !std::filesystem::exists( dir + name, ignored ) )
            std::filesystem::copy_file( old + name, dir + name, ignored );
    return dir + "/progress.json";
#endif
}

/** @brief Whether a question asks for a count of tricks (these get "Nachzählen").
 *  @param[in] q the question
 *  @return true for running totals
 */
bool countQuestion( const trainer::QuestionT &q )
{
    return q.m_prompt == "q.running_sum" || q.m_prompt == "q.placement_sum" || q.m_prompt == "q.side_sum" || q.m_prompt == "q.watch" ||
           q.m_prompt == "q.watch_now" || q.m_prompt == "q.opp_points" || q.m_prompt == "q.missing" ||
           q.m_prompt == "q.threshold" || q.m_prompt == "q.solo_left";
}

} // namespace

App::App( Ui &ui, const OptionsT &options )
    : m_ui( ui ), m_options( options ), m_course( m_progress ), m_auto( trainer::LearnerProfileT(), 7 )
{
    m_path = options.m_profile.empty() ? defaultProfile() : options.m_profile;
    std::ifstream in( m_path, std::ios::binary );
    const bool    known = static_cast<bool>( in );
    if ( in )
    {
        std::stringstream text;
        text << in.rdbuf();
        trainer::loadProgress( text.str(), m_progress );
    }
    // The free round left last time (it goes on when the free game is opened).
    if ( std::ifstream round{ roundPath(), std::ios::binary } )
    {
        std::stringstream text;
        text << round.rdbuf();
        m_free.m_round.load( text.str() );
    }
    auto choice = [this]( const char *key, int fallback )
    {
        const auto it = m_progress.m_choices.find( key );
        return it == m_progress.m_choices.end() ? fallback : std::atoi( it->second.c_str() );
    };
    // The loudness; before 1.2.4 there was only "sound" on or off.
    m_ui.setVolume( choice( "volume", choice( "sound", 1 ) != 0 ? 2 : 0 ) );
    m_ui.audio().setMusicLevel( choice( "music", 1 ) );
    m_ui.audio().setVoices( choice( "voices", 1 ) != 0 );
    m_ui.setLook( choice( "felt", 0 ), choice( "back", 0 ), choice( "text", 100 ) / 100.0f, choice( "index", 0 ) != 0 );
    m_seed   = static_cast<std::uint64_t>( std::time( nullptr ) );
    m_autoAt     = m_options.m_record.empty() ? 0.0 : 4.0; // a video: the first screen is looked at first
    m_afterTitle = known || options.m_autoplay ? ScreenE::HOME : ScreenE::INTRO;
    m_screen     = options.m_autoplay ? ScreenE::HOME : ScreenE::TITLE;
    if ( m_options.m_autoplay )
    {
        trainer::LearnerProfileT strong;
        strong.m_value   = 0.93;
        strong.m_pattern = 0.9;
        strong.m_memory  = 0.93;
        strong.m_side    = 0.93;
        strong.m_deck    = 0.9;
        strong.m_learn   = 0.05;
        strong.m_speed   = 0.5;
        m_auto           = trainer::SimLearner( strong, 11 );
        m_seed           = 1;
    }
    if ( m_options.m_screen == "kladde" )
        m_screen = ScreenE::KLADDE;
    else if ( m_options.m_screen == "log" )
        m_screen = ScreenE::LOG;
    else if ( m_options.m_screen == "settings" )
        m_screen = ScreenE::SETTINGS;
    else if ( m_options.m_screen == "stats" )
        m_screen = ScreenE::STATS;
    else if ( m_options.m_screen == "handentry" )
        m_screen = ScreenE::HANDENTRY;
    else if ( m_options.m_screen == "title" )
        m_screen = ScreenE::TITLE;
    else if ( m_options.m_screen == "bausteine" )
        m_screen = ScreenE::BAUSTEINE;
    else if ( m_options.m_screen.rfind( "intro", 0 ) == 0 ) // intro, intro2, intro3: the pages (for pictures)
    {
        m_screen    = ScreenE::INTRO;
        m_introPage = m_options.m_screen.size() > 5 ? m_options.m_screen[ 5 ] - '1' : 0;
    }
    else if ( m_options.m_screen.rfind( "free", 0 ) == 0 ) // free, freereview, freestelle, freepractice, freetip
        startFreeGame();
    if ( m_options.m_lesson == "probe" )
        startProbe();
    else if ( m_options.m_lesson == "daily" )
        startDaily();
    else if ( m_options.m_lesson == "mine" || m_options.m_screen.rfind( "mine", 0 ) == 0 ) // minehand, mineask ...
        startMistakes();
    else if ( !m_options.m_lesson.empty() && trainer::findLesson( m_options.m_lesson ) )
        startSession( m_options.m_lesson );
    m_shownScreen = m_screen; // the first screen comes without a fade
}

int App::today()
{
    return static_cast<int>( std::time( nullptr ) / 86400 );
}

void App::save() const
{
    std::ofstream out( m_path, std::ios::binary | std::ios::trunc );
    out << trainer::saveProgress( m_progress );
}

int App::place() const
{
    int mastered = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;
    return mastered < 5 ? 0 : mastered < 13 ? 1 : mastered < 23 ? 2 : 3;
}

bool App::frame()
{
    static long frames = 0;
    m_now              = !m_options.m_record.empty() ? ++frames / static_cast<double>( m_options.m_fps )
                                                   : m_options.m_autoplay ? ++frames / 60.0 : GetTime();
    musicFrame();
#if !defined( __ANDROID__ )
    // F11 and Alt+Enter: borderless fullscreen and back (not in automatic runs, whose window is hidden).
    const bool alt = IsKeyDown( KEY_LEFT_ALT ) || IsKeyDown( KEY_RIGHT_ALT );
    if ( !m_options.m_autoplay && ( IsKeyPressed( KEY_F11 ) || ( alt && IsKeyPressed( KEY_ENTER ) ) ) )
        ToggleBorderlessWindowed();
#endif
    if ( IsKeyPressed( KEY_BACK ) || IsKeyPressed( KEY_ESCAPE ) || m_ui.padBack() )
    {
        if ( m_screen == ScreenE::HOME || m_screen == ScreenE::TITLE )
            m_quit = true;
        else
            m_screen = ScreenE::HOME;
    }
    // Start on the gamepad: home from anywhere, but it never quits.
    if ( m_ui.padHome() )
        m_screen = ScreenE::HOME;
    // The canvas once the screen of this frame is known.
    if ( canvasOf() == CanvasE::LANDSCAPE )
        m_ui.beginFrame( CanvasE::LANDSCAPE );
    else
        m_ui.beginFrame( true, seamOf() );

    if ( m_screen != m_shownScreen )
    {
        m_shownScreen = m_screen;
        m_changedAt   = m_now;
    }

    m_ui.beginCanvas();
    m_ui.drawBackground();
    switch ( m_screen )
    {
    case ScreenE::TITLE: title(); break;
    case ScreenE::INTRO: intro(); break;
    case ScreenE::HOME: home(); break;
    case ScreenE::SETTINGS: settings(); break;
    case ScreenE::SESSION: session(); break;
    case ScreenE::RESULT: result(); break;
    case ScreenE::KLADDE: kladde(); break;
    case ScreenE::LOG: logScreen(); break;
    case ScreenE::FREE: freePlay(); break;
    case ScreenE::REVIEW: reviewScreen(); break;
    case ScreenE::STATS: statsScreen(); break;
    case ScreenE::HANDENTRY: handEntry(); break;
    case ScreenE::BAUSTEINE: bausteine(); break;
    }
    if ( m_screen == ScreenE::SESSION )
        drawFlash();
    if ( m_screen == ScreenE::RESULT )
        drawCelebration();
    drawTransition();
    if ( m_now < m_toastUntil )
    {
        const float w = m_ui.canvasWidth(), h = m_ui.canvasHeight();
        DrawRectangleRounded( { 60.0f, h - 100.0f, w - 120.0f, 70.0f }, 1.0f, 16, Fade( theme::FeltDark, 0.92f ) );
        m_ui.draw( m_toast, w * 0.5f, h - 82.0f, 32.0f, colours::Gold, AlignE::CENTRE );
    }
    m_ui.endCanvas();
    BeginDrawing();
    ClearBackground( ColorBrightness( m_ui.felt(), -0.3f ) );
    m_ui.present();
    return !m_quit;
}

CanvasE App::canvasOf() const
{
    return m_screen == ScreenE::BAUSTEINE ? CanvasE::LANDSCAPE : CanvasE::SPLIT;
}

float App::seamOf() const
{
    switch ( m_screen )
    {
    case ScreenE::HOME: return 640.0f;
    case ScreenE::SETTINGS: return 600.0f;
    case ScreenE::KLADDE: return 650.0f;
    case ScreenE::STATS: return 668.0f;
    case ScreenE::LOG: return 547.0f;
    case ScreenE::RESULT: return 780.0f;
    case ScreenE::REVIEW: return m_reviewPick >= 0 && m_review ? SplitAt : 640.0f;
    default: return SplitAt;
    }
}

void App::musicFrame()
{
    std::string cue = "menu";
    if ( m_screen == ScreenE::SESSION )
        cue = "lesson";
    else if ( m_screen == ScreenE::FREE )
        cue = m_tableCue;
    m_ui.audio().frame( m_now, cue );
}

void App::drawTransition()
{
    // The screen that was changed to during the last frame has already been drawn once: fade it in from the felt.
    // The autoplay runs without, so a picture after a fixed number of frames shows the screen itself.
    const double fade = 0.18;
    if ( fast() || m_changedAt < 0.0 || m_now - m_changedAt >= fade )
        return;
    const float t = static_cast<float>( ( m_now - m_changedAt ) / fade );
    m_ui.drawBackground( ( 1.0f - t ) * ( 1.0f - t ) );
}

void App::drawFlash()
{
    if ( m_flashAt < 0.0 || m_now - m_flashAt > 0.6 )
        return;
    const float     t      = static_cast<float>( ( m_now - m_flashAt ) / 0.6 );
    const Color     colour = m_flashRight ? colours::Good : colours::Amber;
    const float     grow   = 4.0f + 10.0f * t;
    const Rectangle b      = m_flashBox;
    const Rectangle glow   = { b.x - grow, b.y - grow, b.width + 2 * grow, b.height + 2 * grow };
    const float     r      = std::clamp( 36.0f / std::max( 1.0f, std::min( glow.width, glow.height ) ), 0.0f, 1.0f );
    DrawRectangleRounded( b, std::clamp( 32.0f / std::max( 1.0f, std::min( b.width, b.height ) ), 0.0f, 1.0f ), 8,
                          Fade( colour, 0.45f * ( 1.0f - t ) ) );
    DrawRectangleRoundedLinesEx( glow, r, 8, 4.0f, Fade( colour, 0.7f * ( 1.0f - t ) ) );
}

void App::drawCelebration()
{
    const double length = 1.5;
    if ( m_celebrateAt < 0.0 )
        return;
    const double age = m_now - m_celebrateAt;
    if ( age > length || ( age > 0.1 && m_ui.released() ) )
    {
        m_celebrateAt = -1.0;
        return;
    }
    // The suits shrink away in the last quarter (shapes laid over each other show their seams when faded).
    const float t      = static_cast<float>( age / length );
    const float shrink = t < 0.75f ? 1.0f : ( 1.0f - t ) / 0.25f;
    // Eighteen suits fall, each at its own place, pace and sway.
    for ( int i = 0; i < 18; ++i )
    {
        const unsigned h     = static_cast<unsigned>( i ) * 2654435761u;
        const float    x     = 30.0f + static_cast<float>( h % 660 );
        const float    speed = 520.0f + static_cast<float>( ( h >> 10 ) % 380 );
        const float    delay = static_cast<float>( ( h >> 20 ) % 40 ) / 100.0f;
        const float    a     = static_cast<float>( age ) - delay;
        if ( a < 0.0f )
            continue;
        const float y    = -40.0f + a * speed;
        const float sway = std::sin( a * 3.0f + i ) * 18.0f;
        const PipE  pip  = static_cast<PipE>( i % 4 );
        const bool  red  = pip == PipE::HEARTS || pip == PipE::DIAMONDS;
        const float size = ( 30.0f + static_cast<float>( ( h >> 6 ) % 18 ) ) * shrink;
        m_ui.drawPip( pip, { x + sway, y }, size, red ? Color{ 206, 72, 62, 255 } : colours::Paper );
    }
}

std::string App::status( const std::string &id ) const
{
    if ( !m_course.unlocked( id ) )
        return m_ui.text( "status.locked" );
    if ( m_course.mastered( id ) )
        return m_ui.text( "status.mastered" );
    const trainer::LessonStateT s = m_course.state( id );
    if ( s.m_testing )
        return m_ui.text( "status.testing" );
    if ( s.m_tasks == 0 )
        return m_ui.text( "status.new" );
    const trainer::LessonT *lesson = trainer::findLesson( id );
    return m_ui.text( "status.rung", { std::to_string( s.m_rung + 1 ), std::to_string( lesson->m_rungs.size() ) } );
}

void App::home()
{
    const int series = trainer::streak( m_progress.m_days, today() );
    m_ui.draw( m_ui.text( "app.title" ), 30.0f, 22.0f, 56.0f, colours::Gold );
    m_ui.draw( m_ui.text( "place." + std::to_string( place() ) ) + " · " + m_ui.text( trainer::titleKey( m_progress ) ), 30.0f,
               86.0f, 26.0f, colours::Light );
    m_ui.draw( m_ui.text( "home.series", { std::to_string( series ) } ), CanvasW - 30.0f, 34.0f, 26.0f, colours::Soft,
               AlignE::RIGHT );
    m_ui.draw( m_ui.text( "home.badges" ) + ": " + std::to_string( m_progress.m_badges.size() ), CanvasW - 30.0f, 70.0f,
               26.0f, colours::Soft, AlignE::RIGHT );

    // The courses as tabs.
    const char tabs[] = { 'A', 'K', 'P', 'B', 'S', 'T' };
    const int  count  = static_cast<int>( sizeof( tabs ) );
    const float tabW  = ( CanvasW - 40.0f - ( count - 1 ) * 6.0f ) / count;
    for ( int i = 0; i < count; ++i )
    {
        const Rectangle   box   = { 20.0f + i * ( tabW + 6.0f ), 130.0f, tabW, 64.0f };
        const bool        on    = m_tab == tabs[ i ];
        const std::string label = m_ui.text( std::string( "course." ) + tabs[ i ] );
        // The longer names a little smaller, so that six tabs fit.
        const float size = std::min( 28.0f, 28.0f * ( tabW - 12.0f ) / std::max( 1.0f, m_ui.width( label, 28.0f ) ) );
        if ( m_ui.button( box, label, size, true, on ? colours::Gold : Fade( colours::Paper, 0.8f ) ) )
        {
            m_tab    = tabs[ i ];
            m_scroll = 0.0f;
        }
        // The course's progress as a thin bar along the tab's foot.
        int all = 0, mastered = 0;
        for ( const trainer::LessonT &l : trainer::lessons() )
            if ( l.m_course == tabs[ i ] )
            {
                ++all;
                mastered += m_course.mastered( l.m_id ) ? 1 : 0;
            }
        const Rectangle bar = { box.x + 14.0f, box.y + box.height - 13.0f, box.width - 28.0f, 4.0f };
        DrawRectangleRounded( bar, 1.0f, 4, Fade( colours::Ink, 0.15f ) );
        if ( mastered > 0 )
            DrawRectangleRounded( { bar.x, bar.y, bar.width * mastered / std::max( 1, all ), bar.height }, 1.0f, 4,
                                  on ? Color{ 40, 110, 60, 255 } : Color{ 60, 140, 80, 255 } );
    }

    // The lessons of the course, scrollable.
    std::vector<const trainer::LessonT *> list;
    for ( const trainer::LessonT &l : trainer::lessons() )
        if ( l.m_course == m_tab )
            list.push_back( &l );
    // Landscape: the menu (header, tabs, the buttons) left of the cut, the lessons right of it.
    const bool  wide = m_ui.split();
    const float top = wide ? m_ui.seam() + 16.0f : 214.0f, bottom = wide ? CanvasH - 16.0f : 930.0f, rowH = 104.0f;
    const float content = list.size() * rowH;
    m_scroll            = std::clamp( m_scroll + GetMouseWheelMove() * 60.0f, std::min( 0.0f, bottom - top - content ), 0.0f );
    if ( IsMouseButtonDown( MOUSE_BUTTON_LEFT ) && CheckCollisionPointRec( m_ui.pointer(), { 0, top, CanvasW, bottom - top } ) )
        m_scroll = std::clamp( m_scroll + GetMouseDelta().y / std::max( 0.1f, m_ui.scale() ),
                               std::min( 0.0f, bottom - top - content ), 0.0f );
    const bool dragging = std::abs( GetMouseDelta().y ) > 2.0f;
    m_ui.clip( { 0.0f, top, CanvasW, bottom - top } );
    std::string next; // the lesson the autoplay takes
    float       y = top + m_scroll;
    for ( const trainer::LessonT *l : list )
    {
        const std::string &id   = l->m_id;
        const bool         open = m_course.unlocked( id );
        const bool         done = m_course.mastered( id );
        const Rectangle    row  = { 30.0f, y, CanvasW - 60.0f, rowH - 12.0f };
        const Color        dark = { 40, 120, 60, 255 };
        DrawRectangleRounded( { row.x + 2, row.y + 4, row.width, row.height }, 0.2f, 8,
                              Fade( BLACK, open ? 0.22f : 0.08f ) );
        DrawRectangleRounded( row, 0.2f, 8, open ? colours::Paper : Fade( colours::Paper, 0.25f ) );
        if ( done )
            DrawRectangleRounded( { row.x, row.y, 10.0f, row.height }, 1.0f, 4, colours::Gold );
        const Color ink = open ? colours::Ink : Fade( colours::Ink, 0.55f );
        m_ui.draw( m_ui.text( "lesson." + id ), row.x + 24, row.y + 10, 36.0f, ink );
        // The line about the lesson shrinks a little where it would run into the stages' pips.
        const std::string about = m_ui.text( "lesson." + id + ".about" );
        const float       room  = row.width - 48.0f - ( open ? 26.0f + 20.0f * l->m_rungs.size() + 8.0f : 0.0f );
        const float       aboutSize =
            std::max( 18.0f, std::min( 23.0f, 23.0f * room / std::max( 1.0f, m_ui.width( about, 23.0f ) ) ) );
        m_ui.draw( about, row.x + 24, row.y + 56 + ( 23.0f - aboutSize ) * 0.5f, aboutSize, Fade( ink, 0.72f ) );
        m_ui.draw( status( id ), row.x + row.width - 16, row.y + 12, 24.0f, done ? dark : Fade( ink, 0.8f ), AlignE::RIGHT );
        // The stages as pips under the status: filled the rungs climbed, a ring the one now, a diamond the stage
        // test (gold when passed, outlined gold while it runs).
        if ( open )
        {
            const trainer::LessonStateT s     = m_course.state( id );
            const int                   rungs = static_cast<int>( l->m_rungs.size() );
            const float                 cy    = row.y + 68.0f;
            float                       cx    = row.x + row.width - 26.0f;
            if ( done )
                m_ui.drawPip( PipE::DIAMONDS, { cx, cy }, 24.0f, colours::Gold );
            else if ( s.m_testing )
            {
                m_ui.drawPip( PipE::DIAMONDS, { cx, cy }, 24.0f, colours::Gold );
                m_ui.drawPip( PipE::DIAMONDS, { cx, cy }, 13.0f, colours::Paper );
            }
            else
                m_ui.drawPip( PipE::DIAMONDS, { cx, cy }, 24.0f, Fade( colours::Ink, 0.15f ) );
            cx -= 26.0f;
            for ( int r = rungs - 1; r >= 0; --r, cx -= 20.0f )
            {
                const bool climbed = done || r < s.m_rung;
                const bool now     = !done && r == s.m_rung && s.m_tasks > 0;
                if ( climbed )
                    DrawCircleV( { cx, cy }, 6.5f, dark );
                else if ( now )
                {
                    DrawCircleV( { cx, cy }, 6.5f, Fade( dark, 0.25f ) );
                    DrawRing( { cx, cy }, 5.0f, 7.0f, 0.0f, 360.0f, 24, dark );
                }
                else
                    DrawRing( { cx, cy }, 5.0f, 6.5f, 0.0f, 360.0f, 24, Fade( colours::Ink, 0.22f ) );
            }
        }
        // A row out of view is for the gamepad only; when its focus goes there, the list scrolls to show it.
        const bool inView = row.y >= top - 1 && row.y + row.height <= bottom + 1;
        // Out of view the box stays at the list's edge, so that the focus finds it on the list's side of the cut.
        Rectangle focusBox = row;
        if ( !inView && wide )
            focusBox.y = row.y < top ? top - row.height * 0.5f : bottom - row.height * 0.5f;
        if ( open && !dragging && m_ui.tapped( focusBox, inView ? TargetE::BUTTON : TargetE::HIDDEN ) )
            startSession( id );
        if ( open && !dragging && !inView && m_ui.focused() )
            m_scroll = std::clamp( m_scroll + ( row.y < top ? top - row.y + 8.0f : bottom - row.y - row.height - 8.0f ),
                                   std::min( 0.0f, bottom - top - content ), 0.0f );
        y += rowH;
    }
    EndScissorMode();
    for ( const trainer::LessonT &l : trainer::lessons() )
        if ( next.empty() && m_course.unlocked( l.m_id ) && !m_course.mastered( l.m_id ) )
            next = l.m_id;

    // The other screens: three rows.
    const bool        dailyDone = m_progress.m_dailyDone == today();
    const int         due       = static_cast<int>( m_course.due( today() ).size() );
    const std::string drill     = trainer::drillKind( m_progress );
    const float       w3 = 213.0f, gap = 10.0f, x0 = 30.0f;
    const float       bh = wide ? 92.0f : 76.0f;
    const float       ry[ 3 ] = { wide ? 226.0f : 944.0f, wide ? 332.0f : 1033.0f, wide ? 438.0f : 1122.0f };
    if ( m_ui.button( { x0, ry[ 0 ], w3, bh }, m_ui.text( "home.free" ), 28.0f, true, colours::Gold ) )
        startFreeGame();
    if ( m_ui.button( { x0 + w3 + gap, ry[ 0 ], w3, bh }, m_ui.text( dailyDone ? "home.daily.done" : "home.daily" ),
                      24.0f ) )
        startDaily();
    if ( m_ui.button( { x0 + 2 * ( w3 + gap ), ry[ 0 ], w3, bh }, m_ui.text( "home.probe" ), 28.0f ) )
        startProbe();
    // The second row: what comes back. Long labels are written smaller so that they stay on their button.
    auto fit = [&]( const std::string &label, float size )
    { return std::min( size, size * ( w3 - 18.0f ) / std::max( 1.0f, m_ui.width( label, size ) ) ); };
    const int         mine       = static_cast<int>( trainer::dueMistakes( m_progress.m_mistakes, today() ).size() );
    const std::string repeatText = m_ui.text( "home.repeat", { std::to_string( due ) } );
    const std::string drillText =
        drill.empty() ? m_ui.text( "home.drill.none" ) : m_ui.text( "home.drill", { m_ui.text( "drill." + drill ) } );
    const std::string mineText = m_ui.text( "home.mine", { std::to_string( mine ) } );
    if ( m_ui.button( { x0, ry[ 1 ], w3, bh }, repeatText, fit( repeatText, 24.0f ), due > 0 ) )
        startRepeat();
    if ( m_ui.button( { x0 + w3 + gap, ry[ 1 ], w3, bh }, drillText, fit( drillText, 24.0f ), !drill.empty() ) )
        startDrill( drill );
    if ( m_ui.button( { x0 + 2 * ( w3 + gap ), ry[ 1 ], w3, bh }, mineText, fit( mineText, 24.0f ), mine > 0 ) )
        startMistakes();
    if ( m_ui.button( { x0, ry[ 2 ], w3, bh }, m_ui.text( "home.kladde" ), 28.0f ) )
        m_screen = ScreenE::KLADDE;
    if ( m_ui.button( { x0 + w3 + gap, ry[ 2 ], w3, bh }, m_ui.text( "home.log" ), 24.0f ) )
        m_screen = ScreenE::LOG;
    if ( m_ui.button( { x0 + 2 * ( w3 + gap ), ry[ 2 ], w3, bh }, m_ui.text( "ui.settings" ), 24.0f ) )
        m_screen = ScreenE::SETTINGS;

    // --screen holdhome keeps the autoplay on the course map (the gamepad's pictures).
    if ( m_options.m_autoplay && m_now > m_autoAt && m_options.m_screen != "holdhome" )
    {
        if ( next.empty() )
            m_autoDone = true;
        else
        {
            const trainer::LessonT *l = trainer::findLesson( next );
            m_tab                     = l->m_course;
            startSession( next );
        }
        m_autoAt = m_now + pause( 0.05, 3.0 );
    }
}

void App::startSession( const std::string &lesson )
{
    const trainer::LessonT *l = trainer::findLesson( lesson );
    m_session                 = SessionT();
    m_session.m_lesson        = lesson;
    m_session.m_total         = l ? l->m_session : 1;
    m_session.m_errorsBefore  = m_progress.m_errors;
    m_screen                  = ScreenE::SESSION;
    startTask();
    if ( l && ( l->m_course == 'T' || l->m_course == 'S' ) )
        m_session.m_phase = PhaseE::INTRO; // the technique, or the stage's principle (Spielführung), is explained first
}

void App::startProbe()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::PROBE;
    m_session.m_lesson = "probe";
    m_session.m_queue  = trainer::makeProbe( m_progress.m_rules, m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startRepeat()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::REPEAT;
    m_session.m_lesson = "repeat";
    m_session.m_queue  = trainer::reviewTasks( m_course, m_progress, today(), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    if ( m_session.m_queue.empty() )
        return;
    m_screen = ScreenE::SESSION;
    startTask();
}

void App::startDrill( const std::string &kind )
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::DRILL;
    m_session.m_lesson = "drill";
    m_session.m_drill  = kind;
    m_session.m_queue  = trainer::drillTasks( kind, m_progress.m_rules, m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startMistakes()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::MISTAKES;
    m_session.m_lesson = "mine";
    m_session.m_queue  = trainer::mistakeTasks( m_progress.m_mistakes, today(), m_seed++ );
    m_session.m_total  = static_cast<int>( m_session.m_queue.size() );
    if ( m_session.m_queue.empty() )
        return;
    m_screen = ScreenE::SESSION;
    startTask();
}

void App::startDaily()
{
    m_session          = SessionT();
    m_session.m_kind   = KindE::DAILY;
    m_session.m_lesson = "daily";
    m_session.m_total  = 1;
    m_screen           = ScreenE::SESSION;
    startTask();
}

void App::startTask()
{
    SessionT &s = m_session;
    if ( s.m_kind == KindE::PROBE || s.m_kind == KindE::REPEAT || s.m_kind == KindE::DRILL ||
         s.m_kind == KindE::MISTAKES )
    {
        s.m_task = s.m_queue.front();
        s.m_queue.erase( s.m_queue.begin() );
    }
    else if ( s.m_kind == KindE::DAILY )
        s.m_task = trainer::makeDailyGame( m_progress.m_rules, today() );
    else
        s.m_task = m_course.next( s.m_lesson, m_seed++ );
    s.m_step     = 0;
    s.m_question = 0;
    s.m_answers.clear();
    s.m_seconds.clear();
    s.m_entry.clear();
    s.m_mask      = 0;
    s.m_pile      = 0;
    s.m_revealed  = s.m_task.m_partiesShown;
    s.m_taskStart = m_now;
    s.m_shownAt   = m_now;
    s.m_game.reset();
    s.m_lastTrick.reset();
    widgetStart();
    if ( s.m_task.m_play )
    {
        s.m_game  = trainer::startPlay( s.m_task );
        s.m_phase = PhaseE::PLAY;
        s.m_botAt = m_now + 0.6;
        return;
    }
    s.m_phase = PhaseE::SHOW;
    if ( m_options.m_autoplay )
    {
        double                       seconds = 0.0;
        std::vector<trainer::ErrorE> made;
        s.m_autoAnswers = m_auto.answer( s.m_task, seconds, made );
    }
    const trainer::StepT &first = s.m_task.m_steps.front();
    if ( first.m_kind == trainer::StepKindE::CARDS || first.m_kind == trainer::StepKindE::SITUATION )
        advance(); // ask at once, or go on
}

bool App::turnableStep() const
{
    const trainer::TaskT &t = m_session.m_task;
    if ( m_session.m_step >= static_cast<int>( t.m_steps.size() ) )
        return false;
    const trainer::StepT &step = t.m_steps[ m_session.m_step ];
    if ( step.m_kind == trainer::StepKindE::TRICK )
        return true;
    // The placement's running part: tricks shown as cards but counted.
    return t.m_type == trainer::TaskTypeE::PLACEMENT && step.m_counted;
}

void App::advance()
{
    SessionT             &s = m_session;
    const trainer::TaskT &t = s.m_task;
    if ( s.m_question < static_cast<int>( t.m_questions.size() ) && t.m_questions[ s.m_question ].m_afterStep == s.m_step )
    {
        s.m_phase   = PhaseE::ASK;
        s.m_entry.clear();
        s.m_mask    = 0;
        s.m_askedAt = m_now;
        s.m_shownAt = m_now;
        return;
    }
    ++s.m_step;
    if ( s.m_step >= static_cast<int>( t.m_steps.size() ) )
    {
        finishTask();
        return;
    }
    s.m_phase   = PhaseE::SHOW;
    s.m_shownAt = m_now;
    const trainer::StepT &step = t.m_steps[ s.m_step ];
    const bool            asks = s.m_question < static_cast<int>( t.m_questions.size() ) &&
                      t.m_questions[ s.m_question ].m_afterStep == s.m_step;
    if ( !turnableStep() && ( step.m_kind == trainer::StepKindE::CARDS || asks ) )
        advance();
}

void App::answer( int value )
{
    SessionT                 &s = m_session;
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    s.m_answers.push_back( value );
    s.m_seconds.push_back( m_now - s.m_askedAt );
    s.m_lastRight = trainer::isRight( q, value );
    m_flashRight  = s.m_lastRight;
    m_flashAt     = m_ui.tappedNow( m_flashBox ) ? m_now : -1.0;
    s.m_explain.clear();
    if ( q.m_grade == trainer::GradeE::BET )
    {
        s.m_betScore += trainer::betScore( value, q.m_answer >= 3 );
        ++s.m_bets;
    }
    if ( !s.m_lastRight )
    {
        const trainer::ErrorE error = trainer::classify( s.m_task, s.m_question, value );
        s.m_explain                 = m_ui.text( "err." + trainer::errorKey( error ) );
        m_ui.soundWrong();
    }
    else
    {
        m_ui.soundRight();
        // A Doppelkopf counted right: a trick of 40 or more inside a right running total.
        if ( countQuestion( q ) && !s.m_task.m_play )
            for ( int i = 0; i <= q.m_afterStep && i < static_cast<int>( s.m_task.m_steps.size() ); ++i )
                if ( s.m_task.m_steps[ i ].m_counted && doko::points( s.m_task.m_steps[ i ].m_cards ) >= 40 )
                    s.m_doppelkopf = true;
    }
    if ( !q.m_explain.empty() )
    {
        std::vector<std::string> args;
        for ( const std::string &a : q.m_explainArgs )
            args.push_back( argText( a ) );
        s.m_explain += ( s.m_explain.empty() ? "" : " " ) + m_ui.text( q.m_explain, args );
        // „Meine Fehler“: the principle behind the better card, as the review named it.
        if ( s.m_task.m_lesson == "mine" && q.m_explainArgs.size() >= 6 && !q.m_explainArgs[ 3 ].empty() )
            s.m_explain += " " + m_ui.text( q.m_explainArgs[ 3 ], { args[ 0 ], args[ 1 ], args[ 4 ], args[ 5 ] } );
    }
    if ( s.m_task.m_type == trainer::TaskTypeE::SUIT_RUN && q.m_kind == trainer::AnswerE::CHOICE )
        s.m_explain += " " + m_ui.text( "ui.run_note" );
    if ( s.m_task.m_lesson.size() == 2 && ( ( s.m_task.m_lesson[ 0 ] == 'B' && s.m_task.m_lesson != "B1" ) ||
                                         s.m_task.m_lesson == "S1" || s.m_task.m_lesson == "S3" ) )
        s.m_explain += " " + m_ui.text( "ui.bots_note" );
    if ( s.m_task.m_lesson == "B3" )
        m_progress.m_calibration.push_back(
            { value, q.m_explainArgs.empty() ? 0 : std::atoi( q.m_explainArgs[ 0 ].c_str() ) } );
    s.m_phase   = PhaseE::FEEDBACK;
    s.m_shownAt = m_now;
}

void App::finishTask()
{
    SessionT &s       = m_session;
    double    seconds = m_now - s.m_taskStart;
    if ( s.m_game && s.m_game->isOver() )
    {
        trainer::tricksAsSteps( s.m_task, *s.m_game );
        m_lastPlayed = *s.m_game;
        s.m_played   = true;
    }
    int right = 0;
    for ( size_t i = 0; i < s.m_answers.size() && i < s.m_task.m_questions.size(); ++i )
        right += trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] ) ? 1 : 0;
    // The counting curve: the Augen counted in the lessons, the probe and the game of the day.
    if ( s.m_task.m_lesson.rfind( "A", 0 ) == 0 || s.m_kind == KindE::PROBE || s.m_kind == KindE::DAILY )
        for ( size_t i = 0; i < s.m_answers.size() && i < s.m_task.m_questions.size(); ++i )
            if ( s.m_task.m_questions[ i ].m_kind == trainer::AnswerE::NUMBER )
            {
                std::array<int, 4> &day = m_progress.m_countDays[ today() ];
                ++day[ 0 ];
                day[ 1 ] += trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] ) ? 1 : 0;
            }
    bool correct = !s.m_task.m_questions.empty() &&
                   right >= s.m_task.m_passShare * static_cast<double>( s.m_task.m_questions.size() ) - 1e-9;

    if ( s.m_kind == KindE::PROBE )
    {
        // The probe counts the last question: the other party's points.
        correct = !s.m_answers.empty() && trainer::isRight( s.m_task.m_questions.back(), s.m_answers.back() );
    }
    else if ( s.m_kind == KindE::REPEAT )
        m_course.review( s.m_task.m_reviewKey, correct, today() );
    else if ( s.m_kind == KindE::DRILL )
    {
    }
    else if ( s.m_kind == KindE::MISTAKES )
    {
        // Right on two different days: the position is done. A wrong answer costs nothing; it comes again.
        if ( trainer::mistakeAnswered( m_progress.m_mistakes, trainer::mistakeId( s.m_task ), correct, today() ) )
            s.m_messages.push_back( m_ui.text( "mine.solved" ) );
    }
    else if ( s.m_kind == KindE::DAILY )
    {
        s.m_dailyAnswers           = s.m_answers;
        m_progress.m_dailyDone     = today();
        m_progress.m_dailyLog.push_back( { today(), right, static_cast<int>( seconds ) } );
        if ( correct )
            award( "tag" );
    }
    else if ( s.m_task.m_type == trainer::TaskTypeE::PLACEMENT )
    {
        const int skipped = m_course.place( s.m_task, s.m_answers, s.m_seconds );
        s.m_messages.push_back( m_ui.text( "msg.placed", { std::to_string( skipped ) } ) );
        // All card values right but too slow: say why nothing was skipped.
        const double each = trainer::placementCardTime( s.m_task, s.m_seconds );
        bool         cards = s.m_answers.size() >= 5;
        for ( int i = 0; cards && i < 5; ++i )
            cards = trainer::isRight( s.m_task.m_questions[ i ], s.m_answers[ i ] );
        if ( skipped == 0 && cards && each > trainer::PlacementSeconds )
        {
            const int tenths = static_cast<int>( each * 10 + 0.5 );
            s.m_messages.push_back( m_ui.text( "msg.placed_slow", { std::to_string( tenths / 10 ) + "," +
                                                                        std::to_string( tenths % 10 ) } ) );
        }
    }
    else
    {
        const trainer::FeedbackT f = m_course.submit( s.m_task, s.m_answers, seconds, today() );
        correct                    = f.m_correct;
        if ( f.m_testStarted )
            s.m_messages.push_back( m_ui.text( "msg.test" ) );
        if ( f.m_passed )
        {
            s.m_messages.push_back( m_ui.text( "msg.passed" ) );
            s.m_passed = true;
            if ( correct )
                award( "karlchen" );
        }
        if ( f.m_failed )
            s.m_messages.push_back( m_ui.text( "msg.failed" ) );
        if ( f.m_harder )
            s.m_messages.push_back( m_ui.text( "msg.harder" ) );
    }
    if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
        m_progress.m_days.push_back( today() );
    ++s.m_done;
    s.m_right += correct ? 1 : 0;
    if ( s.m_done >= s.m_total || s.m_passed )
    {
        if ( s.m_kind == KindE::DRILL )
            trainer::drillDone( m_progress, s.m_drill );
        if ( s.m_kind == KindE::PROBE )
        {
            m_progress.m_probes.push_back( { today(), s.m_right, s.m_done } );
            s.m_messages.push_back( m_ui.text( "probe.result", { std::to_string( s.m_right ), std::to_string( s.m_done ) } ) );
            if ( s.m_right == s.m_done )
                award( "probe" );
        }
        checkBadges( trainer::sessionPoints( s.m_right, s.m_done ) );
        m_screen      = ScreenE::RESULT;
        m_celebrateAt = s.m_passed ? m_now : -1.0;
        m_autoAt = m_now + pause( 0.05, 6.0 );
    }
    else
        startTask();
    save();
}

void App::award( const std::string &key )
{
    if ( std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), key ) != m_progress.m_badges.end() )
        return;
    m_progress.m_badges.push_back( key );
    const std::string name = m_ui.text( "badge." + key );
    m_session.m_messages.push_back( m_ui.text( "msg.badge", { name } ) );
    m_toast      = m_ui.text( "msg.badge", { name } );
    m_toastUntil = m_now + 3.0;
}

void App::checkBadges( int points )
{
    const SessionT &s = m_session;
    if ( points == 240 && s.m_done >= 6 )
        award( "schwarz" );
    if ( s.m_doppelkopf )
        award( "doppelkopf" );
    if ( trainer::streak( m_progress.m_days, today() ) >= 7 )
        award( "serie7" );
    // A kind of mistake made at least three times before, not once in a session of six tasks or more.
    if ( s.m_done >= 6 )
        for ( const auto &[ kind, before ] : s.m_errorsBefore )
            if ( before >= 3 && m_progress.m_errors[ kind ] == before )
            {
                award( "fuchs" );
                break;
            }
    const std::pair<char, const char *> courses[] = { { 'A', "augen" }, { 'K', "karten" }, { 'P', "partner" },
                                                      { 'B', "blatt" },  { 'S', "spiel" } };
    for ( const auto &[ course, badge ] : courses )
    {
        bool all = true;
        for ( const trainer::LessonT &l : trainer::lessons() )
            if ( l.m_course == course && l.m_id != "A0" )
                all = all && m_course.mastered( l.m_id );
        if ( all )
            award( badge );
    }
}

std::string App::sessionTitle() const
{
    const SessionT &s = m_session;
    return s.m_kind == KindE::PROBE      ? m_ui.text( "probe.title" )
           : s.m_kind == KindE::DAILY    ? m_ui.text( "daily.title" )
           : s.m_kind == KindE::REPEAT   ? m_ui.text( "home.repeat.title" )
           : s.m_kind == KindE::MISTAKES ? m_ui.text( "home.mine.title" )
           : s.m_kind == KindE::DRILL    ? m_ui.text( "home.drill", { m_ui.text( "drill." + s.m_drill ) } )
                                         : m_ui.text( "lesson." + s.m_lesson );
}

void App::session()
{
    SessionT &s = m_session;
    // The top bar.
    DrawRectangle( 0, 0, static_cast<int>( CanvasW ), 96, ColorBrightness( m_ui.felt(), -0.25f ) );
    if ( m_ui.button( { 16.0f, 16.0f, 64.0f, 64.0f }, "<", 40.0f ) )
    {
        m_screen = ScreenE::HOME;
        return;
    }
    const std::string title = sessionTitle();
    m_ui.draw( title, 100.0f, 14.0f, 36.0f, colours::Light );
    m_ui.draw( m_ui.text( "ui.task", { std::to_string( s.m_done + 1 ), std::to_string( s.m_total ) } ), 100.0f, 56.0f,
               26.0f, colours::Soft );
    if ( s.m_task.m_test )
        m_ui.draw( m_ui.text( "status.testing" ), CanvasW - 24.0f, 30.0f, 30.0f, colours::Gold, AlignE::RIGHT );

    // „Meine Fehler“ for pictures: --screen minehand, mineask and minedone hold the autoplay at the hand, at the
    // question and at the explanation; --screen holdask holds any session at its question (the gamepad's pictures).
    const std::string &hold = m_options.m_screen;
    const bool held = ( s.m_kind == KindE::MISTAKES && ( ( hold == "minehand" && s.m_phase == PhaseE::SHOW ) ||
                                                         ( hold == "mineask" && s.m_phase == PhaseE::ASK ) ||
                                                         ( hold == "minedone" && s.m_phase == PhaseE::FEEDBACK ) ) ) ||
                      ( hold == "holdask" && s.m_phase == PhaseE::ASK );
    const bool autoNow = m_options.m_autoplay && m_now > m_autoAt && !held;
    if ( s.m_phase == PhaseE::INTRO )
    {
        std::vector<std::string> args;
        if ( s.m_lesson == "T4" )
        {
            const int mean = doko::DeckPoints / s.m_task.m_rules.trickCount();
            args           = { std::to_string( mean ), std::to_string( mean + 5 ), "5" };
        }
        // Spielführung: the principle of the stage the session starts at.
        const std::string key = s.m_lesson.rfind( "S", 0 ) == 0
                                    ? "intro." + s.m_lesson + "." + std::to_string( s.m_task.m_rung )
                                    : "tech." + s.m_lesson + ".intro";
        m_ui.drawWrapped( m_ui.text( key, args ), 50.0f, 160.0f, CanvasW - 100.0f, 34.0f, colours::Light );
        if ( m_ui.button( { 160.0f, 1100.0f, 400.0f, 100.0f }, m_ui.text( "ui.start" ), 42.0f ) || autoNow )
        {
            m_autoAt    = m_now + 0.05;
            s.m_phase   = s.m_task.m_play ? PhaseE::PLAY : PhaseE::SHOW;
            s.m_shownAt = m_now;
            if ( !s.m_task.m_play && !turnableStep() &&
                 s.m_task.m_steps[ s.m_step ].m_kind != trainer::StepKindE::HAND )
                advance();
        }
        return;
    }
    if ( s.m_phase == PhaseE::RECOUNT )
    {
        drawRecount();
        return;
    }
    if ( s.m_phase == PhaseE::PLAY || ( s.m_game && s.m_phase != PhaseE::SHOW ) )
    {
        playFrame();
        return;
    }

    const int tapped = drawTable();
    drawWidget();
    if ( s.m_task.m_type == trainer::TaskTypeE::CARD_PLAY && s.m_step < static_cast<int>( s.m_task.m_steps.size() ) )
        drawPlayView( s.m_task.m_steps[ s.m_step ] );
    if ( s.m_phase == PhaseE::SHOW )
    {
        const trainer::StepT &step = s.m_task.m_steps[ s.m_step ];
        const bool            turn = turnableStep();
        const bool timed = turn && s.m_task.m_tempoMs > 0 && ( m_now - s.m_shownAt ) * 1000.0 >= s.m_task.m_tempoMs;
        if ( turn && ( tapped == doko::PlayerCount || timed || autoNow ) )
        {
            m_ui.soundCard();
            if ( step.m_counted || s.m_task.m_type == trainer::TaskTypeE::RUNNING_SUM )
                ++s.m_pile;
            if ( step.m_reveal )
                s.m_revealed = true;
            widgetTrick( step );
            m_autoAt = m_now + pause( 0.03, 4.0 );
            advance();
            return;
        }
        if ( !turn )
        {
            // The own hand or a situation without a question: look, then go on.
            if ( m_ui.button( { 160.0f, 1110.0f, 400.0f, 96.0f }, m_ui.text( "ui.continue" ), 42.0f ) || autoNow )
            {
                m_autoAt = m_now + pause( 0.03, 1.5 );
                advance();
            }
        }
        return;
    }
    if ( s.m_phase == PhaseE::ASK )
    {
        if ( autoNow )
        {
            m_autoAt = m_now + pause( 0.03, 1.5 );
            answer( s.m_question < static_cast<int>( s.m_autoAnswers.size() ) ? s.m_autoAnswers[ s.m_question ]
                                                                               : s.m_task.m_questions[ s.m_question ].m_answer );
            return;
        }
        drawInput();
        return;
    }

    // Feedback.
    const trainer::QuestionT &q = s.m_task.m_questions[ s.m_question ];
    auto                      next = [&]()
    {
        m_autoAt = m_now + pause( 0.03, 1.6 );
        ++s.m_question;
        advance();
    };
    const bool explained = !s.m_explain.empty();
    {
        // A calm ground under the verdict and the reason, tinted green or amber.
        const bool      more = s.m_lastRight && q.m_grade != trainer::GradeE::EXACT; // a second line: the answer
        const float     low  = explained ? 850.0f + m_ui.measureWrapped( s.m_explain, CanvasW - 80.0f, 30.0f ) + 16.0f
                                         : ( s.m_lastRight ? 800.0f : 790.0f ) + ( more ? 50.0f : 0.0f );
        const Rectangle band = { 24.0f, 712.0f, CanvasW - 48.0f, std::min( low, 1110.0f ) - 712.0f };
        const float     r    = std::clamp( 36.0f / std::min( band.width, band.height ), 0.0f, 1.0f );
        DrawRectangleRounded( band, r, 10, colours::Panel );
        DrawRectangleRoundedLinesEx( band, r, 10, 2.0f, Fade( s.m_lastRight ? colours::Good : colours::Amber, 0.35f ) );
    }
    if ( s.m_lastRight )
    {
        m_ui.draw( m_ui.text( q.m_grade == trainer::GradeE::EXACT ? "ui.right" : "ui.near" ), CanvasW * 0.5f, 730.0f,
                   56.0f, colours::Good, AlignE::CENTRE );
        if ( q.m_grade != trainer::GradeE::EXACT && q.m_kind == trainer::AnswerE::NUMBER )
            m_ui.draw( m_ui.text( "ui.answer", { answerText( q, q.m_answer ) } ), CanvasW * 0.5f, 800.0f, 34.0f,
                       colours::Light, AlignE::CENTRE );
    }
    else
        m_ui.draw( m_ui.text( "ui.answer", { answerText( q, q.m_answer ) } ), CanvasW * 0.5f, 730.0f, 44.0f, colours::Amber,
                   AlignE::CENTRE );
    if ( explained )
        m_ui.drawWrapped( s.m_explain, CanvasW * 0.5f, 850.0f, CanvasW - 80.0f, 30.0f, colours::Light, AlignE::CENTRE );
    // The probe on 240 (stage 9, Kassensturz): both counts side by side.
    if ( q.m_prompt == "q.watch" && s.m_question > 0 && s.m_task.m_questions[ s.m_question - 1 ].m_prompt == "q.watch" &&
         s.m_task.m_aids > 0 && s.m_answers.size() >= 2 )
    {
        const int a = s.m_answers[ s.m_answers.size() - 2 ], b = s.m_answers.back();
        m_ui.draw( m_ui.text( "ui.probe.sum", { std::to_string( a ), std::to_string( b ), std::to_string( a + b ) } ),
                   CanvasW * 0.5f, 960.0f, 40.0f, a + b == doko::DeckPoints ? colours::Good : colours::Amber, AlignE::CENTRE );
    }
    if ( s.m_task.m_type == trainer::TaskTypeE::HAND_JUDGE && !s.m_task.m_histogram.empty() )
    {
        // The rollout's outcomes as bars, growing.
        int most = 1;
        for ( const int n : s.m_task.m_histogram )
            most = std::max( most, n );
        const float grow = static_cast<float>( std::min( 1.0, ( m_now - s.m_shownAt ) / 1.2 ) );
        m_ui.draw( m_ui.text( "ui.histogram" ), 40.0f, 960.0f, 24.0f, colours::Soft );
        const float w = ( CanvasW - 80.0f ) / s.m_task.m_histogram.size();
        for ( size_t i = 0; i < s.m_task.m_histogram.size(); ++i )
        {
            const float h = 90.0f * grow * s.m_task.m_histogram[ i ] / most;
            DrawRectangleRec( { 40.0f + i * w + 2, 1090.0f - h, w - 4, h }, colours::Gold );
            m_ui.draw( std::to_string( i ), 40.0f + i * w + w * 0.5f, 1094.0f, 20.0f, colours::Soft, AlignE::CENTRE );
        }
    }
    const bool canRecount = !s.m_lastRight && countQuestion( q ) && !s.m_task.m_steps.empty() && !s.m_task.m_play;
    if ( canRecount && m_ui.button( { 60.0f, 1130.0f, 280.0f, 90.0f }, m_ui.text( "ui.recount" ), 36.0f ) )
    {
        s.m_phase = PhaseE::RECOUNT;
        return;
    }
    if ( s.m_lastRight && !explained && m_now - s.m_shownAt > ( fast() ? 0.03 : RightPause ) )
    {
        next();
        return;
    }
    if ( m_ui.button( { canRecount ? 380.0f : 160.0f, 1130.0f, canRecount ? 280.0f : 400.0f, 90.0f }, m_ui.text( "ui.continue" ),
                      40.0f ) ||
         autoNow )
        next();
}

void App::result()
{
    const SessionT &s      = m_session;
    const int       points = trainer::sessionPoints( s.m_right, s.m_done );
    const int       level  = trainer::winLevel( points );
    const std::string title = sessionTitle();
    m_ui.draw( title, CanvasW * 0.5f, 70.0f, 46.0f, colours::Soft, AlignE::CENTRE );
    float y = 180.0f;
    if ( s.m_kind == KindE::DAILY && s.m_dailyAnswers.size() >= 2 )
    {
        char date[ 32 ];
        const std::time_t now = std::time( nullptr );
        std::strftime( date, sizeof( date ), "%d.%m.%Y", std::localtime( &now ) );
        const auto &qs  = s.m_task.m_questions;
        auto        tag = [&]( int i ) { return std::to_string( s.m_dailyAnswers[ i ] ) + ( trainer::isRight( qs[ i ], s.m_dailyAnswers[ i ] ) ? " (richtig)" : " (daneben)" ); };
        const std::string share = m_ui.text( "daily.share", { date, tag( 0 ), tag( 1 ) } );
        y += m_ui.drawWrapped( share, CanvasW * 0.5f, y, CanvasW - 80.0f, 34.0f, colours::Light, AlignE::CENTRE ) + 20.0f;
        if ( m_ui.button( { 160.0f, y, 400.0f, 80.0f }, m_ui.text( "ui.ok" ), 34.0f ) )
        {
#if !defined( __ANDROID__ )
            SetClipboardText( share.c_str() );
#endif
            m_toast      = m_ui.text( "ui.share" ) + " " + share;
            m_toastUntil = m_now + 3.0;
        }
        y += 120.0f;
    }
    else if ( s.m_lesson != "A0" && s.m_kind != KindE::PROBE )
    {
        m_ui.panel( { 40.0f, y - 22.0f, CanvasW - 80.0f, 184.0f } );
        if ( m_celebrateAt >= 0.0 )
        {
            // The passed stage: the panel glows gold a moment.
            const float glow = static_cast<float>( std::max( 0.0, 1.0 - ( m_now - m_celebrateAt ) / 1.5 ) );
            DrawRectangleRoundedLinesEx( { 40.0f, y - 22.0f, CanvasW - 80.0f, 184.0f }, 0.2f, 10, 3.0f,
                                         Fade( colours::Gold, 0.8f * glow ) );
        }
        m_ui.draw( m_ui.text( "result.points", { std::to_string( points ) } ), CanvasW * 0.5f, y, 54.0f, colours::Light,
                   AlignE::CENTRE );
        m_ui.draw( m_ui.text( "win." + std::to_string( level ) ), CanvasW * 0.5f, y + 80.0f, 60.0f,
                   level > 0 ? colours::Gold : colours::Amber, AlignE::CENTRE );
        y += 180.0f;
        y += m_ui.drawWrapped( m_ui.text( "say." + std::to_string( place() ) + "." + std::to_string( level ) ),
                               CanvasW * 0.5f, y, CanvasW - 80.0f, 30.0f, colours::Soft, AlignE::CENTRE ) +
             12.0f;
        // Now and then one of the table's habits (PLAN 5, the story).
        const int habit = static_cast<int>( ( s.m_done * 7 + s.m_right * 3 + place() ) % 6 );
        if ( habit < 3 )
            y += m_ui.drawWrapped( m_ui.text( "quirk." + std::to_string( place() ) + "." + std::to_string( habit ) ),
                                   CanvasW * 0.5f, y, CanvasW - 80.0f, 26.0f, Fade( colours::Soft, 0.8f ), AlignE::CENTRE );
        y += 24.0f;
        if ( s.m_bets > 0 )
        {
            m_ui.draw( m_ui.text( "ui.score", { std::to_string( static_cast<int>( 100.0 * s.m_betScore / s.m_bets ) ) } ),
                       CanvasW * 0.5f, y, 34.0f, colours::Light, AlignE::CENTRE );
            y += 60.0f;
        }
    }
    for ( const std::string &m : s.m_messages )
        y += m_ui.drawWrapped( m, CanvasW * 0.5f, y, CanvasW - 80.0f, 34.0f, colours::Light, AlignE::CENTRE ) + 14.0f;

    if ( s.m_played && m_lastPlayed &&
         m_ui.button( { 60.0f, 890.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "review.open" ), 36.0f ) )
    {
        openReview( *m_lastPlayed, ScreenE::RESULT );
        return;
    }
    const bool more = s.m_kind == KindE::LESSON && s.m_lesson != "A0" && !m_course.mastered( s.m_lesson );
    if ( more && m_ui.button( { 60.0f, 1010.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "ui.continue" ), 40.0f ) )
        startSession( s.m_lesson );
    if ( m_ui.button( { 60.0f, 1130.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "ui.back" ), 40.0f ) ||
         ( m_options.m_autoplay && m_now > m_autoAt ) )
    {
        m_screen = ScreenE::HOME;
        m_autoAt = m_now + pause( 0.05, 3.0 );
    }
}

} // namespace app
