/** @file test_house.cpp
 *  @brief Tests of the house rules added in 1.5: Karlchen fangen, Hyperschweine, Pflichtsoli in a free list, Armut.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Bot.h"
#include "doko_core/Rollout.h"
#include "doko_core/Round.h"
#include "trainer_core/Course.h"
#include "trainer_core/Crib.h"
#include "trainer_core/ShareCode.h"

#include <algorithm>

using namespace doko;

namespace
{

constexpr Card KaroKing = { SuitE::DIAMONDS, RankE::KING };  ///< a Hyperschwein, by the rule
constexpr Card KaroAce  = { SuitE::DIAMONDS, RankE::ACE };   ///< the Fuchs
constexpr Card HerzTen  = { SuitE::HEARTS, RankE::TEN };     ///< the Dulle
constexpr Card CQueen   = { SuitE::CLUBS, RankE::QUEEN };    ///< the Kreuz-Dame

/** @brief All the added rules switched on.
 *  @return the settings
 */
RulesT allRules()
{
    RulesT r;
    r.m_karlchenCaught = r.m_hyper = r.m_duty = r.m_poverty = true;
    return r;
}

/** @brief The trumps among cards.
 *  @param[in] cards the cards
 *  @return how many
 */
int trumpsIn( const std::vector<Card> &cards )
{
    return static_cast<int>(
        std::count_if( cards.begin(), cards.end(), []( Card c ) { return isTrump( c, GameTypeE::NORMAL ); } ) );
}

/** @brief How many of a card are among cards.
 *  @param[in] cards the cards
 *  @param[in] card the card
 *  @return 0 to 2
 */
int countOf( const std::vector<Card> &cards, Card card )
{
    return static_cast<int>( std::count( cards.begin(), cards.end(), card ) );
}

/** @brief Deals until a bot's or the player's Armut comes up and stands at a stage.
 *  @param[in] stage the stage wanted
 *  @param[in] reserve what the player says
 *  @return the round at that stage
 */
Round povertyRound( StageE stage, ReserveE reserve )
{
    for ( std::uint64_t seed = 1; seed < 20000; ++seed )
    {
        Round r;
        r.m_level = 1;
        r.deal( allRules(), seed );
        if ( reserve == ReserveE::POVERTY && !r.mayPoverty( 0 ) )
            continue;
        r.begin( reserve, GameTypeE::NORMAL, seed );
        if ( r.m_setup.m_kind == ReserveE::POVERTY && r.m_stage == stage )
            return r;
    }
    FAIL( "no such deal" );
    return Round();
}

} // namespace

/** @brief Test: Karlchen fangen: the Kreuz-Bube lost to the other party in the last trick is a point, only by the rule. */
TEST_CASE( "house rule: Karlchen caught in the last trick" )
{
    int caught = 0;
    for ( std::uint64_t seed = 1; seed < 400; ++seed )
    {
        RulesT with;
        with.m_karlchenCaught  = true;
        const Game  game       = playBotGame( with, seed );
        const Game  plain      = playBotGame( RulesT(), seed ); // the simple bots do not mind the rule: the same game
        const auto  score      = game.score();
        const auto &last       = game.tricks().back();
        int         want       = 0;
        for ( int pos = 0; pos < PlayerCount; ++pos )
            if ( last.m_cards[ pos ] == Card{ SuitE::CLUBS, RankE::JACK } &&
                 game.partyOf( last.playerAt( pos ) ) != game.partyOf( last.m_winner ) )
                ++want;
        if ( score.m_solo )
            want = 0;
        int got = 0;
        for ( const ScoreLineT &line : score.m_lines )
            if ( line.m_what == "karlchenCaught" )
            {
                ++got;
                CHECK( line.m_party == game.partyOf( last.m_winner ) );
            }
        CHECK( got == want );
        const int sign = game.partyOf( last.m_winner ) == PartyE::RE ? 1 : -1;
        CHECK( score.m_value == plain.score().m_value + sign * want );
        caught += got;
    }
    CHECK( caught > 0 );
}

