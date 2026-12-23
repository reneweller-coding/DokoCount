/** @file Puzzle.cpp
 *  @brief The puzzle of the day (see Puzzle.h).
 *  @author DokoCount
 */
#include "trainer_core/Puzzle.h"

#include "doko_core/Strong.h"
#include "trainer_core/Generators.h"

#include <algorithm>
#include <limits>
#include <optional>

namespace trainer
{

namespace
{

using doko::Card;
using doko::Game;

constexpr int GamesAtMost = 1500; ///< bot games looked through for a day's puzzle before the wishes are lowered

/** @brief The different cards that may be played.
 *  @param[in] game the position
 *  @return them, sorted as the hand is shown
 */
std::vector<Card> distinct( const Game &game )
{
    std::vector<Card> out;
    for ( const Card &c : game.legal() )
        if ( std::find( out.begin(), out.end(), c ) == out.end() )
            out.push_back( c );
    detail::sortForShow( out, game );
    return out;
}

/** @brief What each card is worth to a party, with best play afterwards.
 *  @param[in] game the position
 *  @param[in] cards the cards
 *  @param[in] party the party
 *  @return the values (solveEndgameScore), in the order of the cards
 */
std::vector<int> worth( const Game &game, const std::vector<Card> &cards, doko::PartyE party )
{
    std::vector<int> out;
    for ( const Card &c : cards )
    {
        Game next = game;
        next.play( c );
        out.push_back( doko::solveEndgameScore( next, party ) );
    }
    return out;
}

/** @brief Whether a card's value keeps the best result: the game points count, not a few Augen more.
 *  @param[in] value the card's value
 *  @param[in] best the best value
 *  @return true when it does
 */
bool keeps( int value, int best )
{
    return puzzlePoints( value ) == puzzlePoints( best );
}

/** @brief Plays the others' best answers, and the player's own card where he has no choice, until he has to choose
 *         between cards that differ, or the game is over.
 *  @param[in,out] game the position
 */
void answerOn( Game &game )
{
    while ( !game.isOver() )
    {
        const std::vector<Card> cards = distinct( game );
        const doko::PartyE      mover = game.partyOf( game.toPlay() );
        const std::vector<int>  value = worth( game, cards, mover );
        const auto              best  = std::max_element( value.begin(), value.end() );
        if ( game.toPlay() == 0 )
            for ( const int v : value )
                if ( !keeps( v, *best ) )
                    return;
        game.play( cards[ best - value.begin() ] );
    }
}

/** @brief A position of a bot game before the player's card in one of its last tricks.
 *  @param[in] game the finished game
 *  @param[in] left the tricks left
 *  @return the position, the player to play
 */
Game moment( const Game &game, int left )
{
    const int           k = game.rules().trickCount() - left;
    const doko::TrickT &t = game.tricks()[ k ];
    Game                g = detail::replayPrefix( game, k );
    for ( int i = 0; ( t.m_leader + i ) % doko::PlayerCount != 0; ++i )
        g.play( t.m_cards[ i ] );
    return g;
}

} // namespace

int puzzlePoints( int value )
{
    // Rounded towards minus infinity: the Augen (0 to 240) sit on top of the points.
    int points = value / doko::EndgameScoreUnit;
    return value < points * doko::EndgameScoreUnit ? points - 1 : points;
}

int puzzleDepth( doko::Game game )
{
    int depth = 0;
    while ( true )
    {
        answerOn( game );
        if ( game.isOver() )
            return depth;
        ++depth;
        const std::vector<Card> cards = distinct( game );
        const std::vector<int>  value = worth( game, cards, game.partyOf( 0 ) );
        game.play( cards[ std::max_element( value.begin(), value.end() ) - value.begin() ] );
    }
}

PuzzleT makePuzzle( int day )
{
    // Monday to Wednesday the last three tricks, then the last four; the weekend asks for one decision more.
    const int          weekday = ( day + 3 ) % 7; // day 0 (1.1.1970) was a Thursday
    const int          left    = weekday < 3 ? 3 : 4;
    const int          deep    = weekday < 5 ? 2 : 3;
    const doko::RulesT rules; // the same for everybody: the preset, not the player's settings
    doko::Rng          rng( 0x7A3Dull * 1000003ull + static_cast<std::uint64_t>( day ) );
    std::optional<PuzzleT> spare;
    for ( int tries = 0; tries < GamesAtMost || !spare; ++tries )
    {
        const Game game = detail::botGame( rules, rng );
        if ( game.swinesSeat() >= 0 || game.contract() != doko::ContractE::NORMAL )
            continue;
        const Game              at    = moment( game, left );
        const std::vector<Card> cards = distinct( at );
        if ( cards.size() < 2 )
            continue;
        const std::vector<int> value = worth( at, cards, at.partyOf( 0 ) );
        std::vector<int>       order = value;
        std::sort( order.rbegin(), order.rend() );
        // Exactly one card is right, and the game turns on it: won with it, lost without it.
        if ( keeps( order[ 1 ], order[ 0 ] ) || puzzlePoints( order[ 0 ] ) <= 0 || puzzlePoints( order[ 1 ] ) >= 0 )
            continue;
        const int depth = puzzleDepth( at );
        PuzzleT   p     = { day, left, at, at, order[ 0 ], order[ 1 ], 0, static_cast<int>( at.tricks().size() ) };
        if ( depth >= deep )
            return p;
        if ( !spare )
            spare = p;
    }
    return *spare;
}

TaskT puzzleTask( const PuzzleT &puzzle )
{
    const Game &g = puzzle.m_now;
    TaskT       task;
    task.m_type         = TaskTypeE::CARD_PLAY;
    task.m_lesson       = "puzzle";
    task.m_seed         = static_cast<std::uint64_t>( puzzle.m_day );
    task.m_rules        = g.rules();
    task.m_partiesShown = true;
    detail::setParties( task, g );
    task.m_hand = g.hand( 0 );
    for ( int i = puzzle.m_shown; i < static_cast<int>( g.tricks().size() ); ++i )
        task.m_steps.push_back( detail::trickStep( g.tricks()[ i ] ) );

    const std::vector<Card> cards = distinct( g );
    const std::vector<int>  value = worth( g, cards, g.partyOf( 0 ) );
    const int               best  = *std::max_element( value.begin(), value.end() );
    // The own cards not allowed now, in words (the cards to choose lie on the stage).
    std::vector<Card> rest = g.hand( 0 );
    for ( const Card &c : g.legal() )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    for ( const Card &c : cards ) // the second copy of a card to choose
        if ( std::count( g.hand( 0 ).begin(), g.hand( 0 ).end(), c ) == 2 )
            rest.push_back( c );
    detail::sortForShow( rest, g );
    std::vector<std::string> args = { "party." + std::to_string( task.m_parties[ 0 ] ),
                                      std::to_string( g.pointsOf( doko::PartyE::RE ) ),
                                      std::to_string( g.pointsOf( doko::PartyE::KONTRA ) ),
                                      g.current().m_played == 0 ? "puzzle.lead" : "puzzle.follow" };
    for ( size_t i = 0; i < rest.size() && i < 3; ++i )
        args.push_back( "card." + doko::code( rest[ i ] ) );
    StepT sit = detail::situationStep( "puzzle.sit" + std::to_string( std::min<size_t>( rest.size(), 3 ) ), args, cards );
    sit.m_view = detail::tableView( g );
    for ( int p = 1; p < doko::PlayerCount; ++p )
    {
        sit.m_view.m_hands[ p ] = g.hand( p );
        detail::sortForShow( sit.m_view.m_hands[ p ], g );
    }
    task.m_steps.push_back( sit );
    QuestionT q;
    q.m_afterStep = static_cast<int>( task.m_steps.size() ) - 1;
    q.m_kind      = AnswerE::CHOICE;
    q.m_grade     = GradeE::SET;
    q.m_prompt    = "q.puzzle";
    for ( size_t i = 0; i < cards.size(); ++i )
    {
        q.m_choices.push_back( doko::code( cards[ i ] ) );
        q.m_answer |= keeps( value[ i ], best ) ? 1 << i : 0;
    }
    task.m_questions.push_back( q );
    return task;
}

bool puzzlePlay( PuzzleT &puzzle, Card card )
{
    Game                   &g     = puzzle.m_now;
    const std::vector<Card> cards = distinct( g );
    const std::vector<int>  value = worth( g, cards, g.partyOf( 0 ) );
    const auto              it    = std::find( cards.begin(), cards.end(), card );
    if ( it == cards.end() ||
         !keeps( value[ it - cards.begin() ], *std::max_element( value.begin(), value.end() ) ) )
    {
        ++puzzle.m_misses;
        return false;
    }
    puzzle.m_shown = static_cast<int>( g.tricks().size() );
    g.play( card );
    answerOn( g );
    return true;
}

} // namespace trainer
