/** @file Screens.cpp
 *  @brief The screens around the lessons: the first start, the settings, the notebook (Kladde), the evening log.
 *  @author DokoCount
 */
#include "app/App.h"

#include <algorithm>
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

/** @brief A day number as a date.
 *  @param[in] day days since 1970
 *  @return "21.11."
 */
std::string dateOf( int day )
{
    const std::time_t when = static_cast<std::time_t>( day ) * 86400 + 43200;
    char              text[ 16 ];
    std::strftime( text, sizeof( text ), "%d.%m.", std::gmtime( &when ) );
    return text;
}

/** @brief Where the progress is exported to and imported from: the documents folder on Windows, the app's
 *         folder on the shared storage on Android (Android/data/app.dokocount.trainer/files).
 *  @return the path
 */
std::string exportPath()
{
    return App::exportFolder() + "/DokoCount-Fortschritt.json";
}

/** All badges in the order of the notebook. */
const char *const Badges[] = { "fuchs", "doppelkopf", "karlchen", "schwarz", "serie7", "augen",
                               "karten", "partner", "blatt",     "probe",   "tag" };

} // namespace

std::string App::exportFolder()
{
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

void App::intro()
{
    const int page = std::clamp( m_introPage, 0, 2 );
    m_ui.draw( m_ui.text( "intro." + std::to_string( page + 1 ) + ".title" ), CanvasW * 0.5f, 120.0f, 56.0f, colours::Gold,
               AlignE::CENTRE );
    float y = 240.0f;
    y += m_ui.drawWrapped( m_ui.text( "intro." + std::to_string( page + 1 ) + ".text" ), CanvasW * 0.5f, y, CanvasW - 100.0f,
                           36.0f, colours::Light, AlignE::CENTRE );
    if ( page == 0 )
    {
        y += 40.0f;
        m_ui.drawWrapped( m_ui.text( "intro.basics" ), CanvasW * 0.5f, y, CanvasW - 100.0f, 30.0f, colours::Soft,
                          AlignE::CENTRE );
        // A taste of the cards.
        const char *show[] = { "CQ", "HT", "DA", "CJ" };
        for ( int i = 0; i < 4; ++i )
            m_ui.drawCard( *doko::parseCard( show[ i ] ), { 60.0f + i * 156.0f, 760.0f, 140.0f, 140.0f * CardRatio } );
    }
    if ( page < 2 )
    {
        if ( m_ui.button( { 160.0f, 1130.0f, 400.0f, 96.0f }, m_ui.text( "ui.continue" ), 40.0f ) )
            ++m_introPage;
        return;
    }
    if ( m_ui.button( { 60.0f, 1000.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "intro.placement" ), 38.0f, true,
                      colours::Gold ) )
        startSession( "A0" );
    if ( m_ui.button( { 60.0f, 1120.0f, CanvasW - 120.0f, 96.0f }, m_ui.text( "intro.start" ), 38.0f ) )
        startSession( "A1" );
}

void App::settings()
{
    m_ui.draw( m_ui.text( "ui.settings" ), CanvasW * 0.5f, 40.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    doko::RulesT &rules = m_progress.m_rules;
    auto          get   = [this]( const char *key, int fallback )
    {
        const auto it = m_progress.m_choices.find( key );
        return it == m_progress.m_choices.end() ? fallback : std::atoi( it->second.c_str() );
    };
    auto set = [this]( const char *key, int value ) { m_progress.m_choices[ key ] = std::to_string( value ); };
    int  mastered = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;

    float       y   = 130.0f;
    const float h   = 66.0f;
    const float gap = 10.0f;
    auto        row = [&]( const std::string &label ) { const bool hit = m_ui.button( { 40.0f, y, CanvasW - 80.0f, h }, label, 28.0f ); y += h + gap; return hit; };
    bool changed = false;
    if ( row( m_ui.text( rules.m_nines ? "set.nines.on" : "set.nines.off" ) ) )
    {
        rules.m_nines = !rules.m_nines;
        changed       = true;
    }
    if ( row( m_ui.text( rules.m_secondTenBeatsFirst ? "set.ten.on" : "set.ten.off" ) ) )
    {
        rules.m_secondTenBeatsFirst = !rules.m_secondTenBeatsFirst;
        changed                     = true;
    }
    if ( row( m_ui.text( rules.m_specialPoints ? "set.special.on" : "set.special.off" ) ) )
    {
        rules.m_specialPoints = !rules.m_specialPoints;
        changed               = true;
    }
    const int swines = !rules.m_swines ? 0 : rules.m_swinesCovert ? 2 : 1; // the default is 2
    if ( row( m_ui.text( "set.swines." + std::to_string( swines ) ) ) )
    {
        const int next        = ( swines + 1 ) % 3;
        rules.m_swines        = next > 0;
        rules.m_swinesCovert  = next == 2;
        changed               = true;
    }
    if ( row( m_ui.text( "set.volume." + std::to_string( m_ui.volume() ) ) ) )
    {
        m_ui.setVolume( ( m_ui.volume() + 1 ) % Ui::VolumeLevels );
        set( "volume", m_ui.volume() );
        m_ui.soundRight(); // to hear the new loudness
        changed = true;
    }
    const int text = get( "text", 100 );
    if ( row( m_ui.text( "set.text", { std::to_string( text ) } ) ) )
    {
        set( "text", text >= 140 ? 100 : text + 20 );
        changed = true;
    }
    const int index = get( "index", 0 );
    if ( row( m_ui.text( index ? "set.index.on" : "set.index.off" ) ) )
    {
        set( "index", index ? 0 : 1 );
        changed = true;
    }
    // Unlocks (PLAN 5): table colours with 5 and 15 lessons mastered, the red back with 10.
    const int felts = mastered >= 15 ? 3 : mastered >= 5 ? 2 : 1;
    const int felt  = get( "felt", 0 );
    if ( row( m_ui.text( "set.felt", { m_ui.text( "felt." + std::to_string( felt ) ) } ) ) )
    {
        set( "felt", ( felt + 1 ) % felts );
        changed = true;
    }
    const int backs = mastered >= 10 ? 2 : 1;
    const int back  = get( "back", 0 );
    if ( row( m_ui.text( "set.back", { m_ui.text( "back." + std::to_string( back ) ) } ) ) )
    {
        set( "back", ( back + 1 ) % backs );
        changed = true;
    }
    if ( changed )
    {
        m_ui.setLook( get( "felt", 0 ), get( "back", 0 ), get( "text", 100 ) / 100.0f, get( "index", 0 ) != 0 );
        save();
    }
    y += m_ui.drawWrapped( m_ui.text( "set.note" ), 50.0f, y, CanvasW - 100.0f, 26.0f, colours::Soft ) + 10.0f;
    if ( felts < 3 || backs < 2 )
        m_ui.drawWrapped( m_ui.text( "felt.locked" ), 50.0f, y, CanvasW - 100.0f, 26.0f, colours::Soft );
    m_ui.drawCard( *doko::parseCard( "CQ" ), { 560.0f, 920.0f, 60.0f, 60.0f * CardRatio } );
    m_ui.drawBack( { 630.0f, 920.0f, 60.0f, 60.0f * CardRatio } );
    // Taking the progress to another device.
    if ( m_ui.button( { 40.0f, 1050.0f, 310.0f, 80.0f }, m_ui.text( "set.export" ), 28.0f ) )
    {
        std::ofstream out( exportPath(), std::ios::binary | std::ios::trunc );
        out << trainer::saveProgress( m_progress );
        m_toast      = m_ui.text( "set.exported", { exportPath() } );
        m_toastUntil = m_now + 4.0;
    }
    if ( m_ui.button( { 370.0f, 1050.0f, 310.0f, 80.0f }, m_ui.text( "set.import" ), 28.0f ) )
    {
        std::ifstream      in( exportPath(), std::ios::binary );
        std::stringstream  content;
        content << in.rdbuf();
        trainer::ProgressT loaded;
        if ( in && trainer::loadProgress( content.str(), loaded ) )
        {
            m_progress = loaded;
            save();
            m_toast = m_ui.text( "set.imported" );
        }
        else
            m_toast = m_ui.text( "set.import_failed", { exportPath() } );
        m_toastUntil = m_now + 4.0;
    }
    if ( m_ui.button( { 40.0f, 1150.0f, 440.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

void App::kladde()
{
    m_ui.draw( m_ui.text( "kladde.title" ), CanvasW * 0.5f, 30.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    float y = 110.0f;
    m_ui.draw( m_ui.text( "kladde.lessons" ), 40.0f, y, 30.0f, colours::Light );
    y += 44.0f;
    // Two columns of the lessons played.
    int n = 0;
    for ( const trainer::LessonT &l : trainer::lessons() )
    {
        const trainer::LessonStateT s = m_course.state( l.m_id );
        if ( s.m_tasks == 0 )
            continue;
        const float x  = 40.0f + ( n % 2 ) * 330.0f;
        const float yy = y + ( n / 2 ) * 34.0f;
        m_ui.draw( l.m_id + "  " + std::to_string( 100 * s.m_right / s.m_tasks ) + " %" + ( s.m_mastered ? "  *" : "" ), x,
                   yy, 26.0f, colours::Soft );
        ++n;
    }
    if ( n == 0 )
        m_ui.draw( m_ui.text( "kladde.none" ), 40.0f, y, 26.0f, colours::Soft );
    y += std::max( 1, ( n + 1 ) / 2 ) * 34.0f + 24.0f;

    // The most common mistake.
    std::string top  = m_ui.text( "kladde.none" );
    int         most = 0;
    for ( const auto &[ kind, count ] : m_progress.m_errors )
        if ( count > most && kind != "none" )
        {
            most = count;
            top  = m_ui.text( "err." + kind );
        }
    y += m_ui.drawWrapped( m_ui.text( "kladde.errors", { top } ), 40.0f, y, CanvasW - 80.0f, 28.0f, colours::Light ) + 16.0f;

    // The probes, the real table.
    std::string probes;
    for ( size_t i = m_progress.m_probes.size() > 5 ? m_progress.m_probes.size() - 5 : 0; i < m_progress.m_probes.size(); ++i )
        probes += ( probes.empty() ? "" : ", " ) + dateOf( m_progress.m_probes[ i ].m_day ) + " " +
                  std::to_string( m_progress.m_probes[ i ].m_right ) + "/" + std::to_string( m_progress.m_probes[ i ].m_total );
    y += m_ui.drawWrapped( m_ui.text( "kladde.probe", { probes.empty() ? m_ui.text( "kladde.none" ) : probes } ), 40.0f, y,
                           CanvasW - 80.0f, 28.0f, colours::Light ) +
         16.0f;
    int exact = 0;
    for ( const trainer::LogEntryT &e : m_progress.m_log )
        exact += e.m_own == e.m_actual ? 1 : 0;
    int appRight = 0, appTasks = 0;
    for ( const auto &[ id, s ] : m_progress.m_lessons )
    {
        appRight += s.m_right;
        appTasks += s.m_tasks;
    }
    y += m_ui.drawWrapped( m_ui.text( "kladde.log", { std::to_string( exact ), std::to_string( m_progress.m_log.size() ),
                                                      std::to_string( appTasks ? 100 * appRight / appTasks : 0 ) } ),
                           40.0f, y, CanvasW - 80.0f, 28.0f, colours::Light ) +
         16.0f;

    // The calibration of B3: per chance chosen, how often the bots' rollouts won.
    if ( !m_progress.m_calibration.empty() )
    {
        m_ui.draw( m_ui.text( "kladde.calibration" ), 40.0f, y, 26.0f, colours::Light );
        y += 36.0f;
        for ( int level = 0; level < 5; ++level )
        {
            int count = 0, sum = 0;
            for ( const auto &c : m_progress.m_calibration )
                if ( c[ 0 ] == level )
                {
                    ++count;
                    sum += c[ 1 ];
                }
            m_ui.draw( m_ui.text( "chance." + std::to_string( level ) ) + ": " +
                           ( count ? std::to_string( sum / count ) + " % (" + std::to_string( count ) + ")" : "–" ),
                       60.0f + ( level % 2 ) * 320.0f, y + ( level / 2 ) * 32.0f, 24.0f, colours::Soft );
        }
        y += 3 * 32.0f + 10.0f;
    }

    // The games of the day: right counts as bars, seconds as dots.
    if ( !m_progress.m_dailyLog.empty() )
    {
        m_ui.draw( m_ui.text( "kladde.daily" ), 40.0f, y, 22.0f, colours::Light );
        y += 30.0f;
        const auto  &log   = m_progress.m_dailyLog;
        const size_t first = log.size() > 20 ? log.size() - 20 : 0;
        int          slow  = 1;
        for ( size_t i = first; i < log.size(); ++i )
            slow = std::max( slow, log[ i ][ 2 ] );
        for ( size_t i = first; i < log.size(); ++i )
        {
            const float x = 40.0f + ( i - first ) * 30.0f;
            const float h = 50.0f * log[ i ][ 1 ] / 2.0f;
            DrawRectangleRec( { x, y + 50.0f - h, 20.0f, h }, colours::Gold );
            DrawCircleV( { x + 10.0f, y + 50.0f - 50.0f * log[ i ][ 2 ] / slow }, 4.0f, colours::Light );
        }
        y += 64.0f;
    }

    // The badges.
    const int all = static_cast<int>( sizeof( Badges ) / sizeof( Badges[ 0 ] ) );
    m_ui.draw( m_ui.text( "kladde.badges", { std::to_string( m_progress.m_badges.size() ), std::to_string( all ) } ), 40.0f,
               y, 28.0f, colours::Light );
    y += 40.0f;
    for ( int i = 0; i < all; ++i )
    {
        const bool has = std::find( m_progress.m_badges.begin(), m_progress.m_badges.end(), Badges[ i ] ) !=
                         m_progress.m_badges.end();
        const float x  = 40.0f + ( i % 2 ) * 330.0f;
        const float yy = y + ( i / 2 ) * 30.0f;
        if ( yy > 1110.0f )
            break;
        m_ui.draw( std::string( has ? "* " : "  " ) + m_ui.text( std::string( "badge." ) + Badges[ i ] ), x, yy, 24.0f,
                   has ? colours::Gold : Fade( colours::Soft, 0.6f ) );
    }
    if ( m_ui.button( { 40.0f, 1150.0f, 310.0f, 90.0f }, m_ui.text( "stats.open" ), 32.0f ) )
    {
        m_statsBack = ScreenE::KLADDE;
        m_screen    = ScreenE::STATS;
    }
    if ( m_ui.button( { 370.0f, 1150.0f, 310.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

void App::statsScreen()
{
    m_ui.draw( m_ui.text( "stats.title" ), CanvasW * 0.5f, 24.0f, 52.0f, colours::Gold, AlignE::CENTRE );
    float y = 96.0f;
    // The rating and the tournaments.
    std::string head = m_ui.text( "stats.rating", { std::to_string( static_cast<int>( m_progress.m_rating + 0.5 ) ) } );
    if ( !m_progress.m_tournaments.empty() )
    {
        int best = 4;
        for ( const trainer::TournamentT &t : m_progress.m_tournaments )
            best = std::min( best, t.m_place );
        const trainer::TournamentT &last = m_progress.m_tournaments.back();
        head += " · " + m_ui.text( "stats.tournaments", { std::to_string( m_progress.m_tournaments.size() ),
                                                          std::to_string( best ), std::to_string( last.m_place ),
                                                          std::to_string( last.m_total ) } );
    }
    y += m_ui.drawWrapped( head, 40.0f, y, CanvasW - 80.0f, 24.0f, colours::Light ) + 14.0f;

    // The counting curve: the share right per week, the last ten weeks; gold the lessons, light the free games.
    m_ui.draw( m_ui.text( "stats.curve" ), 40.0f, y, 22.0f, colours::Light );
    y += 30.0f;
    const int                          week = today() / 7;
    std::array<std::array<int, 4>, 10> weeks{};
    for ( const auto &[ day, c ] : m_progress.m_countDays )
    {
        const int ago = week - day / 7;
        if ( ago >= 0 && ago < 10 )
            for ( int i = 0; i < 4; ++i )
                weeks[ 9 - ago ][ i ] += c[ i ];
    }
    const float h = 90.0f;
    DrawLineEx( { 40.0f, y + h }, { CanvasW - 40.0f, y + h }, 2.0f, Fade( colours::Soft, 0.6f ) );
    for ( int w = 0; w < 10; ++w )
    {
        const float x = 50.0f + w * 63.0f;
        for ( int k = 0; k < 2; ++k )
        {
            const int asked = weeks[ w ][ 2 * k ];
            if ( asked == 0 )
                continue;
            const float share = static_cast<float>( weeks[ w ][ 2 * k + 1 ] ) / asked;
            DrawRectangleRec( { x + k * 26.0f, y + h * ( 1.0f - share ), 22.0f, h * share },
                              k == 0 ? colours::Gold : colours::Light );
        }
    }
    m_ui.draw( m_ui.text( "stats.curve_note" ), 40.0f, y + h + 6.0f, 20.0f, colours::Soft );
    y += h + 44.0f;

    // The error profile: the reasons of the costly cards in the reviewed games, the most costly first.
    const size_t pending = m_progress.m_profilePending.size();
    m_ui.draw( m_ui.text( "stats.profile", { std::to_string( m_progress.m_profileGames ) } ), 40.0f, y, 24.0f,
               colours::Light );
    y += 34.0f;
    if ( pending > 0 )
        y += m_ui.drawWrapped( m_ui.text( "stats.profile_wait", { std::to_string( pending ) } ), 40.0f, y, CanvasW - 80.0f,
                               22.0f, colours::Gold ) +
             8.0f;
    const auto ranking = trainer::profileRanking( m_progress );
    if ( ranking.empty() && pending == 0 )
        y += m_ui.drawWrapped( m_ui.text( "stats.profile_none" ), 40.0f, y, CanvasW - 80.0f, 22.0f, colours::Soft ) + 8.0f;
    for ( size_t i = 0; i < ranking.size() && i < 3; ++i )
    {
        const auto &[ key, e ] = ranking[ i ];
        const std::string reason = key == "other" ? "review.other" : key;
        const int         tenths = static_cast<int>( e.m_loss * 10 + 0.5 );
        y += m_ui.drawWrapped( m_ui.text( "stats.profile_line", { m_ui.text( reason ), std::to_string( e.m_count ),
                                                                  std::to_string( tenths / 10 ) + "," +
                                                                      std::to_string( tenths % 10 ) } ),
                               40.0f, y, CanvasW - 80.0f, 22.0f, colours::Light );
        y += m_ui.drawWrapped( m_ui.text( reason + ".advice" ), 60.0f, y + 2.0f, CanvasW - 100.0f, 20.0f, colours::Soft ) +
             10.0f;
    }
    y += 12.0f;

    // The games, by the rules and the opponents.
    y += m_ui.drawWrapped( m_ui.text( "stats.intro" ), 40.0f, y, CanvasW - 80.0f, 22.0f, colours::Soft ) + 12.0f;
    std::vector<std::pair<std::string, trainer::GameStatsT>> rows( m_progress.m_gameStats.begin(),
                                                                   m_progress.m_gameStats.end() );
    std::sort( rows.begin(), rows.end(),
               []( const auto &a, const auto &b ) { return a.second.m_games > b.second.m_games; } );
    const std::string now = trainer::rulesKey( m_progress.m_rules, m_free.m_round.m_level );
    if ( rows.empty() )
        m_ui.draw( m_ui.text( "kladde.none" ), 40.0f, y, 26.0f, colours::Soft );
    auto percent = []( int part, int all ) { return std::to_string( all > 0 ? ( 100 * part + all / 2 ) / all : 0 ); };
    for ( const auto &[ key, g ] : rows )
    {
        if ( y > 1010.0f || key.size() < 13 || key[ 12 ] != 'L' )
            break;
        // The key is "n0 d1 s2 p1 L3" (trainer::rulesKey).
        doko::RulesT rules;
        rules.m_nines               = key[ 1 ] == '1';
        rules.m_secondTenBeatsFirst = key[ 4 ] == '1';
        rules.m_swines              = key[ 7 ] != '0';
        rules.m_swinesCovert        = key[ 7 ] == '2';
        rules.m_specialPoints       = key[ 10 ] == '1';
        const std::string level     = key.substr( 13 );
        y += m_ui.drawWrapped( rulesLine( rules ) + " · " + m_ui.text( "level." + level ), 40.0f, y, CanvasW - 80.0f, 22.0f,
                               key == now ? colours::Gold : colours::Light );
        const int    n     = std::max( 1, g.m_games );
        const double score = static_cast<double>( g.m_score ) / n;
        char         perGame[ 16 ];
        std::snprintf( perGame, sizeof( perGame ), "%+.2f", score );
        std::replace( perGame, perGame + sizeof( perGame ), '.', ',' );
        std::string text = m_ui.text( "stats.line", { std::to_string( g.m_games ), percent( g.m_won, g.m_games ), perGame,
                                                      std::to_string( ( g.m_augen + n / 2 ) / n ), percent( g.m_re, g.m_games ),
                                                      std::to_string( g.m_soloWon ), std::to_string( g.m_solos ),
                                                      percent( g.m_calls, g.m_games ) } );
        if ( g.m_asked > 0 )
            text += " · " + m_ui.text( "stats.asked", { std::to_string( g.m_askedRight ), std::to_string( g.m_asked ) } );
        if ( g.m_tips + g.m_undos > 0 )
            text += " · " + m_ui.text( "stats.helps", { std::to_string( g.m_tips ), std::to_string( g.m_undos ) } );
        y += 4.0f + m_ui.drawWrapped( text, 60.0f, y + 4.0f, CanvasW - 100.0f, 20.0f, colours::Soft );
        y += 14.0f;
    }
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = m_statsBack;
    // One waiting game is reviewed a frame, after a frame with the waiting line has been shown.
    static int waited = 0;
    if ( m_screen == ScreenE::STATS && pending > 0 && ++waited >= 2 )
    {
        waited = 0;
        reviewQueued();
    }
}

void App::logScreen()
{
    m_ui.draw( m_ui.text( "log.title" ), CanvasW * 0.5f, 30.0f, 56.0f, colours::Gold, AlignE::CENTRE );
    float y = 110.0f;
    y += m_ui.drawWrapped( m_ui.text( "log.about" ), CanvasW * 0.5f, y, CanvasW - 80.0f, 26.0f, colours::Soft,
                           AlignE::CENTRE ) +
         12.0f;

    // The last entries.
    const auto &log = m_progress.m_log;
    if ( log.empty() )
        m_ui.draw( m_ui.text( "log.empty" ), CanvasW * 0.5f, y, 26.0f, colours::Soft, AlignE::CENTRE );
    for ( size_t i = log.size() > 6 ? log.size() - 6 : 0; i < log.size(); ++i )
    {
        const trainer::LogEntryT &e = log[ i ];
        m_ui.draw( m_ui.text( "log.entry", { dateOf( e.m_day ), std::to_string( e.m_own ), std::to_string( e.m_actual ) } ),
                   60.0f, y, 26.0f, e.m_own == e.m_actual ? colours::Good : colours::Light );
        y += 32.0f;
    }

    // The two fields and the pad.
    const float fy = 420.0f;
    for ( int f = 0; f < 2; ++f )
    {
        const bool      on  = m_logActualField == ( f == 1 );
        const Rectangle box = { 40.0f + f * 330.0f, fy + 34.0f, 310.0f, 80.0f };
        m_ui.draw( m_ui.text( f == 0 ? "log.own" : "log.actual" ), box.x + 4, fy, 26.0f, colours::Soft );
        DrawRectangleRounded( box, 0.2f, 8, on ? colours::Gold : colours::Paper );
        const std::string &v = f == 0 ? m_logOwn : m_logActual;
        m_ui.draw( v.empty() ? "_" : v, box.x + box.width * 0.5f, box.y + 12.0f, 54.0f, colours::Ink, AlignE::CENTRE );
        if ( m_ui.tapped( box ) )
            m_logActualField = f == 1;
    }
    std::string &entry  = m_logActualField ? m_logActual : m_logOwn;
    const char  *keys[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<", "0", ">" };
    for ( int i = 0; i < 12; ++i )
    {
        const Rectangle box = { 40.0f + ( i % 3 ) * 220.0f, 560.0f + ( i / 3 ) * 82.0f, 200.0f, 70.0f };
        if ( m_ui.button( box, keys[ i ], 40.0f ) )
        {
            if ( i == 9 && !entry.empty() )
                entry.pop_back();
            else if ( i == 11 )
                m_logActualField = !m_logActualField;
            else if ( i != 9 && entry.size() < 3 )
                entry += keys[ i ];
        }
    }
    for ( int c = GetCharPressed(); c > 0; c = GetCharPressed() )
        if ( c >= '0' && c <= '9' && entry.size() < 3 )
            entry += static_cast<char>( c );
    const bool ready = !m_logOwn.empty() && !m_logActual.empty();
    if ( m_ui.button( { 40.0f, 910.0f, 310.0f, 86.0f }, m_ui.text( "log.add" ), 34.0f, ready, colours::Gold ) )
    {
        m_progress.m_log.push_back( { today(), std::stoi( m_logOwn ), std::stoi( m_logActual ) } );
        if ( m_progress.m_days.empty() || m_progress.m_days.back() != today() )
            m_progress.m_days.push_back( today() );
        m_logOwn.clear();
        m_logActual.clear();
        m_logActualField = false;
        save();
    }
    if ( m_ui.button( { 370.0f, 910.0f, 310.0f, 86.0f }, m_ui.text( "log.delete" ), 30.0f, !log.empty() ) )
    {
        m_progress.m_log.pop_back();
        save();
    }
    if ( m_ui.button( { 40.0f, 1150.0f, CanvasW - 80.0f, 90.0f }, m_ui.text( "ui.back" ), 38.0f ) )
        m_screen = ScreenE::HOME;
}

} // namespace app
