/** @file Course.cpp
 *  @brief Difficulty, stage tests, repetition and the progress file.
 *  @author DokoCount
 */
#include "trainer_core/Course.h"

#include "json.hpp"

#include <algorithm>
#include <iterator>

namespace trainer
{

namespace
{

constexpr int BoxDays[ BoxCount ] = { 1, 2, 4, 8, 16 }; ///< the days until an item of each box comes again
constexpr int ProgressVersion     = 1;                  ///< the format of the progress file

/** @brief The share right in a window of results.
 *  @param[in] window the results
 *  @return 0 to 1 (0 for an empty window)
 */
double share( const std::vector<bool> &window )
{
    if ( window.empty() )
        return 0.0;
    return static_cast<double>( std::count( window.begin(), window.end(), true ) ) / window.size();
}

} // namespace

bool Course::shown( const LessonT &lesson ) const
{
    if ( lesson.m_switch.empty() )
        return true;
    const auto it = m_progress.m_choices.find( lesson.m_switch );
    return it != m_progress.m_choices.end() && it->second == "1";
}

bool Course::unlocked( const std::string &id ) const
{
    const LessonT *lesson = findLesson( id );
    if ( lesson == nullptr || !shown( *lesson ) )
        return false;
    for ( const std::string &need : lesson->m_requires )
        if ( !mastered( need ) )
            return false;
    return true;
}

bool Course::mastered( const std::string &id ) const
{
    const auto it = m_progress.m_lessons.find( id );
    return it != m_progress.m_lessons.end() && it->second.m_mastered;
}

LessonStateT Course::state( const std::string &id ) const
{
    const auto it = m_progress.m_lessons.find( id );
    return it == m_progress.m_lessons.end() ? LessonStateT() : it->second;
}

TaskT Course::next( const std::string &id, std::uint64_t seed ) const
{
    const LessonT *lesson = findLesson( id );
    if ( lesson == nullptr )
        return TaskT();
    const LessonStateT s = state( id );
    if ( s.m_testing || ( lesson->m_directTest && !s.m_mastered ) )
        return makeTask( *lesson, lesson->m_mastery.m_rung, true, lessonRules( m_progress.m_rules ), seed );
    return makeTask( *lesson, s.m_rung, false, lessonRules( m_progress.m_rules ), seed );
}

FeedbackT Course::submit( const TaskT &task, const std::vector<int> &answers, double seconds, int day )
{
    FeedbackT      feedback;
    const LessonT *lesson = findLesson( task.m_lesson );
    if ( lesson == nullptr )
        return feedback;
    int right = 0;
    for ( size_t i = 0; i < task.m_questions.size(); ++i )
    {
        const QuestionT &q     = task.m_questions[ i ];
        const int        given = i < answers.size() ? answers[ i ] : -1;
        const bool       ok    = isRight( q, given );
        const ErrorE     error = ok ? ErrorE::NONE : classify( task, static_cast<int>( i ), given );
        feedback.m_right.push_back( ok );
        feedback.m_errors.push_back( error );
        right += ok ? 1 : 0;
        if ( !ok )
            ++m_progress.m_errors[ errorKey( error ) ];
    }
    feedback.m_correct = !task.m_questions.empty() &&
                         right >= task.m_passShare * static_cast<double>( task.m_questions.size() ) - 1e-9;

    // Repetition: the cards and patterns seen, and what the mistakes point to.
    for ( size_t i = 0; i < task.m_questions.size(); ++i )
    {
        const QuestionT &q    = task.m_questions[ i ];
        const StepT     &step = task.m_steps[ q.m_afterStep ];
        if ( q.m_prompt == "q.card_value" && !step.m_cards.empty() )
            review( "card:" + doko::code( step.m_cards[ 0 ] ), feedback.m_right[ i ], day );
        else if ( q.m_prompt == "q.trick_sum" )
            review( "pattern:" + patternKey( step.m_cards ), feedback.m_right[ i ], day );
        switch ( feedback.m_errors[ i ] )
        {
        case ErrorE::MISSED_TRICK:
        case ErrorE::CARRY: review( "lesson:A3", false, day ); break;
        case ErrorE::WRONG_SIDE: review( "lesson:A4", false, day ); break;
        case ErrorE::ACE_AS_TEN:
            for ( const char *ace : { "card:CA", "card:SA", "card:HA", "card:DA" } )
                review( ace, false, day );
            break;
        case ErrorE::TRICK_VALUE:
            for ( int s = 0; s <= q.m_afterStep; ++s )
                if ( task.m_steps[ s ].m_cards.size() > 1 && task.m_steps[ s ].m_counted )
                    review( "pattern:" + patternKey( task.m_steps[ s ].m_cards ), false, day );
            break;
        default: break;
        }
    }
    if ( m_progress.m_days.empty() || m_progress.m_days.back() != day )
        m_progress.m_days.push_back( day );

    LessonStateT &s = m_progress.m_lessons[ task.m_lesson ];
    if ( lesson->m_directTest && !s.m_testing && !s.m_mastered )
    {
        // The tournament evening: every game counts for the test.
        s.m_testing     = true;
        s.m_testDone    = 0;
        s.m_testRight   = 0;
        s.m_testSeconds = 0.0;
    }
    ++s.m_tasks;
    s.m_right += feedback.m_correct ? 1 : 0;

    if ( task.m_test && s.m_testing )
    {
        ++s.m_testDone;
        s.m_testRight += feedback.m_correct ? 1 : 0;
        s.m_testSeconds += seconds;
        const MasteryT &m = lesson->m_mastery;
        if ( s.m_testDone >= m.m_tasks )
        {
            const bool quick = m.m_maxSeconds <= 0.0 || s.m_testSeconds / s.m_testDone <= m.m_maxSeconds;
            s.m_testing      = false;
            if ( s.m_testRight >= m.m_correct && quick )
            {
                s.m_mastered       = true;
                feedback.m_passed  = true;
            }
            else
            {
                feedback.m_failed = true;
                s.m_rung          = m.m_rung;
            }
            s.m_window.clear();
            s.m_wrongStreak = 0;
        }
        return feedback;
    }

    // A lesson of whole games looks at fewer results (E5: one game a step).
    const int window = lesson->m_window > 0 ? lesson->m_window : WindowSize;
    s.m_window.push_back( feedback.m_correct );
    if ( static_cast<int>( s.m_window.size() ) > window )
        s.m_window.erase( s.m_window.begin() );
    s.m_wrongStreak = feedback.m_correct ? 0 : s.m_wrongStreak + 1;

    const int    top  = static_cast<int>( lesson->m_rungs.size() ) - 1;
    const double rate = share( s.m_window );
    const bool   full = static_cast<int>( s.m_window.size() ) >= window;
    if ( s.m_wrongStreak >= 2 || ( static_cast<int>( s.m_window.size() ) >= std::min( 6, window ) && rate < StepDown ) )
    {
        if ( s.m_rung > 0 )
        {
            --s.m_rung;
            feedback.m_easier = true;
        }
        s.m_window.clear();
        s.m_wrongStreak = 0;
    }
    else if ( full )
    {
        // The test starts at its rung as soon as the window reaches the test's own pass share (found with the
        // simulated learners: a start at 9 of 10 locked out learners who reliably pass a test of 8 of 10).
        const MasteryT &m        = lesson->m_mastery;
        const double    passShare = static_cast<double>( m.m_correct ) / std::max( 1, m.m_tasks );
        const bool      test      = !s.m_mastered && s.m_rung >= m.m_rung && rate >= passShare;
        if ( test )
        {
            s.m_testing            = true;
            s.m_testDone           = 0;
            s.m_testRight          = 0;
            s.m_testSeconds        = 0.0;
            feedback.m_testStarted = true;
        }
        if ( rate >= StepUp && s.m_rung < top )
        {
            ++s.m_rung;
            feedback.m_harder = true;
        }
        if ( test || rate >= StepUp )
            s.m_window.clear();
    }
    return feedback;
}

int Course::place( const TaskT &task, const std::vector<int> &answers, const std::vector<double> &seconds )
{
    const int skipped = placementResult( task, answers, seconds );
    m_progress.m_lessons[ "A0" ].m_mastered = true;
    m_progress.m_choices.erase( "beginner" ); // who takes the placement knows the game: no beginner's path
    const char *ladder[]                    = { "A1", "A2", "A3" };
    for ( int i = 0; i < skipped; ++i )
        m_progress.m_lessons[ ladder[ i ] ].m_mastered = true;
    return skipped;
}

std::vector<std::string> Course::due( int day ) const
{
    std::vector<std::string> keys;
    for ( const auto &[ key, item ] : m_progress.m_review )
        if ( item.m_due <= day )
            keys.push_back( key );
    return keys;
}

void Course::review( const std::string &key, bool right, int day )
{
    ReviewItemT &item = m_progress.m_review[ key ];
    item.m_box        = right ? std::min( item.m_box + 1, BoxCount - 1 ) : 0;
    item.m_due        = day + BoxDays[ item.m_box ];
}

int sessionPoints( int right, int total )
{
    return total <= 0 ? 0 : ( doko::DeckPoints * right ) / total;
}

int winLevel( int points )
{
    if ( points >= 240 )
        return 5;
    if ( points >= 211 )
        return 4;
    if ( points >= 181 )
        return 3;
    if ( points >= 151 )
        return 2;
    return points >= 121 ? 1 : 0;
}

std::string patternKey( const std::vector<doko::Card> &cards )
{
    static const char letters[] = { '9', 'B', 'D', 'K', 'T', 'A' };
    std::string       key;
    for ( const doko::Card &c : cards )
        key += letters[ static_cast<int>( c.m_rank ) ];
    std::sort( key.begin(), key.end(),
               []( char a, char b )
               {
                   const std::string order = "ATKDB9";
                   return order.find( a ) < order.find( b );
               } );
    return key;
}

std::string saveProgress( const ProgressT &progress )
{
    nlohmann::json j;
    j[ "version" ]                       = ProgressVersion;
    j[ "rules" ][ "nines" ]              = progress.m_rules.m_nines;
    j[ "rules" ][ "secondTenBeatsFirst" ] = progress.m_rules.m_secondTenBeatsFirst;
    j[ "rules" ][ "specialPoints" ]      = progress.m_rules.m_specialPoints;
    j[ "rules" ][ "swines" ]             = progress.m_rules.m_swines;
    j[ "rules" ][ "swinesCovert" ]       = progress.m_rules.m_swinesCovert;
    j[ "rules" ][ "karlchenCaught" ]     = progress.m_rules.m_karlchenCaught;
    j[ "rules" ][ "hyper" ]              = progress.m_rules.m_hyper;
    j[ "rules" ][ "duty" ]               = progress.m_rules.m_duty;
    j[ "rules" ][ "poverty" ]            = progress.m_rules.m_poverty;
    for ( const auto &[ id, s ] : progress.m_lessons )
    {
        nlohmann::json l;
        l[ "rung" ]        = s.m_rung;
        l[ "window" ]      = s.m_window;
        l[ "wrongStreak" ] = s.m_wrongStreak;
        l[ "testing" ]     = s.m_testing;
        l[ "testDone" ]    = s.m_testDone;
        l[ "testRight" ]   = s.m_testRight;
        l[ "testSeconds" ] = s.m_testSeconds;
        l[ "mastered" ]    = s.m_mastered;
        l[ "tasks" ]       = s.m_tasks;
        l[ "right" ]       = s.m_right;
        j[ "lessons" ][ id ] = l;
    }
    for ( const auto &[ key, item ] : progress.m_review )
        j[ "review" ][ key ] = { item.m_box, item.m_due };
    j[ "errors" ]  = progress.m_errors;
    j[ "choices" ] = progress.m_choices;
    j[ "days" ]    = progress.m_days;
    for ( const ProbeT &p : progress.m_probes )
        j[ "probes" ].push_back( { p.m_day, p.m_right, p.m_total } );
    for ( const LogEntryT &e : progress.m_log )
        j[ "log" ].push_back( { e.m_day, e.m_own, e.m_actual } );
    j[ "badges" ]      = progress.m_badges;
    j[ "calibration" ] = progress.m_calibration;
    j[ "dailyDone" ]   = progress.m_dailyDone;
    j[ "dailyLog" ]    = progress.m_dailyLog;
    j[ "puzzleDone" ]  = progress.m_puzzleDone;
    j[ "puzzleLog" ]   = progress.m_puzzleLog;
    for ( const auto &[ key, g ] : progress.m_gameStats )
        j[ "gameStats" ][ key ] = { g.m_games, g.m_won,   g.m_score, g.m_augen, g.m_re,    g.m_solos,
                                    g.m_soloWon, g.m_calls, g.m_undos, g.m_tips, g.m_asked, g.m_askedRight,
                                    g.m_crib };
    j[ "rating" ] = progress.m_rating;
    for ( const auto &[ day, d ] : progress.m_dayState )
        j[ "dayState" ][ std::to_string( day ) ] = d;
    for ( const auto &[ day, c ] : progress.m_countDays )
        j[ "countDays" ][ std::to_string( day ) ] = c;
    for ( const TournamentT &t : progress.m_tournaments )
        j[ "tournaments" ].push_back( { t.m_day, t.m_level, t.m_total, t.m_place } );
    for ( const auto &[ key, e ] : progress.m_profile )
        j[ "profile" ][ key ] = { { "count", e.m_count }, { "loss", e.m_loss } };
    j[ "profileGames" ]   = progress.m_profileGames;
    j[ "profilePending" ] = progress.m_profilePending;
    for ( const MistakeT &m : progress.m_mistakes )
        j[ "mistakes" ].push_back( { { "id", m.m_id },
                                     { "round", m.m_round },
                                     { "card", m.m_card },
                                     { "played", m.m_played },
                                     { "good", m.m_good },
                                     { "loss", m.m_loss },
                                     { "why", m.m_why },
                                     { "percent", m.m_percent },
                                     { "suit", m.m_suit },
                                     { "day", m.m_day },
                                     { "right", m.m_right },
                                     { "rightDay", m.m_rightDay },
                                     { "askedDay", m.m_askedDay } } );
    for ( const auto &[ id, c ] : progress.m_characters )
        j[ "characters" ][ id ] = { c.m_games,      c.m_together,    c.m_wonTogether,
                                    c.m_against,    c.m_wonAgainst,  c.m_lostAgainst, c.m_score };
    const TodayT &t = progress.m_today;
    j[ "today" ]    = { t.m_day, t.m_repeats, t.m_steps, t.m_mistakes, t.m_placed };
    if ( progress.m_tempo.m_day >= 0 )
    {
        nlohmann::json tempo = { { "day", progress.m_tempo.m_day },
                                 { "effort", progress.m_tempo.m_effort },
                                 { "msPerSample", progress.m_tempo.m_msPerSample } };
        for ( const TempoItemT &item : progress.m_tempo.m_items )
            tempo[ "items" ].push_back( { { "id", item.m_id },
                                          { "move", item.m_kind == TempoKindE::MOVE },
                                          { "median", item.m_medianMs },
                                          { "slowest", item.m_slowestMs },
                                          { "runs", item.m_runs },
                                          { "samples", item.m_samples },
                                          { "own", item.m_own } } );
        j[ "tempo" ] = tempo;
    }
    return j.dump( 1 );
}

bool loadProgress( const std::string &text, ProgressT &progress )
{
    progress            = ProgressT();
    nlohmann::json j    = nlohmann::json::parse( text, nullptr, false );
    if ( j.is_discarded() || !j.is_object() )
        return false;
    try
    {
        if ( j.contains( "rules" ) )
        {
            progress.m_rules.m_nines               = j[ "rules" ].value( "nines", false );
            progress.m_rules.m_secondTenBeatsFirst = j[ "rules" ].value( "secondTenBeatsFirst", true );
            progress.m_rules.m_specialPoints       = j[ "rules" ].value( "specialPoints", true );
            progress.m_rules.m_swines              = j[ "rules" ].value( "swines", true );
            progress.m_rules.m_swinesCovert        = j[ "rules" ].value( "swinesCovert", true );
            progress.m_rules.m_karlchenCaught      = j[ "rules" ].value( "karlchenCaught", false );
            progress.m_rules.m_hyper               = j[ "rules" ].value( "hyper", false );
            progress.m_rules.m_duty                = j[ "rules" ].value( "duty", false );
            progress.m_rules.m_poverty             = j[ "rules" ].value( "poverty", false );
        }
        if ( j.contains( "lessons" ) )
            for ( const auto &[ id, l ] : j[ "lessons" ].items() )
            {
                LessonStateT s;
                s.m_rung        = l.value( "rung", 0 );
                s.m_window      = l.value( "window", std::vector<bool>() );
                s.m_wrongStreak = l.value( "wrongStreak", 0 );
                s.m_testing     = l.value( "testing", false );
                s.m_testDone    = l.value( "testDone", 0 );
                s.m_testRight   = l.value( "testRight", 0 );
                s.m_testSeconds = l.value( "testSeconds", 0.0 );
                s.m_mastered    = l.value( "mastered", false );
                s.m_tasks       = l.value( "tasks", 0 );
                s.m_right       = l.value( "right", 0 );
                progress.m_lessons[ id ] = s;
            }
        if ( j.contains( "review" ) )
            for ( const auto &[ key, v ] : j[ "review" ].items() )
                progress.m_review[ key ] = { v.at( 0 ).get<int>(), v.at( 1 ).get<int>() };
        progress.m_errors  = j.value( "errors", std::map<std::string, int>() );
        progress.m_choices = j.value( "choices", std::map<std::string, std::string>() );
        progress.m_days    = j.value( "days", std::vector<int>() );
        if ( j.contains( "probes" ) )
            for ( const auto &v : j[ "probes" ] )
                progress.m_probes.push_back( { v.at( 0 ).get<int>(), v.at( 1 ).get<int>(), v.at( 2 ).get<int>() } );
        if ( j.contains( "log" ) )
            for ( const auto &v : j[ "log" ] )
                progress.m_log.push_back( { v.at( 0 ).get<int>(), v.at( 1 ).get<int>(), v.at( 2 ).get<int>() } );
        progress.m_badges      = j.value( "badges", std::vector<std::string>() );
        progress.m_calibration = j.value( "calibration", std::vector<std::array<int, 2>>() );
        progress.m_dailyDone   = j.value( "dailyDone", -1 );
        progress.m_dailyLog    = j.value( "dailyLog", std::vector<std::array<int, 3>>() );
        progress.m_puzzleDone  = j.value( "puzzleDone", -1 );
        progress.m_puzzleLog   = j.value( "puzzleLog", std::vector<std::array<int, 3>>() );
        if ( j.contains( "gameStats" ) )
            for ( const auto &[ key, v ] : j[ "gameStats" ].items() )
            {
                GameStatsT g;
                const std::vector<int> n = v.get<std::vector<int>>();
                int *fields[] = { &g.m_games,   &g.m_won,   &g.m_score, &g.m_augen, &g.m_re,    &g.m_solos,
                                  &g.m_soloWon, &g.m_calls, &g.m_undos, &g.m_tips,  &g.m_asked, &g.m_askedRight,
                                  &g.m_crib };
                for ( size_t i = 0; i < n.size() && i < std::size( fields ); ++i )
                    *fields[ i ] = n[ i ];
                // Keys of version 1.1.2 named the opponents "strong" (now level 3) or "simple" (level 1).
                std::string name = key;
                if ( name.size() > 7 && name.substr( name.size() - 7 ) == " strong" )
                    name = name.substr( 0, name.size() - 7 ) + " L3";
                else if ( name.size() > 7 && name.substr( name.size() - 7 ) == " simple" )
                    name = name.substr( 0, name.size() - 7 ) + " L1";
                progress.m_gameStats[ name ] = g;
            }
        progress.m_rating = j.value( "rating", 1000.0 );
        if ( j.contains( "dayState" ) )
            for ( const auto &[ day, v ] : j[ "dayState" ].items() )
                progress.m_dayState[ std::stoi( day ) ] = v.get<std::array<int, 2>>();
        if ( j.contains( "countDays" ) )
            for ( const auto &[ day, v ] : j[ "countDays" ].items() )
                progress.m_countDays[ std::stoi( day ) ] = v.get<std::array<int, 4>>();
        if ( j.contains( "tournaments" ) )
            for ( const auto &v : j[ "tournaments" ] )
            {
                const std::vector<int> n = v.get<std::vector<int>>();
                if ( n.size() >= 4 )
                    progress.m_tournaments.push_back( { n[ 0 ], n[ 1 ], n[ 2 ], n[ 3 ] } );
            }
        if ( j.contains( "profile" ) )
            for ( const auto &[ key, v ] : j[ "profile" ].items() )
                progress.m_profile[ key ] = { v.value( "count", 0 ), v.value( "loss", 0.0 ) };
        progress.m_profileGames   = j.value( "profileGames", 0 );
        progress.m_profilePending = j.value( "profilePending", std::vector<std::string>() );
        // „Meine Fehler“, since version 1.3.0; older files have none.
        if ( j.contains( "mistakes" ) )
            for ( const auto &v : j[ "mistakes" ] )
            {
                MistakeT m;
                m.m_id       = v.value( "id", 0 );
                m.m_round    = v.value( "round", std::string() );
                m.m_card     = v.value( "card", 0 );
                m.m_played   = v.value( "played", std::string() );
                m.m_good     = v.value( "good", std::vector<std::string>() );
                m.m_loss     = v.value( "loss", 0.0 );
                m.m_why      = v.value( "why", std::string() );
                m.m_percent  = v.value( "percent", 0 );
                m.m_suit     = v.value( "suit", 0 );
                m.m_day      = v.value( "day", 0 );
                m.m_right    = v.value( "right", 0 );
                m.m_rightDay = v.value( "rightDay", -1 );
                m.m_askedDay = v.value( "askedDay", -1 );
                if ( m.m_id > 0 && !m.m_round.empty() && !m.m_good.empty() )
                    progress.m_mistakes.push_back( m );
            }
        // Since version 1.3.0; older files have none.
        if ( j.contains( "characters" ) )
            for ( const auto &[ id, v ] : j[ "characters" ].items() )
            {
                CharacterStatsT        c;
                const std::vector<int> n        = v.get<std::vector<int>>();
                int                   *fields[] = { &c.m_games,      &c.m_together,   &c.m_wonTogether, &c.m_against,
                                                    &c.m_wonAgainst, &c.m_lostAgainst, &c.m_score };
                for ( size_t i = 0; i < n.size() && i < 7; ++i )
                    *fields[ i ] = n[ i ];
                progress.m_characters[ id ] = c;
            }
        // Since version 1.4: the day's goal and „Tempo messen“.
        if ( j.contains( "today" ) )
        {
            const std::vector<int> n      = j[ "today" ].get<std::vector<int>>();
            int                   *fields[] = { &progress.m_today.m_day, &progress.m_today.m_repeats,
                                                &progress.m_today.m_steps, &progress.m_today.m_mistakes,
                                                &progress.m_today.m_placed };
            for ( size_t i = 0; i < n.size() && i < std::size( fields ); ++i )
                *fields[ i ] = n[ i ];
        }
        if ( j.contains( "tempo" ) )
        {
            const nlohmann::json &tempo     = j[ "tempo" ];
            progress.m_tempo.m_day         = tempo.value( "day", -1 );
            progress.m_tempo.m_effort      = std::clamp( tempo.value( "effort", 1.0 ), MinEffort, 1.0 );
            progress.m_tempo.m_msPerSample = tempo.value( "msPerSample", 0.0 );
            if ( tempo.contains( "items" ) )
                for ( const auto &v : tempo[ "items" ] )
                {
                    TempoItemT item;
                    item.m_id        = v.value( "id", std::string() );
                    item.m_kind      = v.value( "move", false ) ? TempoKindE::MOVE : TempoKindE::TASK;
                    item.m_medianMs  = v.value( "median", 0.0 );
                    item.m_slowestMs = v.value( "slowest", 0.0 );
                    item.m_runs      = v.value( "runs", 0 );
                    item.m_samples   = v.value( "samples", 0 );
                    item.m_own       = v.value( "own", 0 );
                    if ( !item.m_id.empty() )
                        progress.m_tempo.m_items.push_back( item );
                }
        }
    }
    catch ( const nlohmann::json::exception & )
    {
        // A file written by hand or broken: start afresh rather than stop (the code throws nothing itself).
        progress = ProgressT();
        return false;
    }
    return true;
}

} // namespace trainer

