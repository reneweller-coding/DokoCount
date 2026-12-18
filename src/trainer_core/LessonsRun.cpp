/** @file LessonsRun.cpp
 *  @brief The lesson K9 „Läuft die Farbe?“: the own hand, what has run of a plain suit and who is out of what, and
 *         the question how likely a card of it goes through when led now.
 *
 *  The truth comes from dealing the unseen cards at random (trainer::suitRunChance, 4000 deals). The answer is one
 *  of four ranges; a chance within three points of a border counts on both sides, because the dealing is only
 *  that exact. Later rungs take their moment from a bot game, the suit run at most once: first with no one out of
 *  anything yet, then with voids shown.
 *
 *  @author DokoCount
 */
#include "trainer_core/Generators.h"

#include "trainer_core/SuitRun.h"
#include "trainer_core/Tempo.h"

#include <algorithm>
#include <cmath>

namespace trainer::detail
{

using doko::Card;

namespace
{

constexpr int    Deals         = 4000;                   ///< deals per task: the chance to about one point
constexpr double Borders[ 3 ]  = { 0.30, 0.60, 0.85 };   ///< the borders of the four ranges
constexpr double BorderSlack   = 0.03;                   ///< this close to a border both ranges count
constexpr int    MaxGameTries  = 300;                    ///< bot games looked at for a later rung's moment
constexpr double SuitVoidShare = 0.25;                   ///< later rung with voids: share asked about a suit with one

/** A moment to ask about: what the player knows and the card he would lead. */
struct MomentT
{
    SuitRunQueryT m_query;           ///< what is known, the card included
    int           m_tricks = 0;      ///< tricks played before it
    bool          m_found  = false;  ///< a fitting moment was found
};

/** @brief The range of a chance.
 *  @param[in] chance 0 to 1
 *  @return 0 to 3
 */
int band( double chance )
{
    int b = 0;
    for ( const double border : Borders )
        b += chance >= border ? 1 : 0;
    return b;
}

/** @brief The first run: a fresh deal in which the player holds a plain ace.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @return the moment
 */
MomentT firstRun( const doko::RulesT &rules, doko::Rng &rng )
{
    MomentT m;
    for ( ;; )
    {
        doko::Rng         deal( normalDeal( rules, rng ) );
        const auto        hands = doko::dealHands( rules, deal );
        std::vector<Card> aces;
        for ( const Card &c : hands[ 0 ] )
            if ( c.m_rank == doko::RankE::ACE && !doko::isTrump( c, doko::GameTypeE::NORMAL ) &&
                 std::find( aces.begin(), aces.end(), c ) == aces.end() )
                aces.push_back( c );
        if ( aces.empty() )
            continue;
        m.m_query.m_rules     = rules;
        m.m_query.m_own       = hands[ 0 ];
        m.m_query.m_handSizes = { rules.handSize(), rules.handSize(), rules.handSize() };
        m.m_query.m_card      = aces[ rng.below( static_cast<int>( aces.size() ) ) ];
        m.m_found             = true;
        return m;
    }
}

/** @brief A later moment from a bot game, the suit asked about run at most once: with no voids shown (voids
 *         false; a first run later in the game or a second run), or with at least one void shown by the others
 *         (voids true); the player holds the highest card of a plain suit that is still out.
 *  @param[in] rules the deck
 *  @param[in,out] rng random numbers
 *  @param[in] voids look for a moment with voids shown
 *  @param[in] maxTricks the latest moment, in tricks played
 *  @return the moment; m_found false when none was found
 */
MomentT laterRun( const doko::RulesT &rules, doko::Rng &rng, bool voids, int maxTricks )
{
    MomentT m;
    // A void in the asked suit itself makes the answer plain (it is trumped): only now and then.
    const bool suitVoid = voids && rng.chance( SuitVoidShare );
    for ( int tries = 0, most = scaled( MaxGameTries, MaxGameTries / 3 ); tries < most; ++tries )
    {
        const doko::Game game  = botGame( rules, rng );
        const int        last  = std::min( maxTricks, static_cast<int>( game.tricks().size() ) - 2 );
        const int        first = rng.below( 2 ) + 1; // start at the first or second trick: more kinds of moment
        for ( int k = first; k <= last; ++k )
        {
            SuitRunQueryT q;
            q.m_rules = rules;
            q.m_own   = game.dealt( 0 );
            std::array<int, 3> runs  = {};
            bool               shown = false;
            for ( int t = 0; t < k; ++t )
            {
                const doko::TrickT &trick = game.tricks()[ t ];
                const int           led   = doko::followGroup( trick.m_cards[ 0 ], doko::GameTypeE::NORMAL );
                if ( led < 3 )
                    ++runs[ led ];
                for ( int i = 0; i < doko::PlayerCount; ++i )
                {
                    const int  seat = trick.playerAt( i );
                    const Card c    = trick.m_cards[ i ];
                    q.m_played.push_back( c );
                    if ( seat == 0 )
                        q.m_own.erase( std::find( q.m_own.begin(), q.m_own.end(), c ) );
                    else if ( doko::followGroup( c, doko::GameTypeE::NORMAL ) != led )
                    {
                        q.m_voids[ seat - 1 ][ led ] = true;
                        shown                        = true;
                    }
                }
            }
            if ( shown != voids )
                continue;
            const int size = rules.handSize() - k;
            q.m_handSizes  = { size, size, size };
            // The suits in which the player holds the highest card still out, in a random order.
            std::vector<int> suits = { 0, 1, 2 };
            rng.shuffle( suits );
            for ( const int s : suits )
            {
                const bool outOfIt = q.m_voids[ 0 ][ s ] || q.m_voids[ 1 ][ s ] || q.m_voids[ 2 ][ s ];
                if ( runs[ s ] > 1 || ( outOfIt && !suitVoid ) )
                    continue;
                Card top;
                bool has = false;
                for ( const Card &c : q.m_own )
                    if ( doko::followGroup( c, doko::GameTypeE::NORMAL ) == s &&
                         ( !has || doko::strength( c, doko::GameTypeE::NORMAL ) > doko::strength( top, doko::GameTypeE::NORMAL ) ) )
                    {
                        top = c;
                        has = true;
                    }
                if ( !has )
                    continue;
                q.m_card            = top;
                const SuitRunT look = suitRunChance( q, 0, 0 ); // the counts only
                if ( look.m_higher > 0 || look.m_out == 0 )
                    continue;
                m.m_query  = q;
                m.m_tricks = k;
                m.m_found  = true;
                return m;
            }
        }
    }
    return m;
}

/** @brief Card codes separated by spaces.
 *  @param[in] cards the cards
 *  @return the codes
 */
std::string codes( const std::vector<Card> &cards )
{
    std::string out;
    for ( const Card &c : cards )
        out += ( out.empty() ? "" : " " ) + doko::code( c );
    return out;
}

} // namespace

void makeSuitRunTask( TaskT &task, const RungT &rung, doko::Rng &rng )
{
    task.m_type   = TaskTypeE::SUIT_RUN;
    MomentT m     = rung.m_variant >= 2 ? laterRun( task.m_rules, rng, rung.m_variant == 3, rung.m_length ) : MomentT();
    if ( !m.m_found )
        m = firstRun( task.m_rules, rng );
    const SuitRunQueryT &q    = m.m_query;
    const int            suit = static_cast<int>( q.m_card.m_suit );
    const SuitRunT       r    = suitRunChance( q, scaled( Deals, Deals / 2 ), rng.next() ); // fewer when slow (Tempo.h)
    task.m_parties            = { 0, 1, 0, 1 }; // not shown; the lesson knows no parties

    // The hand, with what has run of the suit and who has shown to be out of what.
    std::vector<Card> run;
    for ( const Card &c : q.m_played )
        if ( doko::followGroup( c, doko::GameTypeE::NORMAL ) == suit )
            run.push_back( c );
    std::string voidList;
    for ( int seat = 0; seat < 3; ++seat )
        for ( int g = 0; g <= doko::TrumpGroup; ++g )
            if ( q.m_voids[ seat ][ g ] )
                voidList += ( voidList.empty() ? "" : " " ) + std::to_string( seat + 1 ) + ":" + std::to_string( g );
    StepT hand  = handStep( q.m_own );
    hand.m_text = m.m_tricks > 0 ? "run.facts" : "run.fresh";
    hand.m_args = { "suit." + std::to_string( suit ), codes( run ), voidList, std::to_string( m.m_tricks ) };
    task.m_steps.push_back( hand );

    if ( rung.m_aids > 0 )
        task.m_questions.push_back( numberQuestion( 0, r.m_out, "q.suit_out", suit ) );

    const int pct  = static_cast<int>( std::lround( r.m_chance * 100.0 ) );
    int       mask = 1 << band( r.m_chance );
    if ( r.m_chance > 0.0 && r.m_chance < 1.0 )
        mask |= ( 1 << band( std::max( 0.0, r.m_chance - BorderSlack ) ) ) | ( 1 << band( r.m_chance + BorderSlack ) );
    QuestionT p    = choiceQuestion( 0, { "run.band.0", "run.band.1", "run.band.2", "run.band.3" }, mask,
                                     m.m_tricks > 0 ? "q.run_now" : "q.run_first" );
    p.m_grade      = GradeE::SET;
    p.m_promptArgs = { "card." + doko::code( q.m_card ) };

    // Why: the numbers of the suit, and the reason the chance is what it is.
    int own = 0;
    for ( const Card &c : q.m_own )
        own += doko::followGroup( c, doko::GameTypeE::NORMAL ) == suit ? 1 : 0;
    int voidSeat = 0, voidGroup = -1;
    for ( int seat = 0; seat < 3 && voidGroup < 0; ++seat )
        if ( q.m_voids[ seat ][ suit ] )
        {
            voidSeat  = seat + 1;
            voidGroup = suit;
        }
    for ( int seat = 0; seat < 3 && voidGroup < 0; ++seat )
        for ( int g = 0; g <= doko::TrumpGroup && voidGroup < 0; ++g )
            if ( q.m_voids[ seat ][ g ] )
            {
                voidSeat  = seat + 1;
                voidGroup = g;
            }
    p.m_explainArgs = { std::to_string( pct ),
                        "suit." + std::to_string( suit ),
                        std::to_string( r.m_suit ),
                        q.m_rules.m_nines ? "run.deck.1" : "run.deck.0",
                        std::to_string( static_cast<int>( run.size() ) ),
                        std::to_string( own ),
                        std::to_string( r.m_out ),
                        "seat." + std::to_string( voidSeat ),
                        "suit." + std::to_string( std::max( 0, voidGroup ) ) };
    if ( voidGroup == suit )
        p.m_explain = "why.run.void";
    else if ( r.m_out < 3 )
        p.m_explain = "why.run.few";
    else if ( m.m_tricks == 0 )
        p.m_explain = "why.run.first";
    else
        p.m_explain = voidGroup >= 0 ? "why.run.later_void" : "why.run.later";
    task.m_questions.push_back( p );
}

} // namespace trainer::detail
