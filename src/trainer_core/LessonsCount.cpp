/** @file LessonsCount.cpp
 *  @brief The Augen course from stage 6 on (PLAN 4): decisions, playing oneself, hidden parties, both parties,
 *         the tournament evening; also the play tasks of K8 and P5 and the watch techniques.
 *  @author DokoCount
 */
#include "doko_core/Round.h"
#include "trainer_core/Generators.h"

#include <algorithm>
#include <array>
#include <utility>

namespace trainer::detail
{

using doko::Card;
using doko::PartyE;

namespace
{

/** @brief The points a party needs to win when nothing is announced (TSR 7.1).
 *  @param[in] party the party
 *  @return 121 for Re, 120 for Kontra
 */
int needed( PartyE party )
{
    return party == PartyE::RE ? 121 : 120;
}

/** @brief A text value for a party: the key of its name.
 *  @param[in] party the party
 *  @return "party.0" (Re) or "party.1" (Kontra)
 */
std::string partyArg( PartyE party )
{
    return "party." + std::to_string( static_cast<int>( party ) );
}

/** @brief Stage 6: count some tricks for one party, then decide something with the count.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeDecision( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    // Which kinds the rung offers: 0 threshold, 1 points missing, 2 whose points to count after an absage,
    // 3 the endgame (take the trick?), 4 the solo (how much may the soloist still give away?).
    const int kinds = 2 + rung.m_variant;
    const int kind  = rng.below( kinds );

    if ( kind == 2 )
    {
        // TSR 6.3.1: after an absage the party that must stay under the limit is the one to count.
        const PartyE said  = rng.chance( 0.5 ) ? PartyE::RE : PartyE::KONTRA;
        const int    level = 1 + rng.below( 3 );
        task.m_steps.push_back( situationStep( "sit.absage", { partyArg( said ), std::to_string( 120 - 30 * level ) } ) );
        QuestionT q = choiceQuestion( 0, { "party.0", "party.1" }, static_cast<int>( doko::other( said ) ), "q.count_whom" );
        q.m_explain = "why.count_whom";
        task.m_questions.push_back( q );
        return;
    }
    if ( kind == 4 )
    {
        // A solo: the tricks the soloist gives away, then how much he may still give.
        const doko::Game game = botGame( task.m_rules, rng, false, 1.0 );
        setParties( task, game );
        task.m_counted = static_cast<int>( PartyE::KONTRA );
        int given      = 0;
        for ( const doko::TrickT &t : game.tricks() )
        {
            if ( game.partyOf( t.m_winner ) != PartyE::KONTRA )
                continue;
            StepT s     = trickStep( t );
            s.m_counted = true;
            task.m_steps.push_back( s );
            given += t.points();
            if ( task.m_steps.size() >= 3 || given >= 100 )
                break;
        }
        if ( task.m_steps.empty() )
            task.m_steps.push_back( situationStep( "sit.solo_clean", {} ) );
        task.m_steps.insert( task.m_steps.begin(), situationStep( "sit.solo", { "seat." + std::to_string( game.declarer() ) } ) );
        QuestionT q   = numberQuestion( static_cast<int>( task.m_steps.size() ) - 1, std::max( 0, 119 - given ),
                                        "q.solo_left" );
        q.m_explain   = "why.solo_left";
        q.m_explainArgs = { std::to_string( given ) };
        task.m_questions.push_back( q );
        return;
    }

    const doko::Game game = botGame( task.m_rules, rng );
    setParties( task, game );
    const PartyE counted  = rng.chance( 0.5 ) ? PartyE::RE : PartyE::KONTRA;
    task.m_counted        = static_cast<int>( counted );
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_countedSeats[ p ] = game.partyOf( p ) == counted;
    const int tricks = static_cast<int>( game.tricks().size() );
    const int length = kind == 3 ? tricks - 2 : std::min( rung.m_length, tricks );
    int       sum    = 0;
    for ( int i = 0; i < length; ++i )
    {
        StepT s      = trickStep( game.tricks()[ i ] );
        s.m_counted  = task.m_countedSeats[ s.m_winner ];
        s.m_showSide = rung.m_aids > 0;
        sum += s.m_counted ? doko::points( s.m_cards ) : 0;
        task.m_steps.push_back( s );
    }
    const int last = static_cast<int>( task.m_steps.size() ) - 1;
    if ( kind == 0 )
    {
        // The threshold nearest to the count.
        int threshold = 30;
        for ( const int t : { 30, 60, 90, needed( counted ) } )
            if ( std::abs( t - sum ) < std::abs( threshold - sum ) )
                threshold = t;
        QuestionT q    = yesNo( last, sum >= threshold, "q.threshold" );
        q.m_promptArgs = { partyArg( counted ), std::to_string( threshold ) };
        q.m_explain    = "why.points";
        q.m_explainArgs = { partyArg( counted ), std::to_string( sum ) };
        task.m_questions.push_back( q );
    }
    else if ( kind == 1 )
    {
        QuestionT q     = numberQuestion( last, std::max( 0, needed( counted ) - sum ), "q.missing" );
        q.m_promptArgs  = { partyArg( counted ), std::to_string( needed( counted ) ) };
        q.m_explain     = "why.points";
        q.m_explainArgs = { partyArg( counted ), std::to_string( sum ) };
        task.m_questions.push_back( q );
    }
    else
    {
        // The endgame: the next trick lies on the table; with a card worth so much, does the party reach its aim?
        const doko::TrickT &next = game.tricks()[ length ];
        const Card          mine  = next.m_cards[ 3 ];
        const int           lying = doko::points( next.m_cards[ 0 ] ) + doko::points( next.m_cards[ 1 ] ) +
                                    doko::points( next.m_cards[ 2 ] );
        const int total = sum + lying + doko::points( mine );
        task.m_steps.push_back( situationStep( "sit.endgame", { std::to_string( lying ), "card." + doko::code( mine ) },
                                               { next.m_cards[ 0 ], next.m_cards[ 1 ], next.m_cards[ 2 ], mine } ) );
        QuestionT q     = yesNo( last + 1, total >= needed( counted ), "q.endgame" );
        q.m_promptArgs  = { partyArg( counted ), std::to_string( needed( counted ) ) };
        q.m_explain     = "why.endgame";
        q.m_explainArgs = { partyArg( counted ), std::to_string( sum ), std::to_string( total ) };
        task.m_questions.push_back( q );
    }
}

/** @brief Stages 7, K8, P5 and the technique T3: the player plays a game himself.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makePlay( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_type      = TaskTypeE::PLAY;
    task.m_play      = true;
    task.m_dealSeed  = normalDeal( task.m_rules, rng );
    const int tricks = task.m_rules.trickCount();
    if ( rung.m_variant == 5 )
    {
        // P5: after each trick, who is the partner?
        for ( int t = 0; t < tricks - 2; ++t )
        {
            QuestionT q = choiceQuestion( t, { "seat.1", "seat.2", "seat.3" }, 0, "q.partner" );
            q.m_compute = "partner";
            task.m_questions.push_back( q );
        }
        return;
    }
    if ( rung.m_variant == 8 )
    {
        // K8: the big six at half time, then the other party's points.
        QuestionT q = choiceQuestion( tricks / 2 - 1, { "HT", "HT", "CQ", "CQ", "SQ", "SQ" }, 0, "q.big_six" );
        q.m_kind    = AnswerE::GRID;
        q.m_compute = "cards_out";
        task.m_questions.push_back( q );
    }
    QuestionT q   = numberQuestion( tricks - 1, 0, "q.opp_points" );
    q.m_compute   = "opp_points";
    q.m_grade     = rung.m_tolerance > 0 ? GradeE::TOLERANCE : GradeE::EXACT;
    q.m_tolerance = rung.m_tolerance;
    task.m_questions.push_back( q );
}

/** @brief Stages 8 to 10 and the techniques T6 and T8: a whole game watched.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeWatch( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    // Stage 10 brings solos now and then (PLAN 8, phase 13).
    const doko::Game game = botGame( task.m_rules, rng, true, rung.m_variant == 101 ? 0.1 : 0.0 );
    setParties( task, game );
    task.m_tempoMs = TempoMs[ std::clamp( rung.m_tempo, 0, 3 ) ];
    const int tricks = static_cast<int>( game.tricks().size() );
    const int length = rung.m_length < 0 ? tricks : std::min( rung.m_length, tricks );
    task.m_counted   = static_cast<int>( PartyE::KONTRA );
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_countedSeats[ p ] = game.partyOf( p ) == PartyE::KONTRA;
    // Stage 8: the parties are hidden and shown after trick m_variant (99: only at the end).
    const bool hidden    = rung.m_variant >= 1 && rung.m_variant <= 99;
    task.m_partiesShown  = !hidden;
    for ( int i = 0; i < length; ++i )
    {
        StepT s      = trickStep( game.tricks()[ i ] );
        s.m_counted  = task.m_countedSeats[ s.m_winner ];
        s.m_showSide = !hidden && rung.m_aids > 0;
        s.m_reveal   = hidden && i == rung.m_variant - 1;
        task.m_steps.push_back( s );
    }
    const int last = static_cast<int>( task.m_steps.size() ) - 1;
    if ( hidden && rung.m_aids > 0 && rung.m_variant - 1 < last )
    {
        // At the moment the parties are known: add up what was counted per player.
        int sum = 0;
        for ( int i = 0; i < rung.m_variant; ++i )
            sum += task.m_steps[ i ].m_counted ? doko::points( task.m_steps[ i ].m_cards ) : 0;
        QuestionT q = numberQuestion( rung.m_variant - 1, sum, "q.watch_now", task.m_counted );
        task.m_questions.push_back( q );
    }
    if ( rung.m_variant == 100 )
    {
        // Stage 9: both parties, then the check against 240.
        task.m_questions.push_back(
            numberQuestion( last, game.pointsOf( PartyE::RE ), "q.watch", static_cast<int>( PartyE::RE ) ) );
        task.m_questions.push_back(
            numberQuestion( last, game.pointsOf( PartyE::KONTRA ), "q.watch", static_cast<int>( PartyE::KONTRA ) ) );
        return;
    }
    int sum = 0;
    for ( const StepT &s : task.m_steps )
        sum += s.m_counted ? doko::points( s.m_cards ) : 0;
    task.m_questions.push_back( numberQuestion( last, sum, "q.watch", task.m_counted ) );
    if ( task.m_widget == "nachlese" )
    {
        // Nachlese: who took one of the first tricks?
        const int k      = rng.below( std::min( 3, length ) );
        QuestionT q      = choiceQuestion( last, { "seat.0", "seat.1", "seat.2", "seat.3" },
                                           task.m_steps[ k ].m_winner, "q.who_took" );
        q.m_promptArgs   = { std::to_string( k + 1 ) };
        task.m_questions.push_back( q );
    }
}

} // namespace

void addTalk( TaskT &task, int level, doko::Rng &rng )
{
    // Three different characters sit round the table; each line is said at most once in a task.
    std::array<int, doko::PlayerCount> cast = {};
    for ( int seat = 1; seat < doko::PlayerCount; ++seat )
    {
        do
            cast[ seat ] = rng.below( doko::CharacterCount );
        while ( std::find( cast.begin() + 1, cast.begin() + seat, cast[ seat ] ) != cast.begin() + seat );
    }
    std::vector<std::pair<int, std::string>> said;
    int lastSeat = 0;
    for ( int step = 0; step < static_cast<int>( task.m_steps.size() ); ++step )
    {
        // Now and then nobody says anything; the first two tricks always have talk, so each task has some.
        if ( step >= 2 && rng.chance( 0.2 ) )
            continue;
        TalkT talk;
        talk.m_step = step;
        const double roll = rng.unit();
        const char   kind = level >= 3 && roll < 0.4 ? 'q' : level >= 2 && roll < 0.85 ? 'n' : 'p';
        const int    many = kind == 'q' ? 2 : 3;
        for ( int tries = 0; tries < 20; ++tries )
        {
            talk.m_seat = 1 + rng.below( doko::PlayerCount - 1 );
            talk.m_who  = cast[ talk.m_seat ];
            talk.m_line = std::string( 1, kind ) + std::to_string( 1 + rng.below( many ) );
            const std::pair<int, std::string> key{ talk.m_who, talk.m_line };
            if ( talk.m_seat == lastSeat || std::find( said.begin(), said.end(), key ) != said.end() )
                continue;
            said.push_back( key );
            talk.m_asks = kind == 'q';
            lastSeat    = talk.m_seat;
            task.m_talk.push_back( talk );
            break;
        }
    }
}

void makeCountTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    switch ( task.m_type )
    {
    case TaskTypeE::DECISION: makeDecision( task, rung, rng ); break;
    case TaskTypeE::PLAY: makePlay( task, rung, rng ); break;
    default: makeWatch( task, rung, rng ); break;
    }
}

} // namespace trainer::detail
