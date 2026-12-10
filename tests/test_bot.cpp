/** @file test_bot.cpp
 *  @brief Tests of the bots: legal cards only, reproducible games, what a seat may know of the parties, the endgame
 *         solver and the choice of a solo.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Bot.h"
#include "doko_core/Strong.h"

#include <algorithm>

using namespace doko;

/** @brief Test: bots play whole games with legal cards only, both decks. */
TEST_CASE( "bots play whole games with legal cards only, both decks" )
{
    for ( const bool nines : { false, true } )
    {
        RulesT rules;
        rules.m_nines = nines;
        for ( std::uint64_t seed = 1; seed <= 1000; ++seed )
        {
            Rng  rng( seed );
            Game game( rules, dealHands( rules, rng ), static_cast<int>( seed % PlayerCount ) );
            while ( !game.isOver() )
            {
                botCalls( game, BotStyleT(), rng );
                const Card card = botCard( game, BotStyleT(), rng );
                REQUIRE( game.play( card ) );
            }
            CHECK( game.score().m_points[ 0 ] + game.score().m_points[ 1 ] == DeckPoints );
        }
    }
}

/** @brief Test: the same seed gives the same bot game. */
TEST_CASE( "the same seed gives the same bot game" )
{
    const RulesT rules;
    const Game   a = playBotGame( rules, 42 );
    const Game   b = playBotGame( rules, 42 );
    REQUIRE( a.tricks().size() == b.tricks().size() );
    for ( size_t i = 0; i < a.tricks().size(); ++i )
        CHECK( a.tricks()[ i ].m_cards == b.tricks()[ i ].m_cards );
}

/** @brief Test: a seat knows the parties only from public signs. */
TEST_CASE( "a seat knows the parties only from public signs" )
{
    const RulesT rules;
    for ( std::uint64_t seed = 1; seed <= 300; ++seed )
    {
        const Game game = playBotGame( rules, seed );
        for ( int seat = 0; seat < PlayerCount; ++seat )
        {
            const PartyView view( game, seat );
            CHECK( view.partyOf( seat ) == game.partyOf( seat ) );
            // Whatever the seat believes must be true.
            for ( int p = 0; p < PlayerCount; ++p )
                if ( view.partyOf( p ).has_value() )
                    CHECK( *view.partyOf( p ) == game.partyOf( p ) );
        }
    }
}

namespace
{

/** @brief A plain minimax over the rest of a game, without pruning: the check for the endgame solver.
 *  @param[in] game the position
 *  @param[in] party the party whose result counts
 *  @return the party's game points times EndgameScoreUnit plus its Augen, best play by both sides
 */
int plainMinimax( const Game &game, PartyE party )
{
    if ( game.isOver() )
    {
        const int value = game.score().m_value;
        return ( party == PartyE::RE ? value : -value ) * EndgameScoreUnit + game.pointsOf( party );
    }
    const bool maximise = game.partyOf( game.toPlay() ) == party;
    int        best     = maximise ? -1000000 : 1000000;
    for ( const Card &c : game.legal() )
    {
        Game next = game;
        next.play( c );
        const int v = plainMinimax( next, party );
        best        = maximise ? std::max( best, v ) : std::min( best, v );
    }
    return best;
}

/** @brief The game points of a solver value (rounded down; the Augen are the rest).
 *  @param[in] value the value
 *  @return the game points
 */
int gamePoints( int value )
{
    return value >= 0 ? value / EndgameScoreUnit : -( ( -value + EndgameScoreUnit - 1 ) / EndgameScoreUnit );
}

} // namespace

