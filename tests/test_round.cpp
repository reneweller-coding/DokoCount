/** @file test_round.cpp
 *  @brief Tests of the round of free games: the dealer, the Pflichtsolo and its forcing (TSR 4.2, 8.5, 8.6), taking
 *         a card back, saving and continuing, the levels and the rating.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Round.h"

using namespace doko;

namespace
{

/** @brief Plays the running game of a round to the end, player 0 included, with the simple bot.
 *  @param[in,out] round the round
 *  @param[in] seed the choices come from it
 */
void playOut( Round &round, std::uint64_t seed )
{
    while ( !round.m_game->isOver() )
        round.botStep( seed++ );
}

} // namespace

/** @brief Test: 4.2.3 and 4.2.5 a tournament round: every player plays a Pflichtsolo, the dealer deals again. */
TEST_CASE( "4.2.3 and 4.2.5 a tournament round: every player plays a Pflichtsolo, the dealer deals again" )
{
    Round round;
    round.m_tournament = true;
    round.m_level      = 1; // simple bots: they play no solo unless forced
    int forced         = 0;
    for ( int game = 0; game < TournamentGames; ++game )
    {
        round.deal( RulesT(), 100 + game );
        const int shown = round.presented();
        if ( shown >= 0 )
            ++forced;
        // The player plays the Pflichtsolo in the first game, gesund after.
        const bool solo = game == 0;
        round.begin( solo || shown == 0 ? ReserveE::SOLO : ReserveE::HEALTHY, GameTypeE::SOLO_QUEENS, 7 + game );
        if ( solo )
        {
            CHECK( round.m_setup.m_duty );
            CHECK( round.m_setup.m_soloist == 0 );
            CHECK( round.m_game->current().m_leader == 0 ); // 4.2.2: the soloist leads
        }
        if ( shown >= 0 )
        {
            CHECK( round.m_setup.m_soloist == shown );
            CHECK( round.m_setup.m_shown );
        }
        const int dealer = round.m_dealer;
        playOut( round, 1000 * game );
        round.finish();
        if ( solo )
            CHECK( round.m_dealAgain );
        round.finish(); // only once
        CHECK( round.m_games == game + 1 );
        if ( game == 0 )
        {
            round.deal( RulesT(), 99 );
            CHECK( round.m_dealer == dealer ); // the same dealer deals again
            round.begin( ReserveE::HEALTHY, GameTypeE::NORMAL, 1 );
            CHECK_FALSE( round.m_setup.m_duty ); // the player's solo is done: no second Pflichtsolo
            playOut( round, 5 );
            round.finish();
            ++game;
        }
    }
    CHECK( round.roundOver() );
    CHECK( forced == 3 );
    for ( int p = 0; p < PlayerCount; ++p )
        CHECK( round.m_soloDone[ p ] );
}

/** @brief Test: a card taken back, and a round saved and read again. */
TEST_CASE( "a card taken back, and a round saved and read again" )
{
    Round round;
    round.m_level = 1;
    round.deal( RulesT(), 42 );
    round.begin( ReserveE::HEALTHY, GameTypeE::NORMAL, 3 );
    CHECK_FALSE( round.undo() ); // nothing played yet
    std::uint64_t seed = 11;
    while ( round.m_game->trickIndex() < 4 )
        round.botStep( seed++ );
    const int tricks = round.m_game->trickIndex();
    REQUIRE( round.undo() );
    CHECK( round.m_undos == 1 );
    CHECK( round.m_game->toPlay() == 0 );
    CHECK( round.m_game->trickIndex() <= tricks );

    Round back;
    REQUIRE( back.load( round.save() ) );
    CHECK( back.m_moves.size() == round.m_moves.size() );
    CHECK( back.m_game->trickIndex() == round.m_game->trickIndex() );
    CHECK( back.m_game->hand( 0 ) == round.m_game->hand( 0 ) );
    CHECK( back.m_dealer == round.m_dealer );
    CHECK_FALSE( back.load( "nonsense" ) );
    CHECK_FALSE( back.load( "round 1\nhand CQ\n" ) );
}

/** @brief Test: the levels and the rating. */
TEST_CASE( "the levels and the rating" )
{
    for ( int level = 1; level < LevelCount; ++level )
        CHECK( levelRating( level ) > levelRating( level - 1 ) );
    CHECK( levelSamples( 0 ) == 0 );
    CHECK( levelSamples( 4 ) > levelSamples( 3 ) );
    CHECK( updateRating( 1000.0, 1, 1.0 ) == doctest::Approx( 1010.0 ) );
    CHECK( updateRating( 1000.0, 1, 0.0 ) == doctest::Approx( 990.0 ) );
    CHECK( updateRating( 1000.0, 4, 1.0 ) > 1015.0 );
    // Every level plays legal cards to the end.
    for ( int level = 0; level < LevelCount; ++level )
    {
        Round round;
        round.m_level = level;
        round.deal( RulesT(), 7 + level );
        round.begin( ReserveE::HEALTHY, GameTypeE::NORMAL, 9 );
        playOut( round, 100 );
        CHECK( round.m_game->isOver() );
    }
}

/** @brief Test: a practice position: the game again from a card on, counted nowhere, saved and read again. */
TEST_CASE( "a practice position: the game again from a card on, counted nowhere, saved and read again" )
{
    Round round;
    round.m_level = 1;
    round.deal( RulesT(), 77 );
    round.begin( ReserveE::HEALTHY, GameTypeE::NORMAL, 5 );
    playOut( round, 300 );
    round.finish();
    REQUIRE( round.m_games == 1 );
    const std::array<int, PlayerCount> totals = round.m_totals;
    const std::vector<MoveT>           moves  = round.m_moves;

    Round practice = round;
    CHECK_FALSE( practice.practiceFrom( 1000 ) ); // no such card
    CHECK_FALSE( practice.m_practice );
    REQUIRE( practice.practiceFrom( 9 ) );
    CHECK( practice.m_practice );
    CHECK_FALSE( practice.m_written );
    // The moves before the tenth card are kept, the card itself and all after it are gone.
    int cards = 0;
    for ( const MoveT &m : practice.m_moves )
        cards += m.m_call ? 0 : 1;
    CHECK( cards == 9 );
    for ( size_t i = 0; i < practice.m_moves.size(); ++i )
        CHECK( practice.m_moves[ i ].m_card == moves[ i ].m_card );
    CHECK( practice.m_game->trickIndex() == 2 );
    CHECK( practice.m_game->current().m_played == 1 );
    CHECK( practice.m_game->dealt( 0 ) == round.m_game->dealt( 0 ) );

    // Saved and read again, it is still a practice position.
    Round back;
    REQUIRE( back.load( practice.save() ) );
    CHECK( back.m_practice );
    CHECK( back.m_moves.size() == practice.m_moves.size() );

    // Played to the end, it does not touch the list.
    playOut( practice, 900 );
    practice.finish();
    CHECK( practice.m_written );
    CHECK( practice.m_games == 1 );
    CHECK( practice.m_totals == totals );
    // The next deal is a normal game again.
    practice.deal( RulesT(), 78 );
    CHECK_FALSE( practice.m_practice );
}