namespace trainer
{

LookBackT lookBack( const ProgressT &progress, int today )
{
    auto stretch = [&]( int end )
    {
        StretchT  s;
        const int begin = end - StretchDays; // the days after it, up to and including the end
        for ( const auto &[ day, c ] : progress.m_countDays )
            if ( day > begin && day <= end )
            {
                s.m_asked     += c[ 0 ];
                s.m_right     += c[ 1 ];
                s.m_gameAsked += c[ 2 ];
                s.m_gameRight += c[ 3 ];
            }
        for ( const int day : progress.m_days )
            s.m_days += day > begin && day <= end ? 1 : 0;
        // How it stood at the end: the last day noted up to then.
        const auto it = progress.m_dayState.upper_bound( end );
        if ( it != progress.m_dayState.begin() )
        {
            s.m_rating   = std::prev( it )->second[ 0 ];
            s.m_mastered = std::prev( it )->second[ 1 ];
        }
        return s;
    };
    return { stretch( today - StretchBack ), stretch( today ) };
}

void noteDay( ProgressT &progress, int today )
{
    int mastered = 0;
    for ( const auto &[ id, l ] : progress.m_lessons )
        mastered += l.m_mastered && id != "A0" ? 1 : 0;
    progress.m_dayState[ today ] = { static_cast<int>( progress.m_rating + 0.5 ), mastered };
}

std::string rulesKey( const doko::RulesT &rules, int level )
{
    const int swines = !rules.m_swines ? 0 : rules.m_swinesCovert ? 2 : 1;
    return std::string( "n" ) + ( rules.m_nines ? "1" : "0" ) + " d" + ( rules.m_secondTenBeatsFirst ? "1" : "0" ) +
           " s" + std::to_string( swines ) + " p" + ( rules.m_specialPoints ? "1" : "0" ) + " L" +
           std::to_string( level ) + ( rules.m_karlchenCaught || rules.m_hyper || rules.m_duty || rules.m_poverty ? " " : "" ) +
           ( rules.m_karlchenCaught ? "k" : "" ) + ( rules.m_hyper ? "h" : "" ) + ( rules.m_duty ? "d" : "" ) +
           ( rules.m_poverty ? "a" : "" );
}

bool readRulesKey( const std::string &key, doko::RulesT &rules, int &level )
{
    // "n0 d1 s2 p1 L3", and since 1.5 the letters of the added house rules after it: "n0 d1 s2 p1 L3 kha".
    if ( key.size() < 14 || key[ 12 ] != 'L' || key[ 13 ] < '0' || key[ 13 ] >= '0' + doko::LevelCount )
        return false;
    auto has                    = [&]( char letter ) { return key.find( letter, 14 ) != std::string::npos; };
    rules                       = doko::RulesT();
    rules.m_nines               = key[ 1 ] == '1';
    rules.m_secondTenBeatsFirst = key[ 4 ] == '1';
    rules.m_swines              = key[ 7 ] != '0';
    rules.m_swinesCovert        = key[ 7 ] == '2';
    rules.m_specialPoints       = key[ 10 ] == '1';
    rules.m_karlchenCaught      = has( 'k' );
    rules.m_hyper               = has( 'h' );
    rules.m_duty                = has( 'd' );
    rules.m_poverty             = has( 'a' );
    level                       = key[ 13 ] - '0';
    return true;
}

doko::RulesT lessonRules( doko::RulesT rules )
{
    rules.m_karlchenCaught = rules.m_hyper = rules.m_duty = rules.m_poverty = false;
    return rules;
}

void countGame( ProgressT &progress, const doko::Game &game, int level, int undos, int tips )
{
    if ( !game.isOver() )
        return;
    // The rules of the game itself (a copy carries the settings it was played with).
    GameStatsT        &g     = progress.m_gameStats[ rulesKey( game.rules(), level ) ];
    const doko::ScoreT score = game.score();
    const doko::PartyE own   = game.partyOf( 0 );
    ++g.m_games;
    g.m_won += score.m_winner && *score.m_winner == own ? 1 : 0;
    g.m_score += score.m_playerScores[ 0 ];
    g.m_augen += game.pointsOf( own );
    g.m_re += own == doko::PartyE::RE ? 1 : 0;
    const bool solo = game.contract() == doko::ContractE::SOLO && game.declarer() == 0;
    g.m_solos += solo ? 1 : 0;
    g.m_soloWon += solo && score.m_winner == own ? 1 : 0;
    g.m_undos += undos;
    g.m_tips += tips;
    progress.m_rating = doko::updateRating( progress.m_rating, level,
                                            !score.m_winner ? 0.5 : *score.m_winner == own ? 1.0 : 0.0 );
    for ( const doko::CallEventT &c : game.callEvents() )
        if ( c.m_player == 0 )
        {
            ++g.m_calls;
            break;
        }
}

void countCharacters( ProgressT &progress, const doko::Game &game, const std::array<int, doko::PlayerCount> &cast )
{
    if ( !game.isOver() )
        return;
    const doko::ScoreT score = game.score();
    const doko::PartyE own   = game.partyOf( 0 );
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        if ( cast[ p ] < 0 )
            continue;
        CharacterStatsT &c    = progress.m_characters[ doko::character( cast[ p ] ).m_id ];
        const bool       mate = game.partyOf( p ) == own;
        const bool       won  = score.m_winner && *score.m_winner == own;
        const bool       lost = score.m_winner && *score.m_winner != own;
        ++c.m_games;
        c.m_together += mate ? 1 : 0;
        c.m_wonTogether += mate && won ? 1 : 0;
        c.m_against += mate ? 0 : 1;
        c.m_wonAgainst += !mate && won ? 1 : 0;
        c.m_lostAgainst += !mate && lost ? 1 : 0;
        c.m_score += score.m_playerScores[ 0 ];
    }
}

