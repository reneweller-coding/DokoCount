/** @file Lessons.cpp
 *  @brief The lessons, the shared pieces of the task makers, and the makers of A0 to A5 and K1 (E1 to E5 in
 *         LessonsBasics.cpp).
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include <algorithm>
#include <cmath>

namespace trainer
{

using doko::Card;
using doko::RulesT;

namespace
{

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
        Card a      = detail::randomCard( task.m_rules, rng );
        Card b      = detail::randomCard( task.m_rules, rng );
        while ( doko::points( a ) == doko::points( b ) )
            b = detail::randomCard( task.m_rules, rng );
        task.m_steps.push_back( { StepKindE::CARDS, { a, b } } );
        task.m_questions.push_back( detail::choiceQuestion(
            0, { doko::code( a ), doko::code( b ) }, doko::points( a ) > doko::points( b ) ? 0 : 1, "q.card_compare" ) );
        return;
    }
    task.m_type  = TaskTypeE::CARD_VALUE;
    const Card c = detail::randomCard( task.m_rules, rng );
    task.m_steps.push_back( { StepKindE::CARDS, { c } } );
    task.m_questions.push_back( detail::numberQuestion( 0, doko::points( c ), "q.card_value" ) );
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
    task.m_steps.push_back( { StepKindE::CARDS, cards } );
    const int sum = doko::points( cards );
    if ( rung.m_estimate )
    {
        task.m_type = TaskTypeE::TRICK_ESTIMATE;
        task.m_questions.push_back( detail::choiceQuestion( 0, { "est.0", "est.1", "est.2", "est.3" },
                                                            estimateRange( sum ), "q.trick_estimate" ) );
    }
    else
    {
        task.m_type = TaskTypeE::TRICK_SUM;
        task.m_questions.push_back( detail::numberQuestion( 0, sum, "q.trick_sum" ) );
    }
}

/** @brief Stages 3 to 5: tricks of a bot game, counted for one side.
 *  @param[in,out] task the task
 *  @param[in] rung the difficulty
 *  @param[in,out] rng random numbers
 */
void makeSequenceTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    const doko::Game game   = detail::botGame( task.m_rules, rng );
    const int        tricks = static_cast<int>( game.tricks().size() );
    const int        length = rung.m_length < 0 ? tricks : std::min( rung.m_length, tricks );
    task.m_tempoMs          = detail::TempoMs[ std::clamp( rung.m_tempo, 0, 3 ) ];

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
            StepT s     = detail::trickStep( game.tricks()[ i ] );
            s.m_counted = true;
            task.m_steps.push_back( s );
        }
        task.m_countedSeats = { true, true, true, true };
        detail::askRunning( task, rung.m_queryEvery, "q.running_sum", 0 );
        return;
    }
    if ( task.m_type == TaskTypeE::SIDE_SUM )
    {
        // We are seats 0 and 2; the side marker is the aid.
        task.m_countedSeats = { true, false, true, false };
        task.m_parties      = { 0, 1, 0, 1 };
        for ( int i = 0; i < length; ++i )
        {
            StepT s      = detail::trickStep( game.tricks()[ i ] );
            s.m_counted  = task.m_countedSeats[ s.m_winner ];
            s.m_showSide = rung.m_aids > 0;
            task.m_steps.push_back( s );
        }
        detail::askRunning( task, rung.m_queryEvery, "q.side_sum", 0 );
        return;
    }
    // WATCH_GAME: behind seat 0, the parties are known; count the other party.
    detail::setParties( task, game );
    const doko::PartyE counted = doko::other( game.partyOf( 0 ) );
    task.m_counted             = static_cast<int>( counted );
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_countedSeats[ p ] = game.partyOf( p ) == counted;
    for ( int i = 0; i < length; ++i )
    {
        StepT s      = detail::trickStep( game.tricks()[ i ] );
        s.m_counted  = task.m_countedSeats[ s.m_winner ];
        s.m_showSide = rung.m_aids > 0;
        task.m_steps.push_back( s );
    }
    detail::askRunning( task, rung.m_queryEvery, "q.watch", task.m_counted );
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
        task.m_steps.push_back( { StepKindE::CARDS, { trumps[ a ], trumps[ b ] } } );
        task.m_questions.push_back( detail::choiceQuestion(
            0, { doko::code( trumps[ a ] ), doko::code( trumps[ b ] ) }, a < b ? 0 : 1, "q.trump_higher" ) );
    }
    else if ( pick < 8 )
    {
        task.m_type              = TaskTypeE::WHO_TAKES;
        const doko::Game   game  = doko::playBotGame( task.m_rules, rng.next() );
        const doko::TrickT trick = game.tricks()[ rng.below( static_cast<int>( game.tricks().size() ) ) ];
        StepT              s     = detail::trickStep( trick );
        s.m_kind                 = StepKindE::CARDS; // shown in a row: the question is which card
        s.m_winner               = -1;
        // The game's own winner: it knows whether the Schweine were in force at that trick.
        int position = 0;
        for ( int i = 0; i < doko::PlayerCount; ++i )
            position = trick.playerAt( i ) == trick.m_winner ? i : position;
        std::vector<std::string> choices;
        for ( const Card &c : trick.m_cards )
            choices.push_back( doko::code( c ) );
        task.m_steps.push_back( s );
        task.m_questions.push_back( detail::choiceQuestion( 0, choices, position, "q.who_takes" ) );
    }
    else
    {
        task.m_type     = TaskTypeE::GROUP_COUNT;
        const int group = rng.below( doko::TrumpGroup + 1 ) == doko::TrumpGroup ? doko::TrumpGroup : rng.below( 3 );
        task.m_steps.push_back( {} );
        task.m_questions.push_back( detail::numberQuestion(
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
        const Card c = detail::randomCard( task.m_rules, rng );
        task.m_steps.push_back( { StepKindE::CARDS, { c } } );
        task.m_questions.push_back( detail::numberQuestion( i, doko::points( c ), "q.card_value" ) );
    }
    const doko::Game game = doko::playBotGame( task.m_rules, rng.next() );
    for ( int i = 0; i < 3; ++i )
    {
        const doko::TrickT &t = game.tricks()[ i * 2 ];
        StepT               s = detail::trickStep( t );
        s.m_kind              = StepKindE::CARDS;
        s.m_winner            = -1;
        task.m_steps.push_back( s );
        task.m_questions.push_back(
            detail::numberQuestion( static_cast<int>( task.m_steps.size() ) - 1, t.points(), "q.trick_sum" ) );
    }
    int sum = 0;
    for ( int i = 0; i < 4; ++i )
    {
        StepT s     = detail::trickStep( game.tricks()[ i * 2 + 1 ] );
        s.m_counted = true;
        sum += doko::points( s.m_cards );
        task.m_steps.push_back( s );
    }
    task.m_questions.push_back(
        detail::numberQuestion( static_cast<int>( task.m_steps.size() ) - 1, sum, "q.placement_sum" ) );
}

} // namespace