/** @brief Test: Hyperschweine beat the Schweine, only once these are in force. */
TEST_CASE( "house rule: Hyperschweine" )
{
    RulesT r;
    r.m_swinesLive = true;
    CHECK( beats( KaroAce, KaroKing, GameTypeE::NORMAL, r ) );
    r.m_hyperLive = true;
    CHECK( beats( KaroKing, KaroAce, GameTypeE::NORMAL, r ) );
    CHECK_FALSE( beats( KaroAce, KaroKing, GameTypeE::NORMAL, r ) );
    CHECK( beats( KaroKing, HerzTen, GameTypeE::NORMAL, r ) );
    CHECK_FALSE( beats( KaroKing, KaroKing, GameTypeE::NORMAL, r ) );
    CHECK_FALSE( beats( KaroKing, KaroAce, GameTypeE::SOLO_CLUBS, r ) );

    // Player 0 has both Karo-Könige, player 1 both Karo-Asse.
    RulesT rules;
    rules.m_hyper = true;
    const std::array<std::vector<Card>, PlayerCount> hands = {
        parseCards( "DK DK CA CT CK SA ST SK HA HK" ), parseCards( "DA DA DT DT DJ DJ HJ HJ SJ SJ" ),
        parseCards( "HT HT CQ SQ SQ HQ HQ DQ DQ CJ" ), parseCards( "CQ CJ CA CT CK SA ST SK HA HK" ) };
    Game game( rules, hands, 0 );
    CHECK( game.hyperSeat() == 0 );
    REQUIRE( game.play( KaroKing ) ); // before the Schweine show: an ordinary king
    CHECK_FALSE( game.hyperLive() );
    REQUIRE( game.play( KaroAce ) );
    CHECK( game.swinesLive() );
    REQUIRE( game.play( HerzTen ) );
    REQUIRE( game.play( CQueen ) );
    CHECK( game.tricks().back().m_winner == 1 );
    REQUIRE( game.play( KaroAce ) );
    REQUIRE( game.play( HerzTen ) );
    REQUIRE( game.play( parseCards( "CJ" ).front() ) );
    REQUIRE( game.play( KaroKing ) ); // the second one is a Hyperschwein now
    CHECK( game.hyperLive() );
    CHECK( game.tricks().back().m_winner == 0 );

    // Announced Schweine: both kinds are in force from the start; without Schweine there are none.
    rules.m_swinesCovert = false;
    CHECK( Game( rules, hands, 0 ).hyperLive() );
    rules.m_swines = false;
    CHECK( Game( rules, hands, 0 ).hyperSeat() == -1 );
    rules.m_swines = true;
    CHECK_FALSE( Game::solo( rules, hands, 0, 2, GameTypeE::SOLO_QUEENS ).hyperLive() );
    CHECK( Game::solo( rules, hands, 0, 2, GameTypeE::SOLO_DIAMONDS ).hyperLive() );

    // The Spickzettel shows them on top.
    const trainer::CribT crib = trainer::cribSheet( game, 0 );
    REQUIRE( crib.m_high.size() > 2 );
    CHECK( crib.m_high[ 0 ].m_hyper );
    CHECK( crib.m_high[ 1 ].m_swine );
}

/** @brief Test: a solo of a hand with both Kreuz-Damen starts again as the solo it was, not as a wedding. */
TEST_CASE( "a game dealt again from its start" )
{
    const std::array<std::vector<Card>, PlayerCount> hands = {
        parseCards( "CQ CQ SQ HQ DQ CA CA SA ST HA" ), parseCards( "DA DA DT DT DJ DJ HJ HJ SJ SJ" ),
        parseCards( "HT HT SQ HQ DQ CJ CJ DK DK SA" ), parseCards( "CT CT CK CK ST SK SK HA HK HK" ) };
    Game solo = Game::solo( RulesT(), hands, 1, 0, GameTypeE::SOLO_QUEENS );
    solo.play( solo.legal().front() );
    CHECK( solo.fromStart().contract() == ContractE::SOLO );
    CHECK( solo.fromStart().type() == GameTypeE::SOLO_QUEENS );
    CHECK( solo.fromStart().toPlay() == 1 );
    CHECK( Game( RulesT(), hands, 1 ).fromStart().contract() == ContractE::WEDDING );
    CHECK( Game( RulesT(), hands, 1, true ).fromStart().contract() == ContractE::SILENT_WEDDING );
}

