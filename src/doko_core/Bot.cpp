/** @file Bot.cpp
 *  @brief Computer players with simple, table-like rules.
 *  @author DokoCount
 */
#include "doko_core/Bot.h"

#include <algorithm>
#include <limits>

namespace doko
{

namespace
{

constexpr Card ClubQueen  = { SuitE::CLUBS, RankE::QUEEN };   ///< die Alte
constexpr Card DiamondAce = { SuitE::DIAMONDS, RankE::ACE };  ///< der Fuchs
constexpr Card HeartTen   = { SuitE::HEARTS, RankE::TEN };    ///< die Dulle
constexpr int  JackLevel  = 80;                               ///< strength() of the lowest jack in a colour game
constexpr int  QueenLevel = 90;                               ///< strength() of the lowest queen in a colour game
constexpr int  FollowUpTricks = 5;  ///< Kreuz or Pik is led again for the partner's sake in the first tricks only
constexpr int  FollowUpHigh   = 29; ///< with nines: a first run with this many Augen says Re (DDV, section 11)

/** @brief Calls a function for every card already on the table, finished tricks and the running one.
 *  @param[in] game the game
 *  @param[in] visit called with the player and the card
 */
template <typename VisitT>
void forEachPlayed( const Game &game, VisitT visit )
{
    for ( const TrickT &t : game.tricks() )
        for ( int i = 0; i < PlayerCount; ++i )
            visit( t.playerAt( i ), t.m_cards[ i ], t.m_cards[ 0 ] );
    const TrickT &t = game.current();
    for ( int i = 0; i < t.m_played; ++i )
        visit( t.playerAt( i ), t.m_cards[ i ], t.m_cards[ 0 ] );
}

/** @brief How often a plain suit has been led so far.
 *  @param[in] game the game
 *  @param[in] suit the suit
 *  @return the number of tricks led with it
 */
int timesLed( const Game &game, SuitE suit )
{
    int n = 0;
    for ( const TrickT &t : game.tricks() )
        if ( !isTrump( t.m_cards[ 0 ], game.type() ) && t.m_cards[ 0 ].m_suit == suit )
            ++n;
    return n;
}

/** @brief Binomial coefficient.
 *  @param[in] n the whole
 *  @param[in] k the part
 *  @return n over k, 0 outside 0..n
 */
double choose( int n, int k )
{
    if ( k < 0 || k > n )
        return 0.0;
    double r = 1.0;
    for ( int i = 1; i <= k; ++i )
        r = r * ( n - k + i ) / i;
    return r;
}

/** @brief The cheapest card to throw away: few points, a plain card before a trump, a low one before a high one.
 *  @param[in] cards the choice
 *  @param[in] type the kind of game
 *  @return the card
 */
Card lowest( const std::vector<Card> &cards, GameTypeE type )
{
    return *std::min_element( cards.begin(), cards.end(),
                              [type]( Card a, Card b )
                              {
                                  const int ka = points( a ) * 1000 + ( isTrump( a, type ) ? 500 : 0 ) + strength( a, type );
                                  const int kb = points( b ) * 1000 + ( isTrump( b, type ) ? 500 : 0 ) + strength( b, type );
                                  return ka < kb;
                              } );
}

/** @brief The card that gives a partner's trick the most points without wasting a high trump.
 *  @param[in] cards the choice
 *  @param[in] type the kind of game
 *  @return the card
 */
Card richest( const std::vector<Card> &cards, GameTypeE type )
{
    return *std::max_element( cards.begin(), cards.end(),
                              [type]( Card a, Card b )
                              {
                                  auto key = [type]( Card c )
                                  { return points( c ) * 10 - ( isTrump( c, type ) && strength( c, type ) >= JackLevel ? 200 : 0 ); };
                                  return key( a ) < key( b );
                              } );
}

/** @brief The weakest card that still takes the trick: a plain card before a trump, then the lowest trump.
 *  @param[in] winners cards that would take the trick
 *  @param[in] type the kind of game
 *  @param[in] atLeast the lowest strength() of a trump to use (0: any)
 *  @return the card
 */
Card cheapestWinner( const std::vector<Card> &winners, GameTypeE type, int atLeast )
{
    std::vector<Card> pool;
    for ( const Card &c : winners )
        if ( !isTrump( c, type ) || strength( c, type ) >= atLeast )
            pool.push_back( c );
    if ( pool.empty() )
        pool = winners;
    return *std::min_element( pool.begin(), pool.end(),
                              [type]( Card a, Card b )
                              {
                                  const int ka = ( isTrump( a, type ) ? 1000 : 0 ) + strength( a, type );
                                  const int kb = ( isTrump( b, type ) ? 1000 : 0 ) + strength( b, type );
                                  return ka < kb;
                              } );
}

/** @brief A lead that follows a convention of the DDV's list (Konventionen V. 10/09/17, sections 1, 2 and 6), if
 *         one fits the hand.
 *  @param[in] game the game
 *  @param[in] legal the hand
 *  @param[out] card the card to lead
 *  @return true when a convention gives the lead
 */
bool conventionLead( const Game &game, const std::vector<Card> &legal, Card &card )
{
    if ( game.contract() != ContractE::NORMAL || game.trickIndex() >= 3 )
        return false;
    const int  seat = game.toPlay();
    auto       has  = [&]( Card c ) { return static_cast<int>( std::count( legal.begin(), legal.end(), c ) ); };
    const Card ten  = HeartTen;
    const Card cq   = ClubQueen;
    const Card sq   = { SuitE::SPADES, RankE::QUEEN };
    const Card da   = DiamondAce;
    const Card dt   = { SuitE::DIAMONDS, RankE::TEN };
    // 1: the Kreuz-Dame (or the Pik-Dame with it) shows both Dullen.
    if ( has( ten ) == 2 && has( cq ) >= 1 )
    {
        card = has( sq ) >= 1 ? sq : cq;
        return true;
    }
    // 2: after the own Re, the Karo-Ass or -Zehn shows both Dullen.
    if ( has( ten ) == 2 && game.calls( PartyE::RE ) != CallE::NONE && game.partyOf( seat ) == PartyE::RE &&
         ( has( da ) || has( dt ) ) )
    {
        card = has( da ) ? da : dt;
        return true;
    }
    // 6: a Dulle led in the time for announcements: a Kreuz-Dame and more trumps than usual.
    int trumps = 0;
    for ( const Card &c : legal )
        trumps += isTrump( c, game.type() ) ? 1 : 0;
    if ( has( ten ) >= 1 && has( cq ) >= 1 && trumps * 2 > static_cast<int>( legal.size() ) && game.trickIndex() == 0 )
    {
        card = ten;
        return true;
    }
    return false;
}

/** @brief Kreuz or Pik led again because its first run says that the own partner is probably void (followUpSign()).
 *         Only while the partner is unknown, and not by Kontra with a ten of the suit in hand: then the tens still out
 *         are his own and say nothing about Re.
 *  @param[in] game the game
 *  @param[in] view what the leader knows
 *  @param[in] legal the hand
 *  @param[out] card the card to lead
 *  @return true when a suit is worth it
 */
bool followUpLead( const Game &game, const PartyView &view, const std::vector<Card> &legal, Card &card )
{
    if ( game.contract() != ContractE::NORMAL || game.type() != GameTypeE::NORMAL || game.trickIndex() > FollowUpTricks )
        return false;
    const int seat = game.toPlay();
    for ( int p = 0; p < PlayerCount; ++p )
        if ( p != seat && view.isPartner( p ) )
            return false;
    const std::optional<PartyE> own = view.partyOf( seat );
    for ( const SuitE suit : { SuitE::CLUBS, SuitE::SPADES } )
    {
        std::vector<Card> cards;
        for ( const Card &c : legal )
            if ( c.m_suit == suit && !isTrump( c, game.type() ) )
                cards.push_back( c );
        if ( cards.empty() || timesLed( game, suit ) != 1 )
            continue;
        const auto run = std::find_if( game.tricks().begin(), game.tricks().end(),
                                       [&]( const TrickT &t )
                                       { return t.m_cards[ 0 ].m_suit == suit && !isTrump( t.m_cards[ 0 ], game.type() ); } );
        const std::optional<PartyE> sign = followUpSign( *run, game.rules() );
        const bool ten = std::count( cards.begin(), cards.end(), Card{ suit, RankE::TEN } ) > 0;
        if ( !sign || sign != own || ( *sign == PartyE::KONTRA && ten ) )
            continue;
        card = lowest( cards, game.type() );
        return true;
    }
    return false;
}

/** @brief The Schmier-Regeln (DDV conventions, section 11): in the first run of a plain suit, with the partner unknown,
 *         Kontra gives the high cards (tens and kings), Re the small ones (its usual play).
 *  @param[in] game the game
 *  @param[in] view what the player knows
 *  @param[in] legal the cards he may play, none of which takes the trick
 *  @param[in] bestPlayer who takes the trick so far
 *  @param[out] card the card to give
 *  @return true when the rule asks for a high card
 */
bool smearByRule( const Game &game, const PartyView &view, const std::vector<Card> &legal, int bestPlayer, Card &card )
{
    const GameTypeE type = game.type();
    const Card      led  = game.current().m_cards[ 0 ];
    if ( isTrump( led, type ) || timesLed( game, led.m_suit ) > 0 || view.isPartner( bestPlayer ) ||
         view.isOpponent( bestPlayer ) || game.contract() != ContractE::NORMAL ||
         view.partyOf( game.toPlay() ) != PartyE::KONTRA )
        return false;
    std::vector<Card> high;
    for ( const Card &c : legal )
        if ( !isTrump( c, type ) && c.m_suit == led.m_suit && ( c.m_rank == RankE::TEN || c.m_rank == RankE::KING ) )
            high.push_back( c );
    if ( high.empty() )
        return false;
    card = richest( high, type );
    return true;
}

/** @brief The card to lead.
 *  @param[in] game the game
 *  @param[in] view what the leader knows
 *  @param[in] legal the cards he may play (his whole hand)
 *  @param[in] style the bot's settings
 *  @return the card
 */
Card leadCard( const Game &game, const PartyView &view, const std::vector<Card> &legal, const BotStyleT &style )
{
    const GameTypeE type = game.type();
    Card            signal;
    if ( style.m_conventions && conventionLead( game, legal, signal ) )
        return signal;
    const int seat = game.toPlay();
    // An ace that probably goes through (counted), or the old rule: a black ace of the first run.
    if ( style.m_countRuns )
    {
        double bestChance = style.m_aceChance;
        Card   bestAce;
        bool   any = false;
        for ( const SuitE suit : { SuitE::CLUBS, SuitE::SPADES, SuitE::HEARTS } )
        {
            const Card ace = { suit, RankE::ACE };
            if ( isTrump( ace, type ) || std::find( legal.begin(), legal.end(), ace ) == legal.end() )
                continue;
            const double chance = runChance( game, seat, suit );
            if ( chance >= bestChance )
            {
                bestChance = chance;
                bestAce    = ace;
                any        = true;
            }
        }
        if ( any )
            return bestAce;
    }
    else
        for ( const SuitE suit : { SuitE::CLUBS, SuitE::SPADES } )
        {
            const Card ace = { suit, RankE::ACE };
            if ( !isTrump( ace, type ) && timesLed( game, suit ) == 0 &&
                 std::find( legal.begin(), legal.end(), ace ) != legal.end() )
                return ace;
        }
    // No ace to lead: Kreuz or Pik again, when its first run says so.
    if ( style.m_followUp && followUpLead( game, view, legal, signal ) )
        return signal;
    std::vector<Card> trumps;
    std::vector<Card> plain;
    for ( const Card &c : legal )
        ( isTrump( c, type ) ? trumps : plain ).push_back( c );

    // Re with a long trump hand draws the trumps, with neither the Fuchs nor the Dulle.
    if ( ( view.partyOf( seat ) == PartyE::RE || style.m_pullTrumps ) && trumps.size() * 2 >= legal.size() &&
         !trumps.empty() )
    {
        std::vector<Card> pull;
        for ( const Card &c : trumps )
            if ( !( c == DiamondAce ) && !( c == HeartTen ) )
                pull.push_back( c );
        if ( !pull.empty() )
            return cheapestWinner( pull, type, JackLevel );
    }
    // The heart ace in the first run (the old rule; counted above).
    const Card heartAce = { SuitE::HEARTS, RankE::ACE };
    if ( !style.m_countRuns && !isTrump( heartAce, type ) && timesLed( game, SuitE::HEARTS ) == 0 &&
         std::find( legal.begin(), legal.end(), heartAce ) != legal.end() )
        return heartAce;
    // Tried rules: a low trump when every plain suit will be trumped.
    if ( ( style.m_leadRules & 2 ) && !plain.empty() && !trumps.empty() )
    {
        double best = 0.0;
        for ( const Card &c : plain )
            best = std::max( best, runChance( game, seat, c.m_suit ) );
        std::vector<Card> low;
        for ( const Card &c : trumps )
            if ( !( c == DiamondAce ) && !( c == HeartTen ) && points( c ) < 10 )
                low.push_back( c );
        if ( best < 0.2 && !low.empty() )
            return lowest( low, type );
    }
    // The plain suit with the best chance to go round.
    if ( ( style.m_leadRules & 1 ) && !plain.empty() )
    {
        double best = -1.0;
        SuitE  pick = plain.front().m_suit;
        for ( const Card &c : plain )
        {
            const double chance = runChance( game, seat, c.m_suit );
            if ( chance > best )
            {
                best = chance;
                pick = c.m_suit;
            }
        }
        std::vector<Card> suit;
        for ( const Card &c : plain )
            if ( c.m_suit == pick )
                suit.push_back( c );
        return lowest( suit, type );
    }
    // Else a low card of the shortest plain suit, or the lowest trump.
    if ( !plain.empty() )
    {
        std::array<int, SuitCount> count = {};
        for ( const Card &c : plain )
            ++count[ static_cast<int>( c.m_suit ) ];
        std::vector<Card> shortest;
        int               best = std::numeric_limits<int>::max();
        for ( const Card &c : plain )
            best = std::min( best, count[ static_cast<int>( c.m_suit ) ] );
        for ( const Card &c : plain )
            if ( count[ static_cast<int>( c.m_suit ) ] == best )
                shortest.push_back( c );
        return lowest( shortest, type );
    }
    return lowest( trumps, type );
}

} // namespace

/** @brief The strength of a hand for an announcement: long trumps and high trumps, against what a hand holds on average.
 *  @param[in] hand the cards
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the deck)
 *  @param[in] ease this many trumps fewer are enough
 *  @return true for a hand worth Re or Kontra
 */
bool strongHand( const std::vector<Card> &hand, GameTypeE type, const RulesT &rules, int ease )
{
    int trumps = 0;
    int high   = 0;
    for ( const Card &c : hand )
        if ( isTrump( c, type ) )
        {
            ++trumps;
            if ( strength( c, type ) >= QueenLevel + 2 ) // Herz-Zehn, Kreuz- and Pik-Dame
                ++high;
        }
    // The trumps an average hand holds: 6 of 10 without nines, 6.5 of 12 with. Measured with trick_stats: about
    // a quarter (without nines) to a half (with nines) of the games have an announcement.
    const double average = static_cast<double>( groupSize( TrumpGroup, type, rules ) ) * rules.handSize() /
                           static_cast<double>( makeDeck( rules.m_nines ).size() );
    return ( trumps + ease >= average + 1.5 && high >= 2 ) || trumps + ease >= average + 2.5;
}

double runChance( const Game &game, int seat, SuitE suit )
{
    const GameTypeE type  = game.type();
    const Card      probe = { suit, RankE::KING };
    if ( isTrump( probe, type ) && isTrump( Card{ suit, RankE::ACE }, type ) )
        return 0.0;
    const int group = followGroup( Card{ suit, RankE::ACE }, type );
    // The cards of the suit not in the own hand and not played yet; and who has shown a void.
    int out = groupSize( group, type, game.rules() );
    for ( const Card &c : game.hand( seat ) )
        out -= followGroup( c, type ) == group ? 1 : 0;
    const PartyView               view( game, seat );
    std::array<bool, PlayerCount> empty = {};
    forEachPlayed( game,
                   [&]( int player, Card card, Card led )
                   {
                       if ( followGroup( card, type ) == group )
                           --out;
                       if ( followGroup( led, type ) == group && followGroup( card, type ) != group )
                           empty[ player ] = true;
                   } );
    std::array<int, 3> sizes = {};
    int                k     = 0;
    for ( int p = 0; p < PlayerCount; ++p )
    {
        if ( p == seat )
            continue;
        if ( empty[ p ] && !view.isPartner( p ) )
            return 0.0;
        sizes[ k++ ] = static_cast<int>( game.hand( p ).size() );
    }
    const int pool = sizes[ 0 ] + sizes[ 1 ] + sizes[ 2 ];
    if ( out < 3 || pool <= 0 )
        return 0.0;
    // Multivariate hypergeometric: every one of the three holds at least one of the out cards.
    double good = 0.0;
    for ( int a = 1; a <= out; ++a )
        for ( int b = 1; a + b < out; ++b )
            good += choose( sizes[ 0 ], a ) * choose( sizes[ 1 ], b ) * choose( sizes[ 2 ], out - a - b );
    return good / choose( pool, out );
}

PartyView::PartyView( const Game &game, int seat )
    : m_own( game.partyOf( seat ) )
{
    m_known[ seat ] = m_own;
    const ContractE contract = game.contract();
    if ( contract == ContractE::SOLO )
    {
        for ( int p = 0; p < PlayerCount; ++p )
            m_known[ p ] = p == game.declarer() ? PartyE::RE : PartyE::KONTRA;
        return;
    }
    if ( contract == ContractE::POVERTY )
    {
        // Everybody saw who took the trumps.
        for ( int p = 0; p < PlayerCount; ++p )
            m_known[ p ] = game.partyOf( p );
        return;
    }
    if ( contract == ContractE::WEDDING )
    {
        m_known[ game.declarer() ] = PartyE::RE;
        if ( game.weddingSettled() )
            for ( int p = 0; p < PlayerCount; ++p )
                m_known[ p ] = game.partyOf( p );
        return;
    }
    if ( contract == ContractE::SILENT_WEDDING && seat == game.declarer() )
    {
        for ( int p = 0; p < PlayerCount; ++p )
            m_known[ p ] = p == seat ? PartyE::RE : PartyE::KONTRA;
        return;
    }
    // TSR 5.5.1: a played Kreuz-Dame, an announcement, a plain card thrown on a trump lead.
    std::array<bool, PlayerCount> queen = {};
    forEachPlayed( game,
                   [&]( int player, Card card, Card led )
                   {
                       if ( card == ClubQueen )
                       {
                           m_known[ player ] = PartyE::RE;
                           queen[ player ]   = true;
                       }
                       else if ( isTrump( led, game.type() ) && !isTrump( card, game.type() ) && !queen[ player ] )
                           m_known[ player ] = PartyE::KONTRA;
                   } );
    for ( const CallEventT &call : game.callEvents() )
        m_known[ call.m_player ] = call.m_party;
    // Two of one party known: the others are the other party.
    for ( const PartyE party : { PartyE::RE, PartyE::KONTRA } )
    {
        int count = 0;
        for ( int p = 0; p < PlayerCount; ++p )
            count += m_known[ p ] == party ? 1 : 0;
        if ( count == 2 )
            for ( int p = 0; p < PlayerCount; ++p )
                if ( !m_known[ p ].has_value() )
                    m_known[ p ] = other( party );
    }
}

std::optional<PartyE> followUpSign( const TrickT &trick, const RulesT &rules )
{
    const SuitE suit = trick.m_cards[ 0 ].m_suit;
    if ( trick.m_played < PlayerCount || ( suit != SuitE::CLUBS && suit != SuitE::SPADES ) )
        return std::nullopt;
    int  tens = 0, aces = 0;
    bool aceLast = false; // a second ace came from the last player
    for ( int i = 0; i < PlayerCount; ++i )
    {
        const Card c = trick.m_cards[ i ];
        if ( c.m_suit != suit || isTrump( c, GameTypeE::NORMAL ) )
            return std::nullopt;
        tens += c.m_rank == RankE::TEN ? 1 : 0;
        aces += c.m_rank == RankE::ACE ? 1 : 0;
        aceLast = c.m_rank == RankE::ACE && i == PlayerCount - 1;
    }
    if ( tens == 2 || ( rules.m_nines && tens == 1 && trick.points() >= FollowUpHigh ) )
        return PartyE::RE;
    // With nines two aces and two kings make 30: the sum says Re, the missing tens Kontra, so nothing.
    if ( tens == 0 && ( aces < 2 || aceLast ) && !( rules.m_nines && trick.points() >= FollowUpHigh ) )
        return PartyE::KONTRA;
    return std::nullopt;
}

std::optional<Card> conventionCard( const Game &game, const BotStyleT &style )
{
    const std::vector<Card> legal = game.legal();
    if ( legal.size() < 2 || game.contract() != ContractE::NORMAL )
        return std::nullopt;
    const PartyView view( game, game.toPlay() );
    const TrickT   &trick = game.current();
    Card            card;
    if ( trick.m_played == 0 )
    {
        if ( style.m_conventions && conventionLead( game, legal, card ) )
            return card;
        // An ace goes first (the Nachspiel is what is led after the own aces).
        const bool ace = std::any_of( legal.begin(), legal.end(), [&]( Card c )
                                      { return c.m_rank == RankE::ACE && !isTrump( c, game.type() ); } );
        if ( style.m_followUp && !ace && followUpLead( game, view, legal, card ) )
            return card;
        return std::nullopt;
    }
    if ( !style.m_conventions )
        return std::nullopt;
    int best = 0;
    for ( int i = 1; i < trick.m_played; ++i )
        if ( beats( trick.m_cards[ i ], trick.m_cards[ best ], game.type(), game.rules() ) )
            best = i;
    for ( const Card &c : legal )
        if ( beats( c, trick.m_cards[ best ], game.type(), game.rules() ) )
            return std::nullopt; // he may want the trick
    if ( smearByRule( game, view, legal, trick.playerAt( best ), card ) )
        return card;
    return std::nullopt;
}

Card botCard( const Game &game, const BotStyleT &style, Rng &rng )
{
    const std::vector<Card> legal = game.legal();
    if ( legal.size() == 1 )
        return legal.front();
    const int       seat = game.toPlay();
    const PartyView view( game, seat );
    const GameTypeE type  = game.type();
    const TrickT   &trick = game.current();
    if ( trick.m_played == 0 )
        return leadCard( game, view, legal, style );

    // Who takes the trick so far.
    int bestPos = 0;
    for ( int i = 1; i < trick.m_played; ++i )
        if ( beats( trick.m_cards[ i ], trick.m_cards[ bestPos ], type, game.rules() ) )
            bestPos = i;
    const Card best        = trick.m_cards[ bestPos ];
    const int  bestPlayer  = trick.playerAt( bestPos );
    const bool last        = trick.m_played == PlayerCount - 1;
    const bool partnerWins = view.isPartner( bestPlayer );

    std::vector<Card> winners;
    for ( const Card &c : legal )
        if ( beats( c, best, type, game.rules() ) )
            winners.push_back( c );

    if ( partnerWins )
    {
        // Schmieren when the partner's trick is safe: he is last but one or holds a high card.
        const bool high = isTrump( best, type ) ? strength( best, type ) >= QueenLevel + 2
                                                : best.m_rank == RankE::ACE && timesLed( game, best.m_suit ) == 0;
        if ( last || high )
            return richest( legal, type );
        return lowest( legal, type );
    }
    if ( winners.empty() )
    {
        Card high;
        if ( style.m_conventions && smearByRule( game, view, legal, bestPlayer, high ) )
            return high;
        return lowest( legal, type );
    }

    const int  onTable = trick.points();
    const bool ruff    = isTrump( winners.front(), type ) && !isTrump( trick.m_cards[ 0 ], type );
    if ( last )
        return onTable >= 5 || !isTrump( winners.front(), type ) ? cheapestWinner( winners, type, 0 )
                                                                 : lowest( legal, type );
    // Not last: an ace of the first run, or a ruff high enough not to be over-trumped cheaply.
    if ( !isTrump( trick.m_cards[ 0 ], type ) && !ruff )
        return cheapestWinner( winners, type, 0 );
    if ( onTable >= 10 || ruff )
        return cheapestWinner( winners, type, onTable >= 10 ? JackLevel : 0 );
    // A small trump trick: take it now and then, else keep the trumps.
    return rng.chance( 0.5 ) ? cheapestWinner( winners, type, 0 ) : lowest( legal, type );
}

void botCalls( Game &game, const BotStyleT &style, Rng &rng )
{
    // A bot decides with its full hand, before its first card, as most players do.
    const int seat = game.toPlay();
    if ( static_cast<int>( game.hand( seat ).size() ) != game.rules().handSize() ||
         game.calls( game.partyOf( seat ) ) != CallE::NONE || !game.mayCall( seat, CallE::PARTY ) )
        return;
    if ( strongHand( game.hand( seat ), game.type(), game.rules(), style.m_callEase ) && rng.chance( style.m_callChance ) )
        game.call( seat, CallE::PARTY );
}

std::vector<Card> povertyReturn( std::vector<Card> cards, int count )
{
    std::vector<Card> back;
    for ( int i = 0; i < count && !cards.empty(); ++i )
    {
        std::array<int, SuitCount> length = {};
        for ( const Card &c : cards )
            if ( !isTrump( c, GameTypeE::NORMAL ) )
                ++length[ static_cast<int>( c.m_suit ) ];
        auto keep = [&]( Card c )
        {
            if ( isTrump( c, GameTypeE::NORMAL ) )
                return 1000 + strength( c, GameTypeE::NORMAL );
            return ( c.m_rank == RankE::ACE ? 100 : 0 ) + length[ static_cast<int>( c.m_suit ) ] * 20 - points( c );
        };
        const auto worst =
            std::min_element( cards.begin(), cards.end(), [&]( Card a, Card b ) { return keep( a ) < keep( b ); } );
        back.push_back( *worst );
        cards.erase( worst );
    }
    return back;
}

Game playBotGame( const RulesT &rules, std::uint64_t seed, const BotStyleT &style )
{
    Rng  rng( seed );
    Game game( rules, dealHands( rules, rng ), static_cast<int>( seed % PlayerCount ) );
    while ( !game.isOver() )
    {
        botCalls( game, style, rng );
        game.play( botCard( game, style, rng ) );
    }
    return game;
}

} // namespace doko