/** @brief Test: the endgame solver with game points agrees with a plain minimax, and Re's and Kontra's views match. */
TEST_CASE( "the endgame solver with game points agrees with a plain minimax" )
{
    for ( const int left : { 2, 3 } )
        for ( std::uint64_t seed = 1; seed <= 12; ++seed )
        {
            const Game full = playBotGame( RulesT(), seed );
            if ( full.contract() != ContractE::NORMAL || !full.callEvents().empty() )
                continue;
            // The game again up to the first card of the trick 'left' tricks before the end.
            Game game( full.rules(), { full.dealt( 0 ), full.dealt( 1 ), full.dealt( 2 ), full.dealt( 3 ) },
                       full.tricks()[ 0 ].m_leader );
            for ( int t = 0; t < full.rules().trickCount() - left; ++t )
                for ( const Card &c : full.tricks()[ t ].m_cards )
                    game.play( c );
            INFO( "seed " << seed << ", tricks left " << left );
            const int re     = solveEndgameScore( game, PartyE::RE );
            const int kontra = solveEndgameScore( game, PartyE::KONTRA );
            CHECK( re == plainMinimax( game, PartyE::RE ) );
            // Kontra's best is Re's worst in the same order: game points, then Augen.
            const int reAugen = re - gamePoints( re ) * EndgameScoreUnit;
            CHECK( kontra == -gamePoints( re ) * EndgameScoreUnit + ( DeckPoints - reAugen ) );
        }
}

/** @brief Test: a hand-built endgame in which only leading the Herz-Bube first lets the Kreuz-Bube make the last
 *         trick (Karlchen, TSR 7.2.3): one game point more, and no difference without the special points. */
TEST_CASE( "the endgame solver sees Karlchen" )
{
    // Seat 0 leads and wins the first eight tricks (Kreuz, Pik, Herz, Kreuz, then four trumps); then it holds
    // Kreuz-Bube and Herz-Bube. Seat 1 (Kontra) holds Pik-Bube and Karo-König, seat 2 (Re) Karo-Ass and Karo-Zehn,
    // seat 3 (Kontra) Karo-Bube and Karo-König. Herz-Bube first: Kontra must take it with the Pik-Bube (else
    // schwarz), and the Kreuz-Bube makes the last trick. Kreuz-Bube first: the Pik-Bube takes the last trick.
    for ( const bool special : { true, false } )
    {
        RulesT rules          = RulesT::tournament();
        rules.m_specialPoints = special;
        Game game( rules,
                   { parseCards( "CA CA SA HA HT HT CQ DQ CJ HJ" ), parseCards( "CT CT ST HK SQ SQ HQ SJ SJ DK" ),
                     parseCards( "CK SK SA HK CQ HQ DQ HJ DA DT" ), parseCards( "CK SK ST HA DT DA CJ DJ DJ DK" ) },
                   0 );
        for ( const char *trick : { "CA CT CK CK", "SA ST SK SK", "HA HK HK HA", "CA CT SA ST", "HT SQ CQ DT",
                                    "HT SQ HQ DA", "CQ HQ DQ CJ", "DQ SJ HJ DJ" } )
            for ( const Card &c : parseCards( trick ) )
                REQUIRE( game.play( c ) );
        REQUIRE( game.trickIndex() == 8 );
        REQUIRE( game.toPlay() == 0 );
        REQUIRE( game.partyOf( 0 ) == PartyE::RE );
        Game jack  = game;
        Game heart = game;
        jack.play( parseCards( "CJ" )[ 0 ] );
        heart.play( parseCards( "HJ" )[ 0 ] );
        INFO( "special points " << special );
        CHECK( gamePoints( solveEndgameScore( heart, PartyE::RE ) ) ==
               gamePoints( solveEndgameScore( jack, PartyE::RE ) ) + ( special ? 1 : 0 ) );
    }
}

/** @brief Test: a hand of ten trumps is worth a solo, a weak hand is not (doko::bestSolo). */
TEST_CASE( "bestSolo takes a clear solo hand and leaves a weak one" )
{
    const RulesT rules;
    GameTypeE    type = GameTypeE::NORMAL;
    // Both Dullen, seven Damen, a Kreuz-Bube: trumps in every Farbsolo, seven of them in the Damensolo.
    CHECK( bestSolo( rules, parseCards( "HT HT CQ SQ SQ HQ HQ DQ DQ CJ" ), 0, 0, 5, type ) );
    CHECK( type != GameTypeE::NORMAL );
    // Few trumps, and plain cards without aces.
    CHECK_FALSE( bestSolo( rules, parseCards( "CK CK ST SK HK HK DJ DK DT CT" ), 0, 0, 5, type ) );
}