/** @brief Test: in a free list each player plays a Pflichtsolo in 24 games, then it begins anew; saved and read. */
TEST_CASE( "house rule: Pflichtsoli in a free list" )
{
    Round round;
    round.m_level = 1;
    RulesT rules;
    CHECK_FALSE( round.owesSolo( 0 ) );
    rules.m_duty = true;
    int duties   = 0;
    for ( int game = 0; game < TournamentGames; ++game )
    {
        round.deal( rules, 300 + game );
        const int shown = round.presented();
        round.begin( shown == 0 ? ReserveE::SOLO : ReserveE::HEALTHY, GameTypeE::SOLO_QUEENS, game );
        duties += round.m_setup.m_duty ? 1 : 0;
        CHECK( ( shown < 0 || round.m_setup.m_soloist == shown ) );
        for ( std::uint64_t seed = 1; !round.m_game->isOver(); ++seed )
            round.botStep( seed );
        round.finish();
        if ( game == 20 )
        {
            Round again;
            REQUIRE( again.load( round.save() ) );
            CHECK( again.m_dutyGames == round.m_dutyGames );
            CHECK( again.m_soloDone == round.m_soloDone );
            CHECK( again.m_rules.m_duty );
        }
    }
    CHECK( duties == PlayerCount );
    CHECK( round.m_dutyGames == 0 );
    CHECK( round.owesSolo( 2 ) ); // the next 24 games
    CHECK_FALSE( round.roundOver() );
}

/** @brief Test: a bot's Armut: the player takes it, returns cards; parties, hands, scoring, undo, save and load. */
TEST_CASE( "house rule: Armut taken by the player" )
{
    Round                   round = povertyRound( StageE::ASKED, ReserveE::HEALTHY );
    const PovertyT          asked = round.m_setup.m_poverty;
    const std::vector<Card> trumps = asked.m_given;
    CHECK( asked.m_poor > 0 );
    CHECK( trumpsIn( round.m_hands[ asked.m_poor ] ) == static_cast<int>( trumps.size() ) );
    CHECK_FALSE( round.m_game.has_value() );
    round.answerPoverty( true );
    REQUIRE( round.m_stage == StageE::RETURNING );
    const std::vector<Card> all = round.takenHand();
    CHECK( all.size() == 10 + trumps.size() );
    CHECK_FALSE( round.returnCards( {} ) );
    const std::vector<Card> back = povertyReturn( all, static_cast<int>( trumps.size() ) );
    REQUIRE( round.returnCards( back ) );
    REQUIRE( round.m_stage == StageE::PLAYING );
    const Game &game = *round.m_game;
    CHECK( game.contract() == ContractE::POVERTY );
    CHECK( game.current().m_leader == round.leftOfDealer() );
    for ( int p = 0; p < PlayerCount; ++p )
    {
        CHECK( game.hand( p ).size() == 10 );
        CHECK( ( game.partyOf( p ) == PartyE::RE ) == ( p == 0 || p == asked.m_poor ) );
        const PartyView view( game, p );
        for ( int q = 0; q < PlayerCount; ++q )
            CHECK( view.partyOf( q ) == game.partyOf( q ) ); // everybody saw it
    }
    CHECK( trumpsIn( game.hand( asked.m_poor ) ) == trumpsIn( back ) );

    // Played on, taken back, saved in the middle and at the end.
    for ( std::uint64_t seed = 1; game.trickIndex() < 4; ++seed )
        round.botStep( seed );
    CHECK( round.undo() );
    Round again;
    REQUIRE( again.load( round.save() ) );
    CHECK( again.m_game->contract() == ContractE::POVERTY );
    CHECK( again.m_game->hand( 0 ) == round.m_game->hand( 0 ) );
    CHECK( again.m_setup.m_poverty.m_back == back );
    CHECK( again.save() == round.save() );
    for ( std::uint64_t seed = 1; !again.m_game->isOver(); ++seed )
        again.botStep( seed );
    const ScoreT score = again.m_game->score();
    CHECK_FALSE( score.m_solo );
    CHECK( score.m_playerScores[ 0 ] == score.m_playerScores[ asked.m_poor ] );
    CHECK( score.m_playerScores[ 0 ] == score.m_value );
    CHECK( again.m_game->fromStart().contract() == ContractE::POVERTY );
}