namespace detail
{

Card randomCard( const RulesT &rules, doko::Rng &rng )
{
    const std::vector<Card> deck = doko::makeDeck( rules.m_nines );
    return deck[ rng.below( static_cast<int>( deck.size() ) ) ];
}

void askRunning( TaskT &task, int queryEvery, const char *prompt, int param, int first )
{
    int       sum  = 0;
    const int last = static_cast<int>( task.m_steps.size() ) - 1;
    for ( int i = first; i <= last; ++i )
    {
        const StepT &s = task.m_steps[ i ];
        if ( s.m_counted )
            sum += doko::points( s.m_cards );
        if ( i == last || ( queryEvery > 0 && ( i - first + 1 ) % queryEvery == 0 ) )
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

StepT trickStep( const doko::TrickT &trick )
{
    StepT s;
    s.m_kind = StepKindE::TRICK;
    s.m_cards.assign( trick.m_cards.begin(), trick.m_cards.end() );
    s.m_leader = trick.m_leader;
    s.m_winner = trick.m_winner;
    return s;
}

StepT handStep( const std::vector<doko::Card> &cards )
{
    StepT s;
    s.m_kind  = StepKindE::HAND;
    s.m_cards = cards;
    return s;
}

StepT situationStep( const std::string &text, const std::vector<std::string> &args,
                     const std::vector<doko::Card> &cards )
{
    StepT s;
    s.m_kind  = StepKindE::SITUATION;
    s.m_text  = text;
    s.m_args  = args;
    s.m_cards = cards;
    return s;
}

QuestionT numberQuestion( int after, int answer, const char *prompt, int param )
{
    QuestionT q;
    q.m_afterStep = after;
    q.m_answer    = answer;
    q.m_prompt    = prompt;
    q.m_param     = param;
    return q;
}

QuestionT choiceQuestion( int after, std::vector<std::string> choices, int answer, const char *prompt, int param )
{
    QuestionT q;
    q.m_afterStep = after;
    q.m_kind      = AnswerE::CHOICE;
    q.m_choices   = std::move( choices );
    q.m_answer    = answer;
    q.m_prompt    = prompt;
    q.m_param     = param;
    return q;
}

QuestionT yesNo( int after, bool yes, const char *prompt, int param )
{
    return choiceQuestion( after, { "ui.no", "ui.yes" }, yes ? 1 : 0, prompt, param );
}

doko::Game botGame( const RulesT &rules, doko::Rng &rng, bool normal, double soloChance )
{
    for ( ;; )
    {
        const std::uint64_t seed = rng.next();
        if ( soloChance > 0.0 && rng.chance( soloChance ) )
        {
            doko::Rng  deal( seed );
            const auto hands   = doko::dealHands( rules, deal );
            const int  soloist = rng.below( doko::PlayerCount );
            static const doko::GameTypeE kinds[] = { doko::GameTypeE::SOLO_CLUBS, doko::GameTypeE::SOLO_HEARTS,
                                                     doko::GameTypeE::SOLO_DIAMONDS, doko::GameTypeE::SOLO_QUEENS,
                                                     doko::GameTypeE::SOLO_JACKS };
            doko::Game game = doko::Game::solo( rules, hands, static_cast<int>( seed % doko::PlayerCount ), soloist,
                                                kinds[ rng.below( 5 ) ] );
            while ( !game.isOver() )
                game.play( doko::botCard( game, doko::BotStyleT(), deal ) );
            return game;
        }
        doko::Game game = doko::playBotGame( rules, seed );
        if ( !normal || game.contract() == doko::ContractE::NORMAL )
            return game;
    }
}

doko::Game replayPrefix( const doko::Game &game, int tricks )
{
    const std::array<std::vector<Card>, doko::PlayerCount> hands = { game.dealt( 0 ), game.dealt( 1 ), game.dealt( 2 ),
                                                                     game.dealt( 3 ) };
    const int  leader = game.tricks().empty() ? game.current().m_leader : game.tricks()[ 0 ].m_leader;
    const Card queen  = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    // A solo stays a solo; a wedding (both Kreuz-Damen in one hand) is dealt again as one and settles the same way.
    const bool bride = game.declarer() >= 0 &&
                       std::count( hands[ game.declarer() ].begin(), hands[ game.declarer() ].end(), queen ) == 2;
    doko::Game copy = game.contract() == doko::ContractE::SOLO && !bride
                          ? doko::Game::solo( game.rules(), hands, leader, game.declarer(), game.type() )
                          : doko::Game( game.rules(), hands, leader, game.contract() == doko::ContractE::SILENT_WEDDING );
    size_t event = 0;
    for ( int t = 0; t < tricks && t < static_cast<int>( game.tricks().size() ); ++t )
    {
        const doko::TrickT &trick = game.tricks()[ t ];
        for ( int i = 0; i < doko::PlayerCount; ++i )
        {
            const auto &events = game.callEvents();
            while ( event < events.size() && events[ event ].m_trick == t &&
                    static_cast<int>( copy.hand( events[ event ].m_player ).size() ) ==
                        events[ event ].m_cardsInHand )
            {
                const doko::CallEventT &e = events[ event++ ];
                copy.call( e.m_player, e.m_level );
            }
            copy.play( trick.m_cards[ i ] );
        }
    }
    return copy;
}

void setParties( TaskT &task, const doko::Game &game )
{
    for ( int p = 0; p < doko::PlayerCount; ++p )
        task.m_parties[ p ] = static_cast<int>( game.partyOf( p ) );
}

std::uint64_t normalDeal( const RulesT &rules, doko::Rng &rng )
{
    const Card queen = { doko::SuitE::CLUBS, doko::RankE::QUEEN };
    for ( ;; )
    {
        const std::uint64_t seed = rng.next();
        doko::Rng           deal( seed );
        const auto          hands = doko::dealHands( rules, deal );
        bool                ok    = true;
        for ( const auto &h : hands )
            ok = ok && std::count( h.begin(), h.end(), queen ) < 2;
        if ( ok )
            return seed;
    }
}

} // namespace detail

bool isRight( const QuestionT &question, int given )
{
    if ( question.m_kind == AnswerE::GRID )
    {
        // Copies of a card are alike: count the marks per card, not which copy was marked.
        for ( size_t i = 0; i < question.m_choices.size(); ++i )
        {
            int want = 0;
            int got  = 0;
            for ( size_t j = 0; j < question.m_choices.size(); ++j )
                if ( question.m_choices[ j ] == question.m_choices[ i ] )
                {
                    want += ( question.m_answer >> j ) & 1;
                    got += ( given >> j ) & 1;
                }
            if ( want != got )
                return false;
        }
        return true;
    }
    switch ( question.m_grade )
    {
    case GradeE::EXACT: return given == question.m_answer;
    case GradeE::TOLERANCE: return std::abs( given - question.m_answer ) <= question.m_tolerance;
    case GradeE::BET: return question.m_answer >= 3 ? given >= 3 : given <= 1;
    case GradeE::SET: return given >= 0 && given < 31 && ( ( question.m_answer >> given ) & 1 ) != 0;
    }
    return false;
}

double betScore( int choice, bool re )
{
    static const double chance[ 5 ] = { 0.05, 0.25, 0.5, 0.75, 0.95 };
    const double        p           = chance[ std::clamp( choice, 0, 4 ) ];
    const double        truth       = re ? 1.0 : 0.0;
    return 1.0 - ( p - truth ) * ( p - truth );
}

int bitCount( int mask )
{
    int n = 0;
    for ( unsigned m = static_cast<unsigned>( mask ); m; m &= m - 1 )
        ++n;
    return n;
}

const std::vector<LessonT> &lessons()
{
    using T = TaskTypeE;
    // PLAN 4, 4a, 4b and 4c; the tests' numbers are the plan's starting values.
    static const std::vector<LessonT> all = {
        // Doppelkopf von null (docs/PLAN_1.4.md section 7, I1): for who does not know the game yet. Nothing else
        // needs it; m_variant says which kind of question (LessonsBasics.cpp).
        // E1: the cards' names, trump or plain with the trumps' order shown, the higher card with it, both mixed.
        { "E1",
          T::BASICS,
          { { 1, 0, 0, 0, false, 1 }, { 1, 0, 1, 0, false, 2 }, { 1, 0, 1, 0, false, 3 }, { 1, 0, 0, 0, false, 4 } },
          { 3, 10, 9, 0.0 },
          {},
          'E',
          12 },
        // E2: what a card led asks for, then the cards that may be played: five of the hand, the whole hand.
        { "E2",
          T::BASICS,
          { { 1, 0, 0, 0, false, 5 }, { 5, 0, 0, 0, false, 6 }, { 12, 0, 0, 0, false, 6 } },
          { 2, 10, 9, 0.0 },
          { "E1" },
          'E',
          12 },
        // E3: who takes the trick: all follow, trumped or thrown off, mixed with the same card twice.
        { "E3",
          T::BASICS,
          { { 1, 0, 0, 0, false, 7 }, { 1, 0, 0, 0, false, 8 }, { 1, 0, 0, 0, false, 9 } },
          { 2, 10, 9, 0.0 },
          { "E2" },
          'E',
          12 },
        // E4: the own party from the hand, the partner after one to three tricks, both mixed.
        { "E4",
          T::BASICS,
          { { 1, 0, 0, 0, false, 10 }, { 3, 0, 0, 0, false, 11 }, { 3, 0, 0, 0, false, 12 } },
          { 2, 10, 8, 0.0 },
          { "E3" },
          'E',
          12 },
        // E5: a first game with open cards, with the cards that may be played said, then without; one game a step.
        { "E5", T::PLAY, { { -1, 0, 1, 0, false, 20 }, { -1, 0, 0, 0, false, 20 } }, { 1, 1, 1, 0.0 }, { "E4" }, 'E', 3,
          false, "", "", 1 },

        // The Augen course.
        { "A0", T::PLACEMENT, { RungT() }, { 0, 1, 0, 0.0 }, {}, 'A', 1 },
        { "A1", T::CARD_VALUE, { { 1, 0, 2 }, { 1, 0, 1 }, { 1, 0, 0 }, { 2, 0, 0 } }, { 3, 20, 19, 1.5 }, {}, 'A', 12 },
        { "A2",
          T::TRICK_SUM,
          { { 2, 0, 0, 0, true }, { 2 }, { 3 }, { 4, 0, 0, 0, true }, { 4 } },
          { 4, 20, 18, 4.0 },
          { "A1" },
          'A',
          12 },
        { "A3",
          T::RUNNING_SUM,
          { { 2, 1 }, { 3, 1 }, { 4, 1 }, { 4, 2 }, { 6, 2 }, { 6, 0 }, { 8, 0 }, { -1, 0 } },
          { 7, 10, 8, 0.0 },
          { "A2" },
          'A',
          6 },
        { "A4",
          T::SIDE_SUM,
          { { 4, 2, 1 }, { 6, 2, 1 }, { 6, 0, 1 }, { 6, 0, 0 }, { -1, 0, 0 } },
          { 4, 10, 8, 0.0 },
          { "A3", "K1" },
          'A',
          6 },
        { "A5",
          T::WATCH_GAME,
          { { -1, 3, 1, 1 }, { -1, 0, 1, 1 }, { -1, 0, 1, 2 }, { -1, 0, 1, 3 } },
          { 2, 10, 8, 0.0 },
          { "A4" },
          'A',
          4 },
        { "A6",
          T::DECISION,
          { { 4, 0, 1, 0, false, 0 }, { 6, 0, 0, 0, false, 1 }, { 6, 0, 0, 0, false, 2 }, { 6, 0, 0, 0, false, 3 } },
          { 3, 20, 17, 0.0 },
          { "A5" },
          'A',
          10 },
        { "A7",
          T::PLAY,
          { { -1, 0, 2, 0, false, 0, 5 }, { -1, 0, 1, 0, false, 0, 5 }, { -1, 0, 0, 0, false, 0, 5 },
            { -1, 0, 0, 0, false, 0, 0 } },
          { 3, 10, 8, 0.0 },
          { "A6" },
          'A',
          2 },
        { "A8",
          T::WATCH_GAME,
          { { -1, 0, 1, 1, false, 1 }, { -1, 0, 1, 1, false, 2 }, { -1, 0, 1, 1, false, 3 },
            { -1, 0, 1, 1, false, 4 }, { -1, 0, 0, 1, false, 4 }, { -1, 0, 0, 1, false, 99 } },
          { 4, 10, 7, 0.0 },
          { "A7" },
          'A',
          4 },
        { "A9",
          T::WATCH_GAME,
          { { -1, 0, 1, 1, false, 100 }, { -1, 0, 0, 1, false, 100 }, { -1, 0, 0, 2, false, 100 },
            { -1, 0, 0, 3, false, 100 } },
          { 2, 10, 7, 0.0 },
          { "A8" },
          'A',
          4 },
        { "A10", T::WATCH_GAME, { { -1, 0, 0, 2, false, 101 } }, { 0, 24, 20, 0.0 }, { "A9" }, 'A', 24, true },
        // Am lauten Tisch: counting while the others talk; the talk grows from harmless to numbers and questions.
        { "A11",
          T::WATCH_GAME,
          { { 4, 0, 1, 0, false, 0, 0, 1 }, { 6, 0, 1, 0, false, 0, 0, 2 }, { 6, 0, 0, 0, false, 0, 0, 3 },
            { -1, 0, 0, 0, false, 0, 0, 3 }, { -1, 0, 0, 1, false, 0, 0, 3 } },
          { 3, 6, 5, 0.0 },
          { "A5" },
          'A',
          4 },

        // The Karten course.
        { "K1", T::WHO_TAKES, { { 1, 0, 1 }, { 1, 0, 0 } }, { 1, 20, 19, 0.0 }, {}, 'K', 12 },
        { "K2",
          T::CARD_TRACK,
          { { 3, 0, 1, 0, false, 2 }, { 5, 0, 0, 0, false, 2 }, { 7, 0, 0, 0, false, 2 } },
          { 2, 10, 9, 0.0 },
          { "K1" },
          'K',
          8 },
        { "K3",
          T::CARD_TRACK,
          { { 3, 0, 1, 0, false, 3 }, { 5, 0, 0, 0, false, 3 }, { 5, 0, 0, 0, true, 3 }, { 7, 0, 0, 0, true, 3 } },
          { 3, 10, 8, 0.0 },
          { "K2" },
          'K',
          8 },
        { "K4",
          T::CARD_TRACK,
          { { 4, 0, 0, 0, false, 4 }, { 6, 0, 0, 0, false, 4 }, { 8, 0, 0, 0, false, 4 } },
          { 2, 20, 17, 0.0 },
          { "K3" },
          'K',
          10 },
        { "K5",
          T::CARD_TRACK,
          { { 4, 0, 0, 0, false, 5 }, { 6, 0, 0, 0, false, 5 }, { 6, 0, 0, 0, true, 5 }, { 8, 0, 0, 0, true, 5 } },
          { 3, 10, 8, 0.0 },
          { "K4" },
          'K',
          8 },
        { "K6",
          T::CARD_TRACK,
          { { 3, 0, 1, 0, false, 6 }, { 5, 0, 0, 0, false, 6 }, { 7, 0, 0, 0, false, 6 } },
          { 2, 10, 8, 0.0 },
          { "K5" },
          'K',
          8 },
        { "K7",
          T::CARD_TRACK,
          { { 3, 0, 0, 0, false, 7 }, { 5, 0, 0, 0, false, 7 }, { 7, 0, 0, 0, false, 7 } },
          { 2, 20, 17, 0.0 },
          { "K6" },
          'K',
          10 },
        { "K8", T::PLAY, { { -1, 0, 1, 0, false, 8 }, { -1, 0, 0, 0, false, 8 } }, { 1, 10, 7, 0.0 }, { "A7", "K6" }, 'K', 2 },
        // Läuft die Farbe? First run with the count as a help, first run, second run, voids shown (up to 5 tricks).
        { "K9",
          T::SUIT_RUN,
          { { 1, 0, 1, 0, false, 1 }, { 1, 0, 0, 0, false, 1 }, { 4, 0, 0, 0, false, 2 }, { 5, 0, 0, 0, false, 3 } },
          { 3, 10, 8, 0.0 },
          { "K7" },
          'K',
          8 },

        // Partner finden.
        { "P1",
          T::PARTY_SIGNS,
          { { 2, 0, 0, 0, false, 1 }, { 3, 0, 0, 0, false, 1 }, { 4, 0, 0, 0, false, 1 } },
          { 2, 20, 19, 0.0 },
          { "A5" },
          'P',
          10 },
        { "P2", T::PARTY_SIGNS, { { 4, 0, 1, 0, false, 2 }, { 4, 0, 0, 0, false, 2 } }, { 1, 20, 17, 0.0 }, { "P1" }, 'P', 10 },
        { "P3", T::PARTY_SIGNS, { { 4, 0, 1, 0, false, 3 }, { 4, 0, 0, 0, false, 3 } }, { 1, 20, 17, 0.0 }, { "P2" }, 'P', 10 },
        { "P4", T::PARTY_BETS, { { 4, 0, 1 }, { 6, 0, 0 }, { -1, 0, 0 } }, { 2, 10, 8, 0.0 }, { "P3" }, 'P', 4 },
        { "P5", T::PLAY, { { -1, 0, 0, 0, false, 5 } }, { 0, 10, 8, 0.0 }, { "P4", "A7" }, 'P', 2 },
        // Signals after the DDV's usual conventions (Konventionen V. 10/09/17).
        { "P6", T::PARTY_SIGNS, { { 3, 0, 1, 0, false, 6 }, { 3, 0, 0, 0, false, 6 } }, { 1, 10, 9, 0.0 }, { "P3" }, 'P', 8 },
        { "P7", T::PARTY_SIGNS, { { 4, 0, 1, 0, false, 7 }, { 4, 0, 0, 0, false, 7 } }, { 1, 10, 8, 0.0 }, { "P6" }, 'P', 8 },
        { "P8", T::PARTY_SIGNS, { { 4, 0, 0, 0, false, 8 } }, { 0, 12, 10, 0.0 }, { "P7" }, 'P', 10 },

        // Blatt einschätzen.
        { "B1", T::HAND_JUDGE, { { 1, 0, 1, 0, false, 1 }, { 1, 0, 0, 0, false, 1 } }, { 1, 20, 19, 25.0 }, { "K1" }, 'B', 10 },
        { "B2", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 2, 1 } }, { 0, 20, 16, 0.0 }, { "B1" }, 'B', 10 },
        { "B3", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 3, 1 } }, { 0, 20, 17, 0.0 }, { "B2" }, 'B', 10 },
        { "B4", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 4 } }, { 0, 20, 17, 0.0 }, { "B3" }, 'B', 10 },
        { "B5", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 5 } }, { 0, 20, 16, 0.0 }, { "B4" }, 'B', 10 },
        { "B6", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 6 } }, { 0, 20, 16, 0.0 }, { "B5" }, 'B', 10 },
        { "B7", T::HAND_JUDGE, { { 1, 0, 0, 0, false, 7 } }, { 0, 16, 12, 0.0 }, { "B6" }, 'B', 8 },
        // Ansage-Trainer: nothing, Re/Kontra or with keine 90; m_tolerance is the margin in tenths of a game point.
        { "B8",
          T::HAND_JUDGE,
          { { 1, 0, 1, 0, false, 8, 6 }, { 1, 0, 0, 0, false, 8, 6 }, { 1, 0, 0, 0, false, 8, 3 } },
          { 2, 16, 13, 0.0 },
          { "B5" },
          'B',
          8 },
        // Ansagen im Spiel: after one trick, after one to three; m_tolerance the margin in tenths of a game point.
        { "B9",
          T::HAND_JUDGE,
          { { 1, 0, 0, 0, false, 9, 6 }, { 3, 0, 0, 0, false, 9, 6 }, { 3, 0, 0, 0, false, 9, 4 } },
          { 2, 10, 8, 0.0 },
          { "B8" },
          'B',
          8 },

        // Spielführung (PLAN 10, 13): opens after K7. m_variant the lesson, m_length where the player sits (S1) or
        // the tricks left (S2), m_estimate the hands hidden (S2), m_tolerance the margin (S1: Augen, the strong
        // bot's utility of 40 a game point; S2 hidden and S3: tenths of a game point).
        { "S1",
          T::CARD_PLAY,
          { { 0, 0, 1, 0, false, 1, 12 },
            { 0, 0, 0, 0, false, 1, 12 },
            { 1, 0, 0, 0, false, 1, 10 },
            { 2, 0, 0, 0, false, 1, 10 } },
          { 3, 10, 8, 0.0 },
          { "K7" },
          'S',
          8 },
        { "S2",
          T::CARD_PLAY,
          { { 2, 0, 0, 0, false, 2 }, { 3, 0, 0, 0, false, 2 }, { 3, 0, 0, 0, true, 2, 4 } },
          { 2, 10, 8, 0.0 },
          { "S1" },
          'S',
          8 },
        { "S3",
          T::CARD_PLAY,
          { { 1, 0, 1, 0, false, 3, 10 }, { 1, 0, 0, 0, false, 3, 10 }, { 1, 0, 0, 0, false, 3, 6 } },
          { 2, 10, 8, 0.0 },
          { "S1" },
          'S',
          8 },
        // S4: on lead early, later, either; S5: against a solo, adding to a trick, leading, either.
        { "S4",
          T::CARD_PLAY,
          { { 0, 0, 0, 0, false, 4, 10 }, { 1, 0, 0, 0, false, 4, 10 }, { 2, 0, 0, 0, false, 4, 10 } },
          { 2, 10, 8, 0.0 },
          { "S1" },
          'S',
          8 },
        { "S5",
          T::CARD_PLAY,
          { { 0, 0, 0, 0, false, 5, 10 }, { 1, 0, 0, 0, false, 5, 10 }, { 2, 0, 0, 0, false, 5, 10 } },
          { 2, 10, 8, 0.0 },
          { "S3" },
          'S',
          8 },
        // S6: discarding, seat 0 last, not last, either.
        { "S6",
          T::CARD_PLAY,
          { { 0, 0, 0, 0, false, 6, 10 }, { 1, 0, 0, 0, false, 6, 10 }, { 2, 0, 0, 0, false, 6, 10 } },
          { 2, 10, 8, 0.0 },
          { "S4" },
          'S',
          8 },
        // S7 Hochzeit: m_length the part (0 Hochzeit or Solo, 1 as Hochzeiter on lead, 2 as possible partner, 3 any).
        { "S7",
          T::CARD_PLAY,
          { { 0, 0, 0, 0, false, 7, 10 }, { 1, 0, 0, 0, false, 7, 10 }, { 2, 0, 0, 0, false, 7, 10 }, { 3, 0, 0, 0, false, 7, 10 } },
          { 3, 10, 8, 0.0 },
          { "S4" },
          'S',
          8 },

        // The memory techniques: the base lesson's tasks with a widget that is first worked by hand, then fades.
        { "T7", T::RUNNING_SUM, { { 4, 1, 2 }, { 6, 0, 0 } }, { 1, 6, 5, 0.0 }, { "A2" }, 'T', 6, false, "ausloeser", "A3" },
        { "T4", T::RUNNING_SUM, { { 4, 0, 2 }, { 6, 0, 1 }, { 6, 0, 0 } }, { 2, 10, 8, 0.0 }, { "A3" }, 'T', 6, false, "waage", "A3" },
        { "T8", T::WATCH_GAME, { { -1, 0, 2, 1, false, 100 }, { -1, 0, 1, 1, false, 100 }, { -1, 0, 0, 1, false, 100 } }, { 2, 6, 5, 0.0 }, { "A8" }, 'T', 4, false, "kassensturz", "A9" },
        { "T6", T::WATCH_GAME, { { 6, 0, 2, 1 }, { -1, 0, 1, 1 }, { -1, 0, 0, 1 } }, { 2, 6, 5, 0.0 }, { "A5" }, 'T', 4, false, "nachlese", "A5" },
        { "T1", T::CARD_TRACK, { { 4, 0, 2, 0, true, 5 }, { 6, 0, 1, 0, true, 5 }, { 6, 0, 0, 0, true, 5 } }, { 2, 10, 8, 0.0 }, { "K4" }, 'T', 8, false, "zaehlwerk", "K5" },
        { "T2", T::CARD_TRACK, { { 4, 0, 2, 0, true, 3 }, { 6, 0, 1, 0, true, 3 }, { 6, 0, 0, 0, true, 3 } }, { 2, 10, 8, 0.0 }, { "K2" }, 'T', 8, false, "fehlt", "K3" },
        { "T5", T::CARD_TRACK, { { 4, 0, 2, 0, false, 2 }, { 6, 0, 1, 0, false, 2 }, { 6, 0, 0, 0, false, 2 } }, { 2, 10, 8, 0.0 }, { "K1" }, 'T', 8, false, "porzellan", "K2" },
        { "T3", T::PLAY, { { -1, 0, 2, 0, false, 8 }, { -1, 0, 0, 0, false, 8 } }, { 1, 4, 3, 0.0 }, { "A7", "K6" }, 'T', 2, false, "umstecken", "K8" },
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
    task.m_widget = lesson.m_widget;
    doko::Rng    rng( seed );
    const RungT &r = lesson.m_rungs[ task.m_rung ];
    task.m_aids    = r.m_aids;
    // A technique uses its base lesson's maker; its own ladder sets the widget's level.
    const std::string base = lesson.m_base.empty() ? lesson.m_id : lesson.m_base;
    switch ( lesson.m_type )
    {
    case TaskTypeE::CARD_VALUE:
    case TaskTypeE::CARD_COMPARE: makeCardTask( task, r, rng ); break;
    case TaskTypeE::TRICK_ESTIMATE:
    case TaskTypeE::TRICK_SUM: makeTrickTask( task, r, rng ); break;
    case TaskTypeE::RUNNING_SUM:
    case TaskTypeE::SIDE_SUM: makeSequenceTask( task, r, rng ); break;
    case TaskTypeE::WATCH_GAME:
        if ( base == "A5" && lesson.m_widget.empty() )
            makeSequenceTask( task, r, rng );
        else
            detail::makeCountTask( task, r, rng );
        break;
    case TaskTypeE::TRUMP_HIGHER:
    case TaskTypeE::WHO_TAKES:
    case TaskTypeE::GROUP_COUNT: makeDeckTask( task, r, rng ); break;
    case TaskTypeE::PLACEMENT: makePlacement( task, rng ); break;
    case TaskTypeE::DECISION: detail::makeCountTask( task, r, rng ); break;
    case TaskTypeE::PLAY:
        if ( lesson.m_course == 'E' )
            detail::makeOpenGame( task, r, rng );
        else
            detail::makeCountTask( task, r, rng );
        break;
    case TaskTypeE::BASICS: detail::makeBasicsTask( task, r, rng ); break;
    case TaskTypeE::CARD_TRACK: detail::makeCardTrackTask( task, r, rng ); break;
    case TaskTypeE::PARTY_SIGNS:
    case TaskTypeE::PARTY_BETS: detail::makePartyTask( task, r, rng ); break;
    case TaskTypeE::HAND_JUDGE: detail::makeHandTask( task, r, rng ); break;
    case TaskTypeE::SUIT_RUN: detail::makeSuitRunTask( task, r, rng ); break;
    case TaskTypeE::CARD_PLAY: detail::makePlayTask( task, r, rng ); break;
    }
    if ( lesson.m_type == TaskTypeE::PLAY && lesson.m_id == "P5" )
        task.m_passShare = 0.7;
    if ( r.m_talk > 0 )
        detail::addTalk( task, r.m_talk, rng );
    return task;
}

