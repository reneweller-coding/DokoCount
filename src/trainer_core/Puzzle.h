/** @file Puzzle.h
 *  @brief The puzzle of the day: the last tricks of a game with all hands open, one card that saves it.
 *
 *  The player finds the card, the other three answer with the best play there is (doko::solveEndgameScore), until the
 *  game is over. A card that gives something away is not played: the position stays, and the miss is counted. The
 *  puzzle depends on the day only, never on the player's settings, so everybody has the same one.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"
#include "trainer_core/Task.h"

#include <string>
#include <vector>

namespace trainer
{

/** A puzzle while it is being solved. */
struct PuzzleT
{
    int                      m_day    = 0;  ///< the day it belongs to
    int                      m_tricks = 3;  ///< the tricks left at its start
    doko::Game               m_start;       ///< the position to solve; the player (seat 0) is to play
    doko::Game               m_now;         ///< where the solution stands
    int                      m_best   = 0;  ///< what best play is worth to the player's party (solveEndgameScore)
    int                      m_missed = 0;  ///< what the best wrong first card would have been worth
    int                      m_misses = 0;  ///< wrong cards tried so far
    int                      m_shown  = 0;  ///< tricks of m_now the player has seen
};

/** @brief The puzzle of a day: the same on every device.
 *  @param[in] day the day number
 *  @return the puzzle at its start
 */
PuzzleT makePuzzle( int day );

/** @brief The decision the player stands before, as a task: the tricks finished since the last one, then the table.
 *  @param[in] puzzle the puzzle; the player is to play
 *  @return the task; its choices are the different cards he may play, m_answer marks those that keep the best result
 */
TaskT puzzleTask( const PuzzleT &puzzle );

/** @brief Tries a card. A right one is played and answered until the player has to choose again or the game is over;
 *         a wrong one only counts as a miss.
 *  @param[in,out] puzzle the puzzle; the player is to play
 *  @param[in] card the card
 *  @return true when it was right
 */
bool puzzlePlay( PuzzleT &puzzle, doko::Card card );

/** @brief The game points of a value of solveEndgameScore.
 *  @param[in] value the value
 *  @return the points, seen from the party it was asked for
 */
int puzzlePoints( int value );

/** @brief The decisions with a wrong card on the way from a position to the end, with best play.
 *  @param[in] game the position; the player is to play
 *  @return the count
 */
int puzzleDepth( doko::Game game );

} // namespace trainer