/** @brief Test: the player's own Armut, one nobody takes, and an order of reservations: a solo goes before it. */
TEST_CASE( "house rule: Armut of the player, and nobody takes one" )
{
    const Round own = povertyRound( StageE::PLAYING, ReserveE::POVERTY );
    CHECK( own.m_game->partyOf( 0 ) == PartyE::RE );
    CHECK( own.m_setup.m_poverty.m_taker > 0 );
    CHECK( own.m_game->hand( 0 ).size() == 10 );

    Round nobody = povertyRound( StageE::NOBODY, ReserveE::POVERTY );
    CHECK_FALSE( nobody.m_game.has_value() );
    const int dealer = nobody.m_dealer;
    Round     solo   = nobody;
    nobody.deal( allRules(), 5 );
    CHECK( nobody.m_dealer == dealer ); // the same dealer deals again
    CHECK( nobody.m_stage == StageE::RESERVE );
    CHECK( nobody.m_games == 0 );
    solo.begin( ReserveE::SOLO, GameTypeE::SOLO_ACES, 3 );
    CHECK( solo.m_game->contract() == ContractE::SOLO );

    // Without the rule nobody has one.
    solo.m_rules.m_poverty = false;
    CHECK_FALSE( solo.mayPoverty( 0 ) );
}

/** @brief Test: the worlds a player imagines in an Armut keep what the exchange has told him. */
TEST_CASE( "house rule: what an Armut tells the players" )
{
    Round round = povertyRound( StageE::PLAYING, ReserveE::HEALTHY );
    for ( std::uint64_t seed = 1; round.m_game->trickIndex() < 3; ++seed )
        round.botStep( seed );
    const Game     &game = *round.m_game;
    const PovertyT &x    = game.poverty();
    Rng             rng( 4 );
    const int       trumps = trumpsIn( game.hand( x.m_poor ) );
    for ( int seat = 0; seat < PlayerCount; ++seat )
    {
        int found = 0;
        for ( int i = 0; i < 60; ++i )
        {
            const std::optional<Game> world = sampleWorld( game, seat, rng );
            if ( !world )
                continue;
            ++found;
            CHECK( world->contract() == ContractE::POVERTY );
            CHECK( world->hand( seat ) .size() == game.hand( seat ).size() );
            if ( seat != x.m_poor )
                CHECK( trumpsIn( world->hand( x.m_poor ) ) == trumps );
            if ( seat == x.m_taker )
                for ( const Card &c : x.m_back )
                    CHECK( countOf( world->dealt( x.m_poor ), c ) >= countOf( x.m_back, c ) );
        }
        CHECK( found > 30 );
    }
    CHECK( rollout( game, x.m_taker, 20, 3 ).m_games > 5 );
}

