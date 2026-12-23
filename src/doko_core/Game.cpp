/** @file Game.cpp
 *  @brief One game of Doppelkopf after the TSR.
 *  @author DokoCount
 */
#include "doko_core/Game.h"

#include <algorithm>

namespace doko
{

namespace
{

constexpr Card ClubQueen   = { SuitE::CLUBS, RankE::QUEEN };   ///< die Alte
constexpr Card ClubJack    = { SuitE::CLUBS, RankE::JACK };    ///< Karlchen
constexpr Card DiamondAce  = { SuitE::DIAMONDS, RankE::ACE };  ///< der Fuchs
constexpr Card DiamondKing = { SuitE::DIAMONDS, RankE::KING }; ///< a Hyperschwein, by the house rule
constexpr int  WeddingSpan = 3;                                ///< the tricks in which a wedding finds its partner

/** @brief The index of a party in the arrays of two.
 *  @param[in] party the party
 *  @return 0 for Re, 1 for Kontra
 */
constexpr int at( PartyE party )
{
    return static_cast<int>( party );
}

/** @brief The Augen the other party must not reach for an absage of this level (TSR 6.3.1).
 *  @param[in] limit 1 for keine 90 up to 3 for keine 30
 *  @return 90, 60 or 30
 */
constexpr int limitPoints( int limit )
{
    return 120 - 30 * limit;
}

} // namespace

std::array<std::vector<Card>, PlayerCount> dealHands( const RulesT &rules, Rng &rng )
{
    std::vector<Card> deck = makeDeck( rules.m_nines );
    rng.shuffle( deck );
    std::array<std::vector<Card>, PlayerCount> hands;
    const int                                  size = rules.handSize();
    for ( int p = 0; p < PlayerCount; ++p )
    {
        hands[ p ].assign( deck.begin() + p * size, deck.begin() + ( p + 1 ) * size );
        std::sort( hands[ p ].begin(), hands[ p ].end(), []( Card a, Card b ) { return kindOf( a ) < kindOf( b ); } );
    }
    return hands;
}

Game::Game( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader,
            bool silentWedding )
    : m_rules( rules ), m_hands( hands ), m_dealt( hands )
{
    m_current.m_leader = leader;
    for ( int p = 0; p < PlayerCount; ++p )
    {
        const int queens = static_cast<int>( std::count( hands[ p ].begin(), hands[ p ].end(), ClubQueen ) );
        m_re[ p ]        = queens > 0; // TSR 2.4.4
        if ( queens == 2 )
        {
            m_declarer = p;
            m_contract = silentWedding ? ContractE::SILENT_WEDDING : ContractE::WEDDING;
        }
        const Card fox = DiamondAce;
        if ( rules.m_swines && std::count( hands[ p ].begin(), hands[ p ].end(), fox ) == 2 )
            m_swinesSeat = p;
        if ( rules.m_swines && rules.m_hyper && std::count( hands[ p ].begin(), hands[ p ].end(), DiamondKing ) == 2 )
            m_hyperSeat = p;
    }
    // Schweine announced before the first trick are in force at once; covert ones when the first is played.
    m_rules.m_swinesLive = m_swinesSeat >= 0 && !rules.m_swinesCovert;
    m_rules.m_hyperLive  = m_rules.m_swinesLive && m_hyperSeat >= 0;
}

Game Game::armut( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader,
                  const PovertyT &poverty )
{
    Game game( rules, hands, leader );
    game.m_contract = ContractE::POVERTY;
    game.m_declarer = poverty.m_taker;
    game.m_poverty  = poverty;
    for ( int p = 0; p < PlayerCount; ++p )
        game.m_re[ p ] = p == poverty.m_poor || p == poverty.m_taker;
    return game;
}

Game Game::fromStart() const
{
    const int leader = m_tricks.empty() ? m_current.m_leader : m_tricks[ 0 ].m_leader;
    if ( m_contract == ContractE::POVERTY )
        return armut( m_rules, m_dealt, leader, m_poverty );
    // A solo of a hand with both Kreuz-Damen whose wedding found no partner is dealt again as the wedding it was.
    const bool wedding = m_contract == ContractE::SOLO && m_weddingTrick >= 0;
    if ( m_contract == ContractE::SOLO && !wedding )
        return solo( m_rules, m_dealt, leader, m_declarer, m_type );
    return Game( m_rules, m_dealt, leader, m_contract == ContractE::SILENT_WEDDING );
}

Game Game::solo( const RulesT &rules, const std::array<std::vector<Card>, PlayerCount> &hands, int leader, int soloist,
                 GameTypeE type )
{
    Game game( rules, hands, leader );
    game.m_type     = type;
    game.m_contract = ContractE::SOLO;
    game.m_declarer = soloist;
    // No Schweine in a solo but the Karo solo.
    if ( type != GameTypeE::SOLO_DIAMONDS )
    {
        game.m_swinesSeat         = -1;
        game.m_hyperSeat          = -1;
        game.m_rules.m_swinesLive = false;
        game.m_rules.m_hyperLive  = false;
    }
    for ( int p = 0; p < PlayerCount; ++p )
        game.m_re[ p ] = p == soloist; // TSR 2.4.7
    return game;
}

std::vector<Card> Game::legal() const
{
    if ( isOver() )
        return {};
    const Card *led = m_current.m_played > 0 ? &m_current.m_cards[ 0 ] : nullptr;
    return legalCards( m_hands[ toPlay() ], led, m_type );
}

bool Game::play( Card card )
{
    if ( isOver() )
        return false;
    const int          player = toPlay();
    std::vector<Card> &held   = m_hands[ player ];
    const Card        *led    = m_current.m_played > 0 ? &m_current.m_cards[ 0 ] : nullptr;
    if ( !mayPlay( held, card, led, m_type ) )
        return false;
    held.erase( std::find( held.begin(), held.end(), card ) );
    if ( player == m_swinesSeat && card == DiamondAce )
        m_rules.m_swinesLive = true; // the covert Schweine show themselves
    if ( player == m_hyperSeat && card == DiamondKing && m_rules.m_swinesLive )
        m_rules.m_hyperLive = true; // a Karo-König played before the Schweine showed was an ordinary one
    m_current.m_cards[ m_current.m_played++ ] = card;
    if ( m_current.m_played == PlayerCount )
        closeTrick();
    return true;
}

void Game::closeTrick()
{
    const int position = trickWinner( m_current.m_cards, m_type, m_rules );
    m_current.m_winner = m_current.playerAt( position );
    m_tricks.push_back( m_current );
    const int index  = static_cast<int>( m_tricks.size() ) - 1;
    const int winner = m_current.m_winner;

    // TSR 4.4.3: the first trick in tricks 1 to 3 that someone other than the bride takes makes him the partner;
    // takes she all three, she plays a Karo solo.
    if ( m_contract == ContractE::WEDDING && m_weddingTrick < 0 )
    {
        if ( winner != m_declarer )
        {
            m_re[ winner ] = true;
            m_weddingTrick = index;
        }
        else if ( index == WeddingSpan - 1 )
        {
            m_weddingTrick = index;
            m_contract     = ContractE::SOLO;
            m_type         = GameTypeE::SOLO_DIAMONDS;
        }
    }

    m_current          = TrickT();
    m_current.m_leader = winner; // TSR 5.1.2
}

int Game::cardsNeeded( CallE level ) const
{
    // TSR 6.2.2 and 6.3.4: Re or Kontra with 11 cards in the hand, then one fewer for each level (12 dealt);
    // TSR 6.4.2: a wedding settled in the second (third) trick moves the deadlines by one (two) cards.
    const int shift = std::max( 0, m_weddingTrick );
    return m_rules.handSize() - static_cast<int>( level ) - shift;
}

bool Game::mayCall( int player, CallE level ) const
{
    if ( isOver() || level == CallE::NONE )
        return false;
    // TSR 6.2.1 and 6.4.2: in a wedding nothing may be said before its trick is done.
    if ( m_contract == ContractE::WEDDING && m_weddingTrick < 0 )
        return false;
    const PartyE party = partyOf( player );
    const CallE  said  = m_calls[ at( party ) ];
    if ( level <= said )
        return false; // TSR 6.4.7: nothing twice
    const int cards = static_cast<int>( m_hands[ player ].size() );

    const bool partyInTime = said >= CallE::PARTY ? m_partyOnTime[ at( party ) ] : cards >= cardsNeeded( CallE::PARTY );
    for ( int l = static_cast<int>( said ) + 1; l <= static_cast<int>( level ); ++l )
    {
        const CallE step = static_cast<CallE>( l );
        if ( step == CallE::PARTY )
        {
            if ( cards >= cardsNeeded( CallE::PARTY ) )
                continue;
            // TSR 6.4.4: a reply to the other party is allowed with one card fewer than its announcement needed.
            const CallE theirs = m_calls[ at( other( party ) ) ];
            if ( theirs != CallE::NONE && cards >= cardsNeeded( theirs ) - 1 )
                continue;
            return false;
        }
        // TSR 6.3.2 and 6.4.4: an absage needs the party's own first announcement, made in time as such.
        if ( !partyInTime || cards < cardsNeeded( step ) )
            return false;
    }
    return true;
}

bool Game::call( int player, CallE level )
{
    if ( !mayCall( player, level ) )
        return false;
    const PartyE party = partyOf( player );
    const int    cards = static_cast<int>( m_hands[ player ].size() );
    if ( m_calls[ at( party ) ] == CallE::NONE )
        m_partyOnTime[ at( party ) ] = cards >= cardsNeeded( CallE::PARTY );
    m_calls[ at( party ) ] = level;
    m_callEvents.push_back( { player, party, level, trickIndex(), cards } );
    return true;
}

int Game::pointsOf( PartyE party ) const
{
    int sum = 0;
    for ( const TrickT &t : m_tricks )
        if ( partyOf( t.m_winner ) == party )
            sum += t.points();
    return sum;
}

ScoreT judge( const std::array<int, 2> &points, const std::array<int, 2> &tricks, CallE reCall, CallE kontraCall )
{
    ScoreT result;
    result.m_points  = points;
    result.m_tricks  = tricks;
    const int reSaid = static_cast<int>( reCall );
    const int koSaid = static_cast<int>( kontraCall );
    const std::array<bool, 2> said  = { reSaid > 0, koSaid > 0 };
    const std::array<int, 2>  limit = { std::max( 0, reSaid - 1 ), std::max( 0, koSaid - 1 ) }; // 1 keine 90 .. 4 schwarz

    // Whether a party reached what the other party's absage of this level denied it (TSR 7.1.1 / 7.1.2, cases 7, 8).
    auto reaches = [&result]( int side, int level )
    {
        return level == 4 ? result.m_tricks[ side ] > 0 : result.m_points[ side ] >= limitPoints( level );
    };

    // TSR 7.1.1 and 7.1.2: who has won.
    std::array<bool, 2> won = {};
    for ( int side = 0; side < 2; ++side )
    {
        const int them = 1 - side;
        if ( limit[ side ] > 0 )
            won[ side ] = !reaches( them, limit[ side ] ); // cases 5, 6
        else if ( limit[ them ] > 0 )
            won[ side ] = reaches( side, limit[ them ] ); // cases 7, 8
        else
        {
            // Cases 1 to 4: Re needs 121, Kontra 120; only Kontra said: Re 120, Kontra 121.
            const bool onlyThemSaid = said[ them ] && !said[ side ];
            const int  need         = onlyThemSaid ? 120 : ( side == 0 ? 121 : 120 );
            won[ side ]             = result.m_points[ side ] >= need;
        }
    }
    if ( won[ 0 ] )
        result.m_winner = PartyE::RE;
    else if ( won[ 1 ] )
        result.m_winner = PartyE::KONTRA;

    auto add = [&result]( const char *what, int side, int points )
    {
        if ( points != 0 )
            result.m_lines.push_back( { what, static_cast<PartyE>( side ), points } );
    };

    // TSR 7.2.2 (a): won, and each level the other party stayed under. Without a winner (TSR 7.1.3) only the
    // levels count, for whichever party kept the other under them.
    for ( int side = 0; side < 2; ++side )
    {
        const int them = 1 - side;
        if ( result.m_winner.has_value() && at( *result.m_winner ) != side )
            continue;
        if ( result.m_winner.has_value() )
            add( "won", side, 1 );
        add( "under90", side, result.m_points[ them ] < 90 ? 1 : 0 );
        add( "under60", side, result.m_points[ them ] < 60 ? 1 : 0 );
        add( "under30", side, result.m_points[ them ] < 30 ? 1 : 0 );
        add( "black", side, result.m_tricks[ them ] == 0 ? 1 : 0 );
    }
    // TSR 7.2.2 (b) to (d): the announcements count for the winner.
    if ( result.m_winner.has_value() )
    {
        const int winner = at( *result.m_winner );
        add( "re", winner, said[ 0 ] ? 2 : 0 );
        add( "kontra", winner, said[ 1 ] ? 2 : 0 );
        add( "reLimits", winner, limit[ 0 ] );
        add( "kontraLimits", winner, limit[ 1 ] );
    }
    // TSR 7.2.2 (e), (f): 120 against keine 90, 90 against keine 60, 60 against keine 30, 30 against schwarz.
    for ( int side = 0; side < 2; ++side )
    {
        const int them = 1 - side;
        for ( int level = 1; level <= limit[ them ]; ++level )
        {
            const bool got = level == 4 ? result.m_points[ side ] >= 30 : result.m_points[ side ] >= 150 - 30 * level;
            add( "against", side, got ? 1 : 0 );
        }
    }

    for ( const ScoreLineT &line : result.m_lines )
        result.m_value += line.m_party == PartyE::RE ? line.m_points : -line.m_points;
    return result;
}

ScoreT Game::score() const
{
    std::array<int, 2> points = {};
    std::array<int, 2> tricks = {};
    for ( const TrickT &t : m_tricks )
    {
        const int side = at( partyOf( t.m_winner ) );
        points[ side ] += t.points();
        tricks[ side ] += 1;
    }
    ScoreT result = judge( points, tricks, m_calls[ 0 ], m_calls[ 1 ] );
    auto   add    = [&result]( const char *what, int side, int value )
    {
        if ( value != 0 )
            result.m_lines.push_back( { what, static_cast<PartyE>( side ), value } );
    };

    // TSR 7.2.3: special points, in a normal game only (also a wedding with a partner), never in a solo (7.2.4).
    result.m_solo = m_contract == ContractE::SOLO || m_contract == ContractE::SILENT_WEDDING;
    if ( !result.m_solo && m_rules.m_specialPoints )
    {
        if ( result.m_winner == PartyE::KONTRA )
            add( "againstQueens", at( PartyE::KONTRA ), 1 );
        for ( size_t i = 0; i < m_tricks.size(); ++i )
        {
            const TrickT &t    = m_tricks[ i ];
            const int     side = at( partyOf( t.m_winner ) );
            if ( t.points() >= 40 )
                add( "doppelkopf", side, 1 );
            for ( int pos = 0; pos < PlayerCount; ++pos )
                if ( t.m_cards[ pos ] == DiamondAce && partyOf( t.playerAt( pos ) ) != partyOf( t.m_winner ) )
                    add( "fox", side, 1 );
            if ( i + 1 == m_tricks.size() )
            {
                const int position = ( t.m_winner - t.m_leader + PlayerCount ) % PlayerCount;
                if ( t.m_cards[ position ] == ClubJack )
                    add( "karlchen", side, 1 );
                // House rule „Karlchen fangen“: the other party's Kreuz-Bube in the last trick.
                for ( int pos = 0; pos < PlayerCount && m_rules.m_karlchenCaught; ++pos )
                    if ( t.m_cards[ pos ] == ClubJack && partyOf( t.playerAt( pos ) ) != partyOf( t.m_winner ) )
                        add( "karlchenCaught", side, 1 );
            }
        }
    }

    result.m_value = 0;
    for ( const ScoreLineT &line : result.m_lines )
        result.m_value += line.m_party == PartyE::RE ? line.m_points : -line.m_points;

    // TSR 7.2.2 plus-minus; TSR 7.2.4: the soloist three times.
    for ( int p = 0; p < PlayerCount; ++p )
    {
        const bool re = m_re[ p ];
        if ( result.m_solo )
            result.m_playerScores[ p ] = re ? 3 * result.m_value : -result.m_value;
        else
            result.m_playerScores[ p ] = re ? result.m_value : -result.m_value;
    }
    return result;
}

std::string callName( CallE level, PartyE party )
{
    switch ( level )
    {
    case CallE::NONE: return "-";
    case CallE::PARTY: return party == PartyE::RE ? "Re" : "Kontra";
    case CallE::NO90: return "keine 90";
    case CallE::NO60: return "keine 60";
    case CallE::NO30: return "keine 30";
    case CallE::NO_TRICK: return "schwarz";
    }
    return "?";
}

} // namespace doko