void addReview( ProgressT &progress, const GameReviewT &review )
{
    ++progress.m_profileGames;
    for ( const ReviewMoveT &m : review.m_moves )
    {
        ProfileEntryT &e = progress.m_profile[ m.m_reason.empty() ? "other" : m.m_reason ];
        ++e.m_count;
        e.m_loss += m.m_loss;
    }
}

void queueReview( ProgressT &progress, const std::string &round )
{
    std::vector<std::string> &pending = progress.m_profilePending;
    pending.push_back( round );
    if ( static_cast<int>( pending.size() ) > ProfilePendingMax )
        pending.erase( pending.begin(), pending.end() - ProfilePendingMax );
}

std::vector<std::pair<std::string, ProfileEntryT>> profileRanking( const ProgressT &progress )
{
    std::vector<std::pair<std::string, ProfileEntryT>> rows( progress.m_profile.begin(), progress.m_profile.end() );
    std::stable_sort( rows.begin(), rows.end(),
                      []( const auto &a, const auto &b ) { return a.second.m_loss > b.second.m_loss; } );
    return rows;
}

int streak( const std::vector<int> &days, int today )
{
    if ( days.empty() )
        return 0;
    // Walk back from today; a day without practice is free while its week (Monday to Sunday) has no more than two.
    // Day 0 (1 January 1970) was a Thursday, so (day + 3) / 7 numbers the weeks from Monday.
    std::map<int, int> missed;
    int                count = 0;
    size_t             at    = days.size();
    for ( int day = today; day >= days.front(); --day )
    {
        while ( at > 0 && days[ at - 1 ] > day )
            --at;
        if ( at > 0 && days[ at - 1 ] == day )
        {
            ++count;
            continue;
        }
        if ( day == today )
            continue; // today may still come
        if ( ++missed[ ( day + 3 ) / 7 ] > 2 )
            break;
    }
    return count;
}

} // namespace trainer
