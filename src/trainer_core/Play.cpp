/** @file Play.cpp
 *  @brief Tasks the player plays himself.
 *  @author DokoCount
 */
#include "trainer_core/Play.h"

#include "doko_core/Bot.h"

#include <algorithm>

namespace trainer
{

doko::Game startPlay( const TaskT &task )
{
    doko::Rng rng( task.m_dealSeed );
    return doko::Game( task.m_rules, doko::dealHands( task.m_rules, rng ),
                       static_cast<int>( task.m_dealSeed % doko::PlayerCount ) );
}

int cardsOutMask( const std::vector<std::string> &choices, const doko::Game &game, int seat )
{
    int  mask = 0;
    std::vector<std::string> seen;
    for ( size_t i = 0; i < choices.size(); ++i )
    {
        const std::optional<doko::Card> card = doko::parseCard( choices[ i ] );
        if ( !card )
            continue;
        // The how-manieth copy of this card in the grid.
        const int copy = static_cast<int>( std::count( seen.begin(), seen.end(), choices[ i ] ) );
        seen.push_back( choices[ i ] );
        int out = 0;
        for ( int p = 0; p < doko::PlayerCount; ++p )
            if ( p != seat )
                out += static_cast<int>( std::count( game.hand( p ).begin(), game.hand( p ).end(), *card ) );
        if ( copy < out )
            mask |= 1 << i;
    }
    return mask;
}

int computeAnswer( const QuestionT &question, const doko::Game &game )
{
    const std::string &what  = question.m_compute;
    const doko::PartyE mine  = game.partyOf( 0 );
    if ( what == "opp_points" )
        return game.pointsOf( doko::other( mine ) );
    if ( what == "own_points" )
        return game.pointsOf( mine );
    if ( what == "re_points" )
        return game.pointsOf( doko::PartyE::RE );
    if ( what == "kontra_points" )
        return game.pointsOf( doko::PartyE::KONTRA );
    if ( what == "cards_out" )
        return cardsOutMask( question.m_choices, game, 0 );
    if ( what == "partner" )
    {
        for ( int p = 1; p < doko::PlayerCount; ++p )
            if ( game.partyOf( p ) == mine )
                return p - 1;
        return 0;
    }
    return question.m_answer;
}

void botTurn( const TaskT &task, doko::Game &game )
{
    doko::Rng rng( task.m_dealSeed + static_cast<std::uint64_t>( game.trickIndex() * 4 + game.current().m_played ) );
    doko::botCalls( game, doko::BotStyleT(), rng );
    game.play( doko::botCard( game, doko::BotStyleT(), rng ) );
}

doko::Game playWithBot( TaskT &task )
{
    doko::Game game = startPlay( task );
    doko::Rng  rng( task.m_dealSeed ^ 0xB07ull );
    size_t     next = 0;
    auto       ask  = [&]()
    {
        while ( next < task.m_questions.size() && task.m_questions[ next ].m_afterStep < game.trickIndex() )
        {
            QuestionT &q = task.m_questions[ next++ ];
            if ( !q.m_compute.empty() )
                q.m_answer = computeAnswer( q, game );
        }
    };
    while ( !game.isOver() )
    {
        doko::botCalls( game, doko::BotStyleT(), rng );
        game.play( doko::botCard( game, doko::BotStyleT(), rng ) );
        if ( game.current().m_played == 0 )
            ask();
    }
    ask();
    tricksAsSteps( task, game );
    return game;
}

void tricksAsSteps( TaskT &task, const doko::Game &game )
{
    task.m_steps.clear();
    for ( int p = 0; p < doko::PlayerCount; ++p )
    {
        task.m_parties[ p ]      = static_cast<int>( game.partyOf( p ) );
        task.m_countedSeats[ p ] = game.partyOf( p ) != game.partyOf( 0 );
    }
    for ( const doko::TrickT &t : game.tricks() )
    {
        StepT s;
        s.m_kind   = StepKindE::TRICK;
        s.m_cards.assign( t.m_cards.begin(), t.m_cards.end() );
        s.m_leader  = t.m_leader;
        s.m_winner  = t.m_winner;
        s.m_counted = task.m_countedSeats[ t.m_winner ];
        task.m_steps.push_back( s );
    }
}

} // namespace trainer