double placementCardTime( const TaskT &task, const std::vector<double> &seconds )
{
    if ( task.m_type != TaskTypeE::PLACEMENT )
        return 0.0;
    double sum = 0.0;
    for ( int i = 0; i < 5; ++i )
        sum += i < static_cast<int>( seconds.size() ) ? seconds[ i ] : 99.0;
    return sum / 5.0;
}

int placementResult( const TaskT &task, const std::vector<int> &answers, const std::vector<double> &seconds )
{
    if ( task.m_type != TaskTypeE::PLACEMENT || answers.size() < task.m_questions.size() )
        return 0;
    auto right = [&]( int i ) { return answers[ i ] == task.m_questions[ i ].m_answer; };
    // Cards: all five right and quick, reading the question included (the question says so).
    bool cards = true;
    for ( int i = 0; i < 5; ++i )
        cards = cards && right( i );
    if ( !cards || placementCardTime( task, seconds ) > PlacementSeconds )
        return 0;
    if ( !( right( 5 ) && right( 6 ) && right( 7 ) ) )
        return 1;
    return right( 8 ) ? 3 : 2;
}

std::vector<TaskT> makeProbe( const RulesT &rules, std::uint64_t seed )
{
    std::vector<TaskT> tasks;
    const LessonT     *watch = findLesson( "A9" );
    const LessonT     *play  = findLesson( "A7" );
    for ( int i = 0; i < 3; ++i )
    {
        TaskT t    = makeTask( *watch, 1, false, rules, seed + i );
        t.m_lesson = "probe";
        // Only the other party's points, as in the success measure of PLAN 1.
        t.m_questions.erase( t.m_questions.begin(), t.m_questions.end() - 1 );
        tasks.push_back( t );
    }
    for ( int i = 0; i < 3; ++i )
    {
        TaskT t    = makeTask( *play, 3, false, rules, seed + 10 + i );
        t.m_lesson = "probe";
        tasks.push_back( t );
    }
    return tasks;
}

TaskT makeDailyGame( const RulesT &rules, int day )
{
    TaskT t    = makeTask( *findLesson( "A9" ), 2, false, rules, 0xD0C0ull * 1000003ull + static_cast<std::uint64_t>( day ) );
    t.m_lesson = "daily";
    return t;
}

} // namespace trainer
