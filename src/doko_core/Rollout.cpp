/** @file Rollout.cpp
 *  @brief The rollout of a position.
 *  @author DokoCount
 */
#include "doko_core/Rollout.h"

#include "doko_core/Bot.h"

#include <algorithm>
#include <optional>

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

/** One soft conclusion from the play: a player probably does not hold a card. */
struct UnlikelyT
{
    int    m_player; ///< the player
    Card   m_card;   ///< the card he probably lacks
    double m_weight; ///< the chance a deal giving it to him is kept
};

/** @brief Soft conclusions from the play (the idea of weighting the deals by what the play suggests, as FreeDoko
 *         does; the rules here are our own): who leads while a plain suit has not run and does not lead its ace
 *         probably has none; who follows the first run of a plain suit below the ace without playing it probably
 *         lacks it.
 *  @param[in] state the game so far
 *  @return the conclusions
 */
std::vector<UnlikelyT> conclusions( const Game &state )
{
    std::vector<UnlikelyT> out;
    if ( state.contract() != ContractE::NORMAL )
        return out;
    std::array<int, SuitCount> runs = {};
    for ( const TrickT &t : state.tricks() )
    {
        const Card led    = t.m_cards[ 0 ];
        const bool plain  = !isTrump( led, state.type() );
        // The leader of an early trick that is not an ace of an unrun suit: probably no ace of the unrun suits.
        if ( state.tricks().size() <= 6 && !( plain && led.m_rank == RankE::ACE ) )
            for ( int suit = 0; suit < 2; ++suit ) // the black suits, where a first-run ace usually goes through
                if ( runs[ suit ] == 0 )
                    out.push_back( { t.m_leader, { static_cast<SuitE>( suit ), RankE::ACE }, 0.5 } );
        if ( plain && runs[ static_cast<int>( led.m_suit ) ] == 0 )
        {
            // The first run: followers who did not play the ace probably have none.
            for ( int i = 1; i < PlayerCount; ++i )
            {
                const Card c = t.m_cards[ i ];
                if ( !isTrump( c, state.type() ) && c.m_suit == led.m_suit && c.m_rank != RankE::ACE )
                    out.push_back( { t.playerAt( i ), { led.m_suit, RankE::ACE }, 0.35 } );
            }
        }
        if ( plain )
            ++runs[ static_cast<int>( led.m_suit ) ];
    }
    return out;
}

/** @brief Deals the unseen cards to the other players: as many as each still holds, none into a shown void.
 *  @param[in] state the game so far
 *  @param[in] seat the player who looks
 *  @param[in,out] rng random numbers
 *  @param[out] hands the full hands as dealt at the start (played cards plus the new ones)
 *  @param[in] softRules apply the soft conclusions() by rejection
 *  @return false when no deal fitting the voids was found
 */
