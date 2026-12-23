/** @file Extras.cpp
 *  @brief Repetition, training of mistakes, titles.
 *  @author DokoCount
 */
#include "trainer_core/Extras.h"

#include "trainer_core/Generators.h"

#include <algorithm>

namespace trainer
{

namespace
{

/** @brief A trick of four cards whose ranks follow a pattern key ("ATKD"), suits chosen at random where the deck
 *         allows (each card twice).
 *  @param[in] key the ranks, highest first (A, T, K, D, B, 9)
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return the cards
 */
std::vector<doko::Card> patternTrick( const std::string &key, const doko::RulesT &rules, doko::Rng &rng )
{
    std::vector<doko::Card> deck = doko::makeDeck( rules.m_nines );
    std::vector<doko::Card> out;
    for ( const char r : key )
    {
        const std::string ranks = "9BDKTA";
        const auto        rank  = static_cast<doko::RankE>( ranks.find( r ) );
        std::vector<int>  fits;
        for ( int i = 0; i < static_cast<int>( deck.size() ); ++i )
            if ( deck[ i ].m_rank == rank )
                fits.push_back( i );
        if ( fits.empty() )
            continue;
        const int pick = fits[ rng.below( static_cast<int>( fits.size() ) ) ];
        out.push_back( deck[ pick ] );
        deck.erase( deck.begin() + pick );
    }
    rng.shuffle( out );
    return out;
}

/** @brief A running-sum task from given tricks.
 *  @param[in] tricks the tricks
 *  @param[in] rules the deck
 *  @param[in] queryEvery ask after every so many (0: at the end)
 *  @return the task
 */
TaskT runningTask( const std::vector<doko::TrickT> &tricks, const doko::RulesT &rules, int queryEvery )
{
    TaskT t;
    t.m_type   = TaskTypeE::RUNNING_SUM;
    t.m_lesson = "drill";
    t.m_rules  = rules;
    for ( const doko::TrickT &trick : tricks )
    {
        StepT s     = detail::trickStep( trick );
        s.m_counted = true;
        t.m_steps.push_back( s );
    }
    t.m_countedSeats = { true, true, true, true };
    detail::askRunning( t, queryEvery, "q.running_sum", 0 );
    return t;
}

} // namespace

std::vector<TaskT> reviewTasks( const Course &course, const ProgressT &progress, int day, std::uint64_t seed, int most )
{
    std::vector<TaskT> tasks;
    doko::Rng          rng( seed );
    for ( const std::string &key : course.due( day ) )
    {
        if ( static_cast<int>( tasks.size() ) >= most )
            break;
        TaskT t;
        if ( key.rfind( "card:", 0 ) == 0 )
        {
            const std::optional<doko::Card> c = doko::parseCard( key.substr( 5 ) );
            if ( !c || ( !progress.m_rules.m_nines && c->m_rank == doko::RankE::NINE ) )
                continue;
            t.m_type = TaskTypeE::CARD_VALUE;
            t.m_steps.push_back( { StepKindE::CARDS, { *c } } );
            t.m_questions.push_back( detail::numberQuestion( 0, doko::points( *c ), "q.card_value" ) );
        }
        else if ( key.rfind( "pattern:", 0 ) == 0 )
        {
            const std::vector<doko::Card> cards = patternTrick( key.substr( 8 ), progress.m_rules, rng );
            if ( cards.empty() )
                continue;
            t.m_type = TaskTypeE::TRICK_SUM;
            t.m_steps.push_back( { StepKindE::CARDS, cards } );
            t.m_questions.push_back( detail::numberQuestion( 0, doko::points( cards ), "q.trick_sum" ) );
        }
        else if ( key.rfind( "lesson:", 0 ) == 0 && findLesson( key.substr( 7 ) ) )
            t = course.next( key.substr( 7 ), rng.next() );
        else
            continue;
        t.m_rules     = lessonRules( progress.m_rules );
        t.m_lesson    = "review";
        t.m_reviewKey = key;
        tasks.push_back( t );
    }
    return tasks;
}

std::string drillKind( const ProgressT &progress )
{
    std::string best;
    int         most = 2;
    for ( const auto &[ kind, count ] : progress.m_errors )
    {
        if ( kind == "none" || kind == "wrong_choice" )
            continue;
        const auto it    = progress.m_choices.find( "drill." + kind );
        const int  since = count - ( it == progress.m_choices.end() ? 0 : std::atoi( it->second.c_str() ) );
        if ( since > most )
        {
            most = since;
            best = kind;
        }
    }
    return best;
}

void drillDone( ProgressT &progress, const std::string &kind )
{
    progress.m_choices[ "drill." + kind ] = std::to_string( progress.m_errors[ kind ] );
}

std::vector<TaskT> drillTasks( const std::string &kind, const doko::RulesT &rules, std::uint64_t seed )
{
    std::vector<TaskT> tasks;
    doko::Rng          rng( seed );
    for ( int n = 0; n < 8; ++n )
    {
        if ( kind == "card_value" )
        {
            tasks.push_back( makeTask( *findLesson( "A1" ), 2, false, rules, rng.next() ) );
            continue;
        }
        if ( kind == "trick_value" )
        {
            tasks.push_back( makeTask( *findLesson( "A2" ), 4, false, rules, rng.next() ) );
            continue;
        }
        if ( kind == "wrong_side" )
        {
            tasks.push_back( makeTask( *findLesson( "A4" ), 3, false, rules, rng.next() ) );
            continue;
        }
        // Tricks from bot games, chosen for the mistake: many aces, totals that cross tens, long rows.
        std::vector<doko::TrickT> pool;
        while ( pool.size() < 40 )
        {
            const doko::Game g = doko::playBotGame( rules, rng.next() );
            for ( const doko::TrickT &t : g.tricks() )
            {
                int aces = 0;
                for ( const doko::Card &c : t.m_cards )
                    aces += c.m_rank == doko::RankE::ACE ? 1 : 0;
                if ( kind != "ace_as_ten" || aces >= 2 )
                    pool.push_back( t );
            }
        }
        rng.shuffle( pool );
        const int length = kind == "missed_trick" ? 7 : kind == "carry" ? 5 : 4;
        pool.resize( length );
        tasks.push_back( runningTask( pool, rules, kind == "missed_trick" ? 0 : 1 ) );
    }
    for ( TaskT &t : tasks )
        t.m_lesson = "drill";
    return tasks;
}

std::string titleKey( const ProgressT &progress )
{
    int mastered = 0;
    for ( const auto &[ id, s ] : progress.m_lessons )
        mastered += s.m_mastered && id != "A0" ? 1 : 0;
    const int steps[] = { 0, 3, 8, 15, 25, 38 };
    int       title   = 0;
    for ( int i = 0; i < 6; ++i )
        if ( mastered >= steps[ i ] )
            title = i;
    return "title." + std::to_string( title );
}

} // namespace trainer
