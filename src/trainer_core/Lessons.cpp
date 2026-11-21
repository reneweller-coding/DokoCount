/** @file Lessons.cpp
 *  @brief The lessons and the making of their tasks.
 *  @author DokoCount
 */
#include "trainer_core/Lessons.h"

#include "doko_core/Bot.h"

#include <algorithm>

namespace trainer
{

using doko::Card;
using doko::RulesT;

namespace
{

constexpr int TempoMs[ 3 ] = { 900, 600, 350 }; ///< milliseconds per card at the three tempos

/** @brief A random card of the deck in use.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return the card
 */
Card randomCard( const RulesT &rules, doko::Rng &rng )
{
    const std::vector<Card> deck = doko::makeDeck( rules.m_nines );
    return deck[ rng.below( static_cast<int>( deck.size() ) ) ];
}

/** @brief The questions of a sequence of tricks: after every queryEvery steps and after the last.
 *  @param[in,out] task the task; its steps are made
 *  @param[in] queryEvery ask after every so many tricks; 0: only at the end
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 */
void askRunning( TaskT &task, int queryEvery, const char *prompt, int param )
{
    int       sum  = 0;
    const int last = static_cast<int>( task.m_steps.size() ) - 1;
    for ( int i = 0; i <= last; ++i )
    {
        const StepT &s = task.m_steps[ i ];
        if ( s.m_counted )
            sum += doko::points( s.m_cards );
        if ( i == last || ( queryEvery > 0 && ( i + 1 ) % queryEvery == 0 ) )
        {
            QuestionT q;
            q.m_afterStep = i;
            q.m_answer    = sum;
            q.m_prompt    = prompt;
            q.m_param     = param;
            task.m_questions.push_back( q );
        }
    }
}

/** @brief A step showing a trick of a game.
 *  @param[in] trick the trick
 *  @return the step
 */
StepT trickStep( const doko::TrickT &trick )
{
    StepT s;
    s.m_cards.assign( trick.m_cards.begin(), trick.m_cards.end() );
    s.m_leader = trick.m_leader;
    s.m_winner = trick.m_winner;
    return s;
}

/** @brief A question asking for a number.
 *  @param[in] after the step it follows
 *  @param[in] answer the right number
 *  @param[in] prompt the text key
 *  @param[in] param the value for the text
 *  @return the question
 */
QuestionT numberQuestion( int after, int answer, const char *prompt, int param = 0 )
{
    QuestionT q;
    q.m_afterStep = after;
    q.m_answer    = answer;
    q.m_prompt    = prompt;
    q.m_param     = param;
    return q;
}

/** @brief A question with choices.
 *  @param[in] after the step it follows
 *  @param[in] choices the choices
 *  @param[in] answer the index of the right one
 *  @param[in] prompt the text key
 *  @return the question
 */
QuestionT choiceQuestion( int after, std::vector<std::string> choices, int answer, const char *prompt )
{
    QuestionT q;
    q.m_afterStep = after;
    q.m_kind      = AnswerE::CHOICE;
    q.m_choices   = std::move( choices );
    q.m_answer    = answer;
    q.m_prompt    = prompt;
    return q;
}

/** @brief Stage 1: one card's value, or which of two counts more.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeCardTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_showTable = rung.m_aids >= 2;
    if ( rung.m_length >= 2 && rng.chance( 0.4 ) )
    {
        task.m_type = TaskTypeE::CARD_COMPARE;
        Card a      = randomCard( task.m_rules, rng );
        Card b      = randomCard( task.m_rules, rng );
        while ( doko::points( a ) == doko::points( b ) )
            b = randomCard( task.m_rules, rng );
        task.m_steps.push_back( { { a, b } } );
        task.m_questions.push_back( choiceQuestion( 0, { doko::code( a ), doko::code( b ) },
                                                    doko::points( a ) > doko::points( b ) ? 0 : 1, "q.card_compare" ) );
        return;
    }
    task.m_type  = TaskTypeE::CARD_VALUE;
    const Card c = randomCard( task.m_rules, rng );
    task.m_steps.push_back( { { c } } );
    task.m_questions.push_back( numberQuestion( 0, doko::points( c ), "q.card_value" ) );
}

/** @brief Stage 2: the points of two to four cards of a real trick, estimated or exact.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeTrickTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const doko::Game   game  = doko::playBotGame( task.m_rules, rng.next() );
    const doko::TrickT trick = game.tricks()[ rng.below( static_cast<int>( game.tricks().size() ) ) ];
    std::vector<Card>  cards( trick.m_cards.begin(), trick.m_cards.end() );
    rng.shuffle( cards );
    cards.resize( std::clamp( rung.m_length, 2, 4 ) );
    task.m_steps.push_back( { cards } );
    const int sum = doko::points( cards );
    if ( rung.m_estimate )
    {
        task.m_type = TaskTypeE::TRICK_ESTIMATE;
        task.m_questions.push_back(
            choiceQuestion( 0, { "est.0", "est.1", "est.2", "est.3" }, estimateRange( sum ), "q.trick_estimate" ) );
    }
    else
    {
        task.m_type = TaskTypeE::TRICK_SUM;
        task.m_questions.push_back( numberQuestion( 0, sum, "q.trick_sum" ) );
    }
}

/** @brief Stages 3 to 5: tricks of a bot game, counted for one side.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeSequenceTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const doko::Game game   = doko::playBotGame( task.m_rules, rng.next() );
    const int        tricks = static_cast<int>( game.tricks().size() );
    const int        length = rung.m_length < 0 ? tricks : std::min( rung.m_length, tricks );
    task.m_tempoMs          = TempoMs[ std::clamp( rung.m_tempo, 0, 2 ) ];

    if ( task.m_type == TaskTypeE::RUNNING_SUM )
    {
        // All tricks are mine: a random choice of the game's tricks, in their order.
        std::vector<int> index( tricks );
        for ( int i = 0; i < tricks; ++i )
            index[ i ] = i;
        rng.shuffle( index );
        index.resize( length );
        std::sort( index.begin(), index.end() );
        for ( const int i : index )
        {
            StepT s     = trickStep( game.tricks()[ i ] );
            s.m_counted = true;
            task.m_steps.push_back( s );
        }
        task.m_countedSeats = { true, true, true, true };
        askRunning( task, rung.m_queryEvery, "q.running_sum", 0 );
        return;
    }
    if ( task.m_type == TaskTypeE::SIDE_SUM )
    {
        // We are seats 0 and 2; the side marker is the aid.
        task.m_countedSeats = { true, false, true, false };
        for ( int i = 0; i < length; ++i )
        {
            StepT s      = trickStep( game.tricks()[ i ] );
            s.m_counted  = task.m_countedSeats[ s.m_winner ];
            s.m_showSide = rung.m_aids > 0;
            task.m_steps.push_back( s );
        }
        askRunning( task, rung.m_queryEvery, "q.side_sum", 0 );
        return;
    }
    // WATCH_GAME: behind seat 0, the parties are known; count the other party.
    const doko::PartyE counted = doko::other( game.partyOf( 0 ) );
    task.m_counted             = static_cast<int>( counted );
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_countedSeats[ p ] = game.partyOf( p ) == counted;
    for ( int i = 0; i < length; ++i )
    {
        StepT s      = trickStep( game.tricks()[ i ] );
        s.m_counted  = task.m_countedSeats[ s.m_winner ];
        s.m_showSide = rung.m_aids > 0;
        task.m_steps.push_back( s );
    }
    askRunning( task, rung.m_queryEvery, "q.watch", task.m_counted );
}

/** @brief K1: the order of the trumps, who takes a trick, how many cards a group has.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeDeckTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_showTable = rung.m_aids > 0; // the trump order strip
    const int pick   = rng.below( 10 );
    if ( pick < 4 )
    {
        task.m_type                    = TaskTypeE::TRUMP_HIGHER;
        const std::vector<Card> trumps = doko::trumpOrder( doko::GameTypeE::NORMAL, task.m_rules );
        const int               a      = rng.below( static_cast<int>( trumps.size() ) );
        int                     b      = rng.below( static_cast<int>( trumps.size() ) - 1 );
        if ( b >= a )
            ++b;
        task.m_steps.push_back( { { trumps[ a ], trumps[ b ] } } );
        task.m_questions.push_back( choiceQuestion( 0, { doko::code( trumps[ a ] ), doko::code( trumps[ b ] ) },
                                                    a < b ? 0 : 1, "q.trump_higher" ) );
    }
    else if ( pick < 8 )
    {
        task.m_type                = TaskTypeE::WHO_TAKES;
        const doko::Game   game    = doko::playBotGame( task.m_rules, rng.next() );
        const doko::TrickT trick   = game.tricks()[ rng.below( static_cast<int>( game.tricks().size() ) ) ];
        StepT              s       = trickStep( trick );
        s.m_winner                 = -1; // the question is who takes it
        const int position         = doko::trickWinner( trick.m_cards, doko::GameTypeE::NORMAL, task.m_rules );
        std::vector<std::string> choices;
        for ( const Card &c : trick.m_cards )
            choices.push_back( doko::code( c ) );
        task.m_steps.push_back( s );
        task.m_questions.push_back( choiceQuestion( 0, choices, position, "q.who_takes" ) );
    }
    else
    {
        task.m_type     = TaskTypeE::GROUP_COUNT;
        const int group = rng.below( doko::TrumpGroup + 1 ) == doko::TrumpGroup ? doko::TrumpGroup
                                                                                : rng.below( 3 ); // Kreuz, Pik, Herz
        task.m_steps.push_back( {} );
        task.m_questions.push_back( numberQuestion(
            0, doko::groupSize( group, doko::GameTypeE::NORMAL, task.m_rules ), "q.group_count", group ) );
    }
}

/** @brief Stage 0: five cards, three tricks, then four tricks to add up.
 *  @param[in,out] task the task
 *  @param[in,out] rng random numbers
 */
void makePlacement( TaskT &task, doko::Rng &rng )
{
    for ( int i = 0; i < 5; ++i )
    {
        const Card c = randomCard( task.m_rules, rng );
        task.m_steps.push_back( { { c } } );
        task.m_questions.push_back( numberQuestion( i, doko::points( c ), "q.card_value" ) );
    }
    const doko::Game game = doko::playBotGame( task.m_rules, rng.next() );
    for ( int i = 0; i < 3; ++i )
    {
        const doko::TrickT &t = game.tricks()[ i * 2 ];
        StepT               s = trickStep( t );
        s.m_winner            = -1;
        task.m_steps.push_back( s );
        task.m_questions.push_back(
            numberQuestion( static_cast<int>( task.m_steps.size() ) - 1, t.points(), "q.trick_sum" ) );
    }
    int sum = 0;
    for ( int i = 0; i < 4; ++i )
    {
        StepT s     = trickStep( game.tricks()[ i * 2 + 1 ] );
        s.m_counted = true;
        sum += doko::points( s.m_cards );
        task.m_steps.push_back( s );
    }
    task.m_questions.push_back(
        numberQuestion( static_cast<int>( task.m_steps.size() ) - 1, sum, "q.running_sum" ) );
}

} // namespace

const std::vector<LessonT> &lessons()
{
    // PLAN 4 and 4a; the tests' numbers are the plan's starting values.
    static const std::vector<LessonT> all = {
        { "A0", TaskTypeE::PLACEMENT, { RungT() }, { 0, 1, 0, 0.0 }, {} },
        { "A1",
          TaskTypeE::CARD_VALUE,
          { { 1, 0, 2 }, { 1, 0, 1 }, { 1, 0, 0 }, { 2, 0, 0 } },
          { 3, 20, 19, 1.5 },
          {} },
        { "A2",
          TaskTypeE::TRICK_SUM,
          { { 2, 0, 0, 0, true }, { 2, 0, 0, 0, false }, { 3, 0, 0, 0, false }, { 4, 0, 0, 0, true },
            { 4, 0, 0, 0, false } },
          { 4, 20, 18, 4.0 },
          { "A1" } },
        { "A3",
          TaskTypeE::RUNNING_SUM,
          { { 2, 1 }, { 3, 1 }, { 4, 1 }, { 4, 2 }, { 6, 2 }, { 6, 0 }, { 8, 0 }, { -1, 0 } },
          { 7, 10, 8, 0.0 },
          { "A2" } },
        { "K1",
          TaskTypeE::WHO_TAKES,
          { { 1, 0, 1 }, { 1, 0, 0 } },
          { 1, 20, 19, 0.0 },
          {} },
        { "A4",
          TaskTypeE::SIDE_SUM,
          { { 4, 2, 1 }, { 6, 2, 1 }, { 6, 0, 1 }, { 6, 0, 0 }, { -1, 0, 0 } },
          { 4, 10, 8, 0.0 },
          { "A3", "K1" } },
        { "A5",
          TaskTypeE::WATCH_GAME,
          { { -1, 3, 1, 0 }, { -1, 0, 1, 0 }, { -1, 0, 1, 1 }, { -1, 0, 1, 2 } },
          { 2, 10, 8, 0.0 },
          { "A4" } },
    };
    return all;
}

const LessonT *findLesson( const std::string &id )
{
    for ( const LessonT &l : lessons() )
        if ( l.m_id == id )
            return &l;
    return nullptr;
}

int estimateRange( int points )
{
    int range = 0;
    for ( const int bound : EstimateBounds )
        range += points >= bound ? 1 : 0;
    return range;
}

TaskT makeTask( const LessonT &lesson, int rung, bool test, const RulesT &rules, std::uint64_t seed )
{
    TaskT task;
    task.m_type   = lesson.m_type;
    task.m_lesson = lesson.m_id;
    task.m_seed   = seed;
    task.m_rung   = std::clamp( rung, 0, static_cast<int>( lesson.m_rungs.size() ) - 1 );
    task.m_test   = test;
    task.m_rules  = rules;
    doko::Rng    rng( seed );
    const RungT &r = lesson.m_rungs[ task.m_rung ];
    switch ( lesson.m_type )
    {
    case TaskTypeE::CARD_VALUE:
    case TaskTypeE::CARD_COMPARE: makeCardTask( task, r, rng ); break;
    case TaskTypeE::TRICK_ESTIMATE:
    case TaskTypeE::TRICK_SUM: makeTrickTask( task, r, rng ); break;
    case TaskTypeE::RUNNING_SUM:
    case TaskTypeE::SIDE_SUM:
    case TaskTypeE::WATCH_GAME: makeSequenceTask( task, r, rng ); break;
    case TaskTypeE::TRUMP_HIGHER:
    case TaskTypeE::WHO_TAKES:
    case TaskTypeE::GROUP_COUNT: makeDeckTask( task, r, rng ); break;
    case TaskTypeE::PLACEMENT: makePlacement( task, rng ); break;
    }
    return task;
}

int placementResult( const TaskT &task, const std::vector<int> &answers, const std::vector<double> &seconds )
{
    if ( task.m_type != TaskTypeE::PLACEMENT || answers.size() < task.m_questions.size() )
        return 0;
    auto right = [&]( int i ) { return answers[ i ] == task.m_questions[ i ].m_answer; };
    // Cards: all five right and quick.
    double cardTime = 0.0;
    bool   cards    = true;
    for ( int i = 0; i < 5; ++i )
    {
        cards = cards && right( i );
        cardTime += i < static_cast<int>( seconds.size() ) ? seconds[ i ] : 99.0;
    }
    if ( !cards || cardTime / 5.0 > 2.0 )
        return 0;
    if ( !( right( 5 ) && right( 6 ) && right( 7 ) ) )
        return 1;
    return right( 8 ) ? 3 : 2;
}

} // namespace trainer