bool deal( const Game &state, int seat, Rng &rng, std::array<std::vector<Card>, PlayerCount> &hands, bool softRules )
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
    auto            shown    = voids( state );
    // An Armut: its two players know the cards that went between them; the others know how many of the returned
    // cards are trumps, and those are all the trumps the poor player has.
    std::array<std::vector<Card>, PlayerCount> sure;
    int                                        poorTrumps = 0;
    const int                                  poor       = state.poverty().m_poor; // -1 in other games
    if ( poor >= 0 )
    {
        const PovertyT &x     = state.poverty();
        auto            minus = []( std::vector<Card> from, const std::vector<Card> &cards )
        {
            for ( const Card &c : cards )
                if ( const auto it = std::find( from.begin(), from.end(), c ); it != from.end() )
                    from.erase( it );
            return from;
        };
        if ( seat == x.m_taker )
            sure[ poor ] = minus( x.m_back, played[ poor ] );
        else if ( seat == poor )
            sure[ x.m_taker ] = minus( minus( x.m_given, x.m_back ), played[ x.m_taker ] );
        for ( const auto &cards : sure )
            for ( const Card &c : cards )
                take( c );
        if ( seat != poor )
        {
            for ( const Card &c : x.m_back )
                poorTrumps += isTrump( c, state.type() ) ? 1 : 0;
            for ( const Card &c : played[ poor ] )
                poorTrumps -= isTrump( c, state.type() ) ? 1 : 0;
            if ( seat == x.m_taker )
                poorTrumps = 0; // dealt above
            shown[ poor ][ TrumpGroup ] = true;
        }
    }
    const auto      unlikely = softRules ? conclusions( state ) : std::vector<UnlikelyT>();
    const PartyView view( state, seat );
    std::array<std::optional<PartyE>, PlayerCount> known;
    for ( int p = 0; p < PlayerCount; ++p )
        known[ p ] = view.partyOf( p );

    for ( int attempt = 0; attempt < 60; ++attempt )
    {
        std::vector<Card> pool = unseen;
        rng.shuffle( pool );
        std::array<int, PlayerCount> room = {};
        for ( int p = 0; p < PlayerCount; ++p )
            room[ p ] = p == seat ? 0 : static_cast<int>( state.hand( p ).size() - sure[ p ].size() );
        std::array<std::vector<Card>, PlayerCount> fresh = sure;
        for ( int i = 0; i < poorTrumps; ++i )
        {
            const auto it =
                std::find_if( pool.begin(), pool.end(), [&]( Card c ) { return isTrump( c, state.type() ); } );
            if ( it == pool.end() )
                break;
            fresh[ poor ].push_back( *it );
            pool.erase( it );
            --room[ poor ];
        }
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
        // What is known of the parties must hold: a known Kontra player has no Kreuz-Dame, a known Re player who
        // has not played his yet holds one (normal games).
        if ( state.contract() == ContractE::NORMAL )
        {
            const Card queen = { SuitE::CLUBS, RankE::QUEEN };
            for ( int p = 0; p < PlayerCount && ok; ++p )
            {
                if ( p == seat || !known[ p ].has_value() )
                    continue;
                const bool holds  = std::find( fresh[ p ].begin(), fresh[ p ].end(), queen ) != fresh[ p ].end();
                const bool gone   = std::find( played[ p ].begin(), played[ p ].end(), queen ) != played[ p ].end();
                if ( *known[ p ] == PartyE::KONTRA && holds )
                    ok = false;
                if ( *known[ p ] == PartyE::RE && !holds && !gone )
                    ok = false;
            }
            if ( !ok )
                continue;
        }
        // The soft conclusions: a deal that goes against them is kept only with their chance.
        double keep = 1.0;
        for ( const UnlikelyT &u : unlikely )
            if ( u.m_player != seat && std::find( fresh[ u.m_player ].begin(), fresh[ u.m_player ].end(), u.m_card ) !=
                                           fresh[ u.m_player ].end() )
                keep *= u.m_weight;
        if ( keep < 1.0 && !rng.chance( keep ) && attempt < 50 )
            continue;
        // Schweine in force: the other Karo-Ass is with their holder; likewise the Karo-Könige as Hyperschweine.
        auto withHolder = [&]( bool live, int holder, Card card )
        {
            if ( !live || holder < 0 || holder == seat )
                return true;
            for ( int p = 0; p < PlayerCount; ++p )
                if ( p != holder && std::find( fresh[ p ].begin(), fresh[ p ].end(), card ) != fresh[ p ].end() )
                    return false;
            return true;
        };
        if ( !withHolder( state.swinesLive(), state.swinesSeat(), { SuitE::DIAMONDS, RankE::ACE } ) ||
             !withHolder( state.hyperLive(), state.hyperSeat(), { SuitE::DIAMONDS, RankE::KING } ) )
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

std::optional<Game> sampleWorld( const Game &state, int seat, Rng &rng )
{
    double weight = 1.0;
    return sampleWorld( state, seat, rng, weight, 1.0, true );
}

std::optional<Game> sampleWorld( const Game &state, int seat, Rng &rng, double &weight, double miss, bool softRules,
                                 const BotStyleT &model, double callMiss )
{
    weight = 1.0;
    std::array<std::vector<Card>, PlayerCount> hands;
    if ( !deal( state, seat, rng, hands, softRules ) )
        return std::nullopt;
    const bool      reading = miss < 1.0;
    Rng             guess( rng.next() );
    const int leader = state.tricks().empty() ? state.current().m_leader : state.tricks()[ 0 ].m_leader;
    Game      game   = state.contract() == ContractE::SOLO
                           ? Game::solo( state.rules(), hands, leader, state.declarer(), state.type() )
                       : state.contract() == ContractE::POVERTY
                           ? Game::armut( state.rules(), hands, leader, state.poverty() )
                           : Game( state.rules(), hands, leader, state.contract() == ContractE::SILENT_WEDDING );
    size_t    event  = 0;
    bool      ok     = true;
    auto      replay = [&]( const TrickT &t, int count )
    {
        for ( int i = 0; i < count && ok; ++i )
        {
            const auto &events = state.callEvents();
            while ( event < events.size() && events[ event ].m_trick == game.trickIndex() &&
                    static_cast<int>( game.hand( events[ event ].m_player ).size() ) == events[ event ].m_cardsInHand )
            {
                const CallEventT &e = events[ event++ ];
                // Reading the announcements: one made before the first card speaks for a strong hand (lenient by
                // one trump, as players differ).
                if ( callMiss < 1.0 && e.m_player != seat && e.m_cardsInHand == state.rules().handSize() &&
                     !strongHand( game.hand( e.m_player ), game.type(), game.rules(), 1 ) )
                    weight *= callMiss;
                game.call( e.m_player, e.m_level );
            }
            // Reading the play: would a sensible player have played this card in this world?
            if ( reading && game.toPlay() != seat && game.legal().size() > 1 &&
                 !( botCard( game, model, guess ) == t.m_cards[ i ] ) )
                weight *= miss;
            ok = game.play( t.m_cards[ i ] );
        }
    };
    for ( const TrickT &t : state.tricks() )
        replay( t, PlayerCount );
    replay( state.current(), state.current().m_played );
    // The calls made since the last card (before the next one).
    const auto &events = state.callEvents();
    while ( ok && event < events.size() )
    {
        const CallEventT &e = events[ event++ ];
        game.call( e.m_player, e.m_level );
    }
    // A sample that turned the game into another kind (a wedding the real game is not) does not fit.
    if ( !ok || game.contract() != state.contract() || game.hyperLive() != state.hyperLive() )
        return std::nullopt;
    return game;
}

double rolloutPoverty( const RulesT &rules, const std::vector<Card> &hand, int taker, int poor, int given, int leader,
                       int games, std::uint64_t seed )
{
    std::vector<Card> trumps, plain;
    std::vector<Card> rest = makeDeck( rules.m_nines );
    for ( const Card &c : hand )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    for ( const Card &c : rest )
        ( isTrump( c, GameTypeE::NORMAL ) ? trumps : plain ).push_back( c );
    const int size = rules.handSize();
    if ( games <= 0 || static_cast<int>( trumps.size() ) < given || static_cast<int>( plain.size() ) < size - given )
        return 0.0;
    Rng    rng( seed );
    double sum = 0.0;
    for ( int g = 0; g < games; ++g )
    {
        rng.shuffle( trumps );
        rng.shuffle( plain );
        PovertyT x;
        x.m_poor  = poor;
        x.m_taker = taker;
        x.m_given.assign( trumps.begin(), trumps.begin() + given );
        std::array<std::vector<Card>, PlayerCount> hands;
        hands[ poor ].assign( plain.begin(), plain.begin() + ( size - given ) );
        std::vector<Card> others( trumps.begin() + given, trumps.end() );
        others.insert( others.end(), plain.begin() + ( size - given ), plain.end() );
        rng.shuffle( others );
        size_t at = 0;
        for ( int p = 0; p < PlayerCount; ++p )
            if ( p != poor && p != taker )
            {
                hands[ p ].assign( others.begin() + at, others.begin() + at + size );
                at += size;
            }
        hands[ taker ] = hand;
        hands[ taker ].insert( hands[ taker ].end(), x.m_given.begin(), x.m_given.end() );
        x.m_back = povertyReturn( hands[ taker ], given );
        for ( const Card &c : x.m_back )
        {
            hands[ taker ].erase( std::find( hands[ taker ].begin(), hands[ taker ].end(), c ) );
            hands[ poor ].push_back( c );
        }
        Game            game = Game::armut( rules, hands, leader, x );
        const BotStyleT style;
        while ( !game.isOver() )
        {
            botCalls( game, style, rng );
            game.play( botCard( game, style, rng ) );
        }
        sum += game.score().m_playerScores[ taker ];
    }
    return sum / games;
}

RolloutT rolloutSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, GameTypeE type, int games,
                      std::uint64_t seed )
{
    RolloutT result;
    result.m_trickCount.assign( rules.trickCount() + 1, 0 );
    Rng               rng( seed );
    std::vector<Card> rest = makeDeck( rules.m_nines );
    for ( const Card &c : hand )
        rest.erase( std::find( rest.begin(), rest.end(), c ) );
    const int size = rules.handSize();
    for ( int g = 0; g < games; ++g )
    {
        rng.shuffle( rest );
        std::array<std::vector<Card>, PlayerCount> hands;
        int                                        at = 0;
        for ( int p = 0; p < PlayerCount; ++p )
        {
            if ( p == seat )
                hands[ p ] = hand;
            else
            {
                hands[ p ].assign( rest.begin() + at, rest.begin() + at + size );
                at += size;
            }
        }
        Game game = Game::solo( rules, hands, leader, seat, type );
        while ( !game.isOver() )
            game.play( botCard( game, BotStyleT(), rng ) );
        const ScoreT score = game.score();
        int          own   = 0;
        for ( const TrickT &t : game.tricks() )
            own += t.m_winner == seat ? 1 : 0;
        ++result.m_games;
        result.m_tricks += own;
        ++result.m_trickCount[ own ];
        result.m_win += score.m_winner == PartyE::RE ? 1.0 : 0.0;
        result.m_evPass += score.m_playerScores[ seat ];
    }
    if ( result.m_games > 0 )
    {
        result.m_tricks /= result.m_games;
        result.m_win /= result.m_games;
        result.m_evPass /= result.m_games;
    }
    return result;
}

