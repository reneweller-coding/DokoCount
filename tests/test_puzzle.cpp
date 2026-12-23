/** @file test_puzzle.cpp
 *  @brief The puzzle of the day: one right first card, the same puzzle for the same day, solvable to the end.
 *  @author DokoCount
 */
#include "doctest.h"

#include "doko_core/Strong.h"
#include "trainer_core/Puzzle.h"

using namespace trainer;

/** @brief Test: a week of puzzles: exactly one right card at the start, won with it and lost without it; playing the
 *         right cards ends the game at the promised result, a wrong card changes nothing but the count of misses. */
TEST_CASE( "a week of puzzles is sound and solvable" )
{
    for ( int day = 20810; day < 20817; ++day )
    {
        INFO( "day " << day );
        PuzzleT p = makePuzzle( day );
        CHECK( puzzlePoints( p.m_best ) > 0 );
        CHECK( puzzlePoints( p.m_missed ) < 0 );
        REQUIRE( bitCount( puzzleTask( p ).m_questions[ 0 ].m_answer ) == 1 );
        int decisions = 0, misses = 0;
        while ( !p.m_now.isOver() )
        {
            ++decisions;
            REQUIRE( decisions <= p.m_tricks );
            const TaskT      task = puzzleTask( p );
            const QuestionT &q    = task.m_questions[ 0 ];
            REQUIRE( q.m_choices.size() >= 2 );
            int right = -1;
            for ( int i = 0; i < static_cast<int>( q.m_choices.size() ); ++i )
                if ( isRight( q, i ) )
                    right = i;
                else
                {
                    const size_t tricks = p.m_now.tricks().size();
                    CHECK_FALSE( puzzlePlay( p, *doko::parseCard( q.m_choices[ i ] ) ) );
                    CHECK( p.m_misses == ++misses );
                    CHECK( p.m_now.tricks().size() == tricks );
                }
            REQUIRE( right >= 0 );
            CHECK( puzzlePlay( p, *doko::parseCard( q.m_choices[ right ] ) ) );
        }
        const doko::PartyE own = p.m_now.partyOf( 0 );
        CHECK( p.m_now.score().m_value * ( own == doko::PartyE::RE ? 1 : -1 ) == puzzlePoints( p.m_best ) );
    }
}

/** @brief Test: the same day gives the same puzzle, another day another one. */
TEST_CASE( "a day has one puzzle" )
{
    const PuzzleT a = makePuzzle( 20811 ), b = makePuzzle( 20811 ), c = makePuzzle( 20812 );
    CHECK( a.m_start.hand( 0 ) == b.m_start.hand( 0 ) );
    CHECK( a.m_best == b.m_best );
    CHECK( a.m_start.hand( 1 ) != c.m_start.hand( 1 ) );
}