/** @brief Test: many free games with all house rules on run through at a simple and at a strong level. */
TEST_CASE( "house rules: free games with all of them run through" )
{
    int    poverties = 0, taken = 0, nobody = 0;
    double value     = 0.0;
    Round  round;
    round.m_level = 1;
    for ( int game = 0; game < 260; ++game )
    {
        round.deal( allRules(), 9000 + game );
        round.begin( round.mayPoverty( 0 ) ? ReserveE::POVERTY : ReserveE::HEALTHY, GameTypeE::NORMAL, game );
        if ( round.m_setup.m_kind == ReserveE::POVERTY )
        {
            ++poverties;
            if ( round.m_stage == StageE::ASKED )
                round.answerPoverty( false );
        }
        if ( round.m_stage == StageE::NOBODY )
        {
            ++nobody;
            continue;
        }
        REQUIRE( round.m_stage == StageE::PLAYING );
        for ( std::uint64_t seed = 1; !round.m_game->isOver(); ++seed )
            round.botStep( seed );
        const ScoreT score = round.m_game->score();
        int          sum   = 0;
        for ( const int s : score.m_playerScores )
            sum += s;
        CHECK( sum == 0 );
        if ( round.m_setup.m_kind == ReserveE::POVERTY )
        {
            ++taken;
            value += score.m_playerScores[ round.m_setup.m_poverty.m_taker ];
        }
        round.finish();
    }
    MESSAGE( "Armut: " << poverties << " in 260 deals, taken " << taken << ", nobody " << nobody << ", the takers' mean "
                       << ( taken ? value / taken : 0.0 ) );
    CHECK( poverties > 10 );
    CHECK( taken > 0 );
    CHECK( poverties == taken + nobody );
}

/** @brief Test: the added rules in the statistics key, in the share code, in the progress, and not in lessons. */
TEST_CASE( "house rules: key, share code, progress, lessons" )
{
    const RulesT all = allRules();
    CHECK( trainer::rulesKey( RulesT(), 3 ) == "n0 d1 s2 p1 L3" );
    CHECK( trainer::rulesKey( all, 3 ) == "n0 d1 s2 p1 L3 khda" );
    RulesT back;
    int    level = -1;
    REQUIRE( trainer::readRulesKey( trainer::rulesKey( all, 2 ), back, level ) );
    CHECK( level == 2 );
    CHECK( ( back.m_karlchenCaught && back.m_hyper && back.m_duty && back.m_poverty ) );
    REQUIRE( trainer::readRulesKey( "n1 d0 s1 p0 L4", back, level ) );
    CHECK( level == 4 );
    CHECK( ( back.m_nines && !back.m_secondTenBeatsFirst && back.m_swines && !back.m_swinesCovert ) );
    CHECK_FALSE( ( back.m_karlchenCaught || back.m_hyper || back.m_duty || back.m_poverty ) );
    CHECK_FALSE( trainer::readRulesKey( "alt", back, level ) );

    trainer::SharedGameT game;
    game.m_rules        = all;
    game.m_seed         = 4711;
    game.m_cast         = { 0, 1, 2 };
    const auto shared   = trainer::parseShareCode( trainer::shareCode( game ) );
    REQUIRE( shared.has_value() );
    CHECK( ( shared->m_rules.m_karlchenCaught && shared->m_rules.m_hyper && shared->m_rules.m_poverty ) );
    CHECK_FALSE( shared->m_rules.m_duty ); // a shared game stands alone

    const RulesT lesson = trainer::lessonRules( all );
    CHECK_FALSE( ( lesson.m_karlchenCaught || lesson.m_hyper || lesson.m_duty || lesson.m_poverty ) );
    CHECK( lesson.m_swines );

    // A round saved before 1.5 has five values for its rules.
    Round old;
    old.deal( all, 3 );
    std::string text = old.save();
    const auto  at   = text.find( "rules 0 1 1 1 1 1 1 1 1" );
    REQUIRE( at != std::string::npos );
    text.replace( at, 23, "rules 0 1 1 1 1" );
    Round read;
    REQUIRE( read.load( text ) );
    CHECK( read.m_rules.m_swinesCovert );
    CHECK_FALSE( ( read.m_rules.m_karlchenCaught || read.m_rules.m_hyper || read.m_rules.m_duty || read.m_rules.m_poverty ) );
}