RolloutT rollout( const Game &state, int seat, int games, std::uint64_t seed )
{
    RolloutT result;
    result.m_trickCount.assign( state.rules().trickCount() + 1, 0 );
    result.m_callLegal = state.mayCall( seat, CallE::PARTY );
    result.m_no90Legal = state.mayCall( seat, CallE::NO90 );
    Rng rng( seed );
    for ( int g = 0; g < games; ++g )
    {
        std::optional<Game> world = sampleWorld( state, seat, rng );
        if ( !world || ( world->contract() != ContractE::NORMAL && world->contract() != ContractE::POVERTY ) )
            continue;
        const Game &game = *world;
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

std::vector<double> rolloutCalls( const Game &state, int seat, const std::vector<CallE> &levels, int games,
                                  std::uint64_t seed )
{
    std::vector<double> ev( levels.size(), 0.0 );
    Rng                 rng( seed );
    int                 found = 0;
    for ( int g = 0; g < games; ++g )
    {
        std::optional<Game> world = sampleWorld( state, seat, rng );
        if ( !world || ( world->contract() != ContractE::NORMAL && world->contract() != ContractE::POVERTY ) )
            continue;
        ++found;
        // The same bots' choices in each branch (same seed), only the announcement differs.
        const std::uint64_t branchSeed = rng.next();
        for ( size_t i = 0; i < levels.size(); ++i )
        {
            Rng branch( branchSeed );
            ev[ i ] += finish( *world, seat, levels[ i ], branch ).score().m_playerScores[ seat ];
        }
    }
    for ( double &v : ev )
        v /= std::max( 1, found );
    return ev;
}

} // namespace doko
