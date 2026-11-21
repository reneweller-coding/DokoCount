/** @file Rollout.cpp
 *  @brief The rollout of a position.
 *  @author DokoCount
 */
#include "doko_core/Rollout.h"

#include "doko_core/Bot.h"

#include <algorithm>

namespace doko
{

namespace
{

/** @brief The groups each player has shown to be out of: he did not follow a lead of them.
 *  @param[in] state the game so far
 *  @return per player, per group 0 to 4: true when void
 */
std::array<std::array<bool, TrumpGroup + 1>, PlayerCount> voids( const Game &state )
{
    std::array<std::array<bool, TrumpGroup + 1>, PlayerCount> v = {};
    auto look = [&]( const TrickT &t )
    {
        if ( t.m_played == 0 )
            return;
        const int led = followGroup( t.m_cards[ 0 ], state.type() );
        for ( int i = 1; i < t.m_played; ++i )
            if ( followGroup( t.m_cards[ i ], state.type() ) != led )
                v[ t.playerAt( i ) ][ led ] = true;
    };
    for ( const TrickT &t : state.tricks() )
        look( t );
    look( state.current() );
    return v;
}

/** @brief Deals the unseen cards to the other players: as many as each still holds, none into a shown void.
 *  @param[in] state the game so far
 *  @param[in] seat the player who looks
 *  @param[in,out] rng random numbers
 *  @param[out] hands the full hands as dealt at the start (played cards plus the new ones)
 *  @return false when no deal fitting the voids was found
 */
bool deal( const Game &state, int seat, Rng &rng, std::array<std::vector<Card>, PlayerCount> &hands )
{
    // The cards nobody but their holder knows.
    std::vector<Card> unseen = makeDeck( state.rules().m_nines );
    auto              take   = [&unseen]( Card c ) { unseen.erase( std::find( unseen.begin(), unseen.end(), c ) ); };
    for ( const Card &c : state.hand( seat ) )
        take( c );
    std::array<std::vector<Card>, PlayerCount> played;
    for ( const TrickT &t : state.tricks() )
        for ( int i = 0; i < PlayerCount; ++i )
            played[ t.playerAt( i ) ].push_back( t.m_cards[ i ] );
    for ( int i = 0; i < state.current().m_played; ++i )
        played[ state.current().playerAt( i ) ].push_back( state.current().m_cards[ i ] );
    for ( const auto &cards : played )
        for ( const Card &c : cards )
            take( c );
    const auto shown = voids( state );

    for ( int attempt = 0; attempt < 60; ++attempt )
    {
        std::vector<Card> pool = unseen;
        rng.shuffle( pool );
        std::array<int, PlayerCount> room = {};
        for ( int p = 0; p < PlayerCount; ++p )
            room[ p ] = p == seat ? 0 : static_cast<int>( state.hand( p ).size() );
        std::array<std::vector<Card>, PlayerCount> fresh;
        bool                                       ok = true;
        // The most constrained cards first would be better; random order with retries is enough here.
        for ( const Card &c : pool )
        {
            std::vector<int> fits;
            for ( int p = 0; p < PlayerCount; ++p )
                if ( room[ p ] > 0 && !shown[ p ][ followGroup( c, state.type() ) ] )
                    fits.push_back( p );
            if ( fits.empty() )
            {
                ok = false;
                break;
            }
            // Fill the players with the least room left first, so that nobody is left with only void groups.
            const int p = fits[ rng.below( static_cast<int>( fits.size() ) ) ];
            fresh[ p ].push_back( c );
            --room[ p ];
        }
        if ( !ok )
            continue;
        for ( int p = 0; p < PlayerCount; ++p )
        {
            hands[ p ] = played[ p ];
            const std::vector<Card> &rest = p == seat ? state.hand( seat ) : fresh[ p ];
            hands[ p ].insert( hands[ p ].end(), rest.begin(), rest.end() );
        }
        return true;
    }
    return false;
}

/** @brief Plays a game to the end with bots, the player first making an announcement if asked.
 *  @param[in] game the game at the position
 *  @param[in] seat the player
 *  @param[in] level what he announces now (NONE: nothing)
 *  @param[in,out] rng random numbers
 *  @return the finished game
 */
Game finish( Game game, int seat, CallE level, Rng &rng )
{
    if ( level != CallE::NONE )
        game.call( seat, level );
    const BotStyleT style;
    while ( !game.isOver() )
    {
        // The player himself announces only what the branch says.
        if ( game.toPlay() != seat )
            botCalls( game, style, rng );
        game.play( botCard( game, style, rng ) );
    }
    return game;
}

} // namespace

RolloutT rollout( const Game &state, int seat, int games, std::uint64_t seed )
{
    RolloutT result;
    result.m_trickCount.assign( state.rules().trickCount() + 1, 0 );
    result.m_callLegal = state.mayCall( seat, CallE::PARTY );
    result.m_no90Legal = state.mayCall( seat, CallE::NO90 );
    Rng       rng( seed );
    const int leader = state.tricks().empty() ? state.current().m_leader : state.tricks()[ 0 ].m_leader;
    for ( int g = 0; g < games; ++g )
    {
        std::array<std::vector<Card>, PlayerCount> hands;
        if ( !deal( state, seat, rng, hands ) )
            continue;
        // Replay what has happened on the new deal.
        Game   game( state.rules(), hands, leader );
        size_t event = 0;
        bool   ok    = true;
        auto   replay = [&]( const TrickT &t, int count )
        {
            for ( int i = 0; i < count && ok; ++i )
            {
                const auto &events = state.callEvents();
                while ( event < events.size() && events[ event ].m_trick == game.trickIndex() &&
                        static_cast<int>( game.hand( events[ event ].m_player ).size() ) == events[ event ].m_cardsInHand )
                {
                    const CallEventT &e = events[ event++ ];
                    game.call( e.m_player, e.m_level );
                }
                ok = game.play( t.m_cards[ i ] );
            }
        };
        for ( const TrickT &t : state.tricks() )
            replay( t, PlayerCount );
        replay( state.current(), state.current().m_played );
        if ( !ok || game.contract() != ContractE::NORMAL )
            continue;

        const std::uint64_t branchSeed = rng.next();
        Rng                 a( branchSeed );
        const Game          pass  = finish( game, seat, CallE::NONE, a );
        const ScoreT        score = pass.score();
        int                 own   = 0;
        for ( const TrickT &t : pass.tricks() )
            own += t.m_winner == seat ? 1 : 0;
        ++result.m_games;
        result.m_tricks += own;
        ++result.m_trickCount[ own ];
        result.m_win += score.m_winner == pass.partyOf( seat ) ? 1.0 : 0.0;
        result.m_evPass += score.m_playerScores[ seat ];
        // The same bots' choices in each branch (same seed), only the announcement differs.
        if ( result.m_callLegal )
        {
            Rng b( branchSeed );
            result.m_evCall += finish( game, seat, CallE::PARTY, b ).score().m_playerScores[ seat ];
        }
        if ( result.m_no90Legal )
        {
            Rng c( branchSeed );
            result.m_evNo90 += finish( game, seat, CallE::NO90, c ).score().m_playerScores[ seat ];
        }
    }
    if ( result.m_games > 0 )
    {
        const double n = result.m_games;
        result.m_tricks /= n;
        result.m_win /= n;
        result.m_evPass /= n;
        result.m_evCall /= n;
        result.m_evNo90 /= n;
    }
    return result;
}

} // namespace doko
